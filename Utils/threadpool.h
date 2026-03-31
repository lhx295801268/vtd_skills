#pragma once
#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <vector>
#include <queue>
#include <atomic>
#include <future>

//#include <condition_variable>
//#include <thread>
//#include <functional>
#include <stdexcept>
#include <functional>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace std {
	//线程池最大容量,应尽量设小一点
#define  THREADPOOL_MAX_NUM 10000
	//#define  THREADPOOL_AUTO_GROW

	//线程池,可以提交变参函数或拉姆达表达式的匿名函数执行,可以获取执行返回值
	//不直接支持类成员函数, 支持类静态成员函数或全局函数,Opteron()函数等
	class threadpool {
		using Task = function<void()>;    //定义类型
		vector<thread> _pool;     //线程池
		queue<Task> _tasks;            //任务队列
		mutex _lock;                   //同步
		condition_variable _task_cv;   //条件阻塞
		atomic<bool> _run{ true };     //线程池是否执行
		atomic<int> _idlThrNum{ 0 };  //空闲线程数量
		atomic<int> _jobsNum{ 0 };  //任务数量
		atomic<int> _temprun{ 0 };  //正在执行线程数量
		condition_variable _wait_var; //等待所有任务结束
		condition_variable _wait_size_limit; //输入任务数目限制
		int _max_task_size{ 100 }; //待处理任务队列上限
		bool bQuick{ false };

	public:
		inline threadpool(unsigned short size = 4, unsigned int queue_size = 100)
		{
			_max_task_size = queue_size;
			addThread(size);
		}

		inline ~threadpool() {
			//if (_run)
				wait_stop();
		}

	public:
		// 提交一个任务
		// 调用.get()获取返回值会等待任务执行完,获取返回值
		// 有两种方法可以实现调用类成员，
		// 一种是使用   bind： .commit(std::bind(&Dog::sayHello, &dog));
		// 一种是用   mem_fn： .commit(std::mem_fn(&Dog::sayHello), this)
		template<class F, class... Args>
		auto commit(F &&f, Args &&... args) -> future<decltype(f(args...))> {
			if (!_run)    // stoped ??
				throw runtime_error("commit on ThreadPool is stopped.");

			using RetType = decltype(f(args...)); // typename std::result_of<F(Args...)>::type, 函数 f 的返回值类型
			auto task = make_shared<packaged_task<RetType()>>(
				bind(forward<F>(f), forward<Args>(args)...)
				); // 把函数入口及参数,打包(绑定)
			future<RetType> future = task->get_future();
			{    // 添加任务到队列
				unique_lock<mutex> lock{ _lock };   //lock_guard<mutex> lock{_lock};//对当前块的语句加锁  lock_guard 是 mutex 的 stack 封装类，构造的时候 lock()，析构的时候 unlock()
				_wait_size_limit.wait(lock, [&](){return _jobsNum < _max_task_size; });//当前任务数超过限制数时阻塞添加任务动作
				_tasks.emplace([task]() { // push(Task{...}) 放到队列后面
					(*task)();
				});
				_jobsNum++;
			}
#ifdef THREADPOOL_AUTO_GROW
			if (_idlThrNum < 1 && _pool.size() < THREADPOOL_MAX_NUM)
				addThread(1);
#endif // !THREADPOOL_AUTO_GROW
			_task_cv.notify_one(); // 唤醒一个线程执行

			return future;
		}

		//空闲线程数量
		int idlCount() { return _idlThrNum; }

		//线程数量
		int thrCount() { return _pool.size(); }

		//int wait_all(){
		//	if (_run)
		//		wait_stop();
		//	//TRACE(L"\npool wait jobsNum: %d, pool temprun: %d\n", _jobsNum, _temprun);
		//	if (_jobsNum > 0 || _temprun > 0) {
		//		std::mutex wait_mutex;
		//		std::unique_lock<std::mutex> lk(wait_mutex);
		//		_wait_var.wait(lk, [this]{ return (_jobsNum == 0) && (_temprun == 0); });
		//		lk.unlock();
		//	}
		//	return 0;
		//}

		void stop(bool Quick = false)
		{
			_run = false;
			bQuick = Quick;
			_task_cv.notify_all(); // 唤醒所有线程执行
		}

		void wait_stop(bool Quick = false){//是否完成任务队列中的任务
			_run = false;
			bQuick = Quick;
			_task_cv.notify_all(); // 唤醒所有线程执行
			//TRACE(L"\npool stop before jobsNum: %d, pool temprun: %d, pool size: %d\n", _jobsNum, _temprun, _pool.size());
			int i = 0;
			for (thread &thread : _pool) {
				//thread.detach(); // 让线程“自生自灭”
				i++;
				if (thread.joinable()) {
//					TRACE(L"\npool join: %d\n", i);
					thread.join(); // 等待任务结束， 前提：线程一定会执行完
				}
			}
			//TRACE(L"\npool stop after jobsNum: %d, pool temprun: %d\n", _jobsNum, _temprun);
		}

#ifndef THREADPOOL_AUTO_GROW
	private:
#endif // !THREADPOOL_AUTO_GROW

		//添加指定数量的线程
		void addThread(unsigned short size) {
			for (; _pool.size() < THREADPOOL_MAX_NUM && size > 0; --size) 
			{   //增加线程数量,但不超过 预定义数量 THREADPOOL_MAX_NUM
				_pool.emplace_back([this] { //工作线程函数
					while (true)
					{//_run
						Task task; // 获取一个待执行的 task
						{//获取任务
							// unique_lock 相比 lock_guard 的好处是：可以随时 unlock() 和 lock()

							//TRACE(L"\npool wait lock\n");
							unique_lock<mutex> lock{ _lock };
							_task_cv.wait(lock, [this] {
								return !_run || !_tasks.empty();
							}); // wait 直到有 task
							if (!_run.load() && _tasks.empty() || bQuick)//线程退出条件
							{
								_wait_size_limit.notify_all();
								//                                cout << "thread return task size: " << _tasks.size() << endl;
								//TRACE(L"\nthread exit\n");
								lock.unlock();
								_task_cv.notify_all();//线程退出前唤醒其它线程退出
								return;
							}
							task = move(_tasks.front()); // 按先进先出从队列取一个 task
							_tasks.pop();
							_temprun++;
							_jobsNum--;
							//if(_jobsNum < _max_task_size)
							_wait_size_limit.notify_one();//通知任务添加函数可添加任务
						}
						_idlThrNum--;
						task();//执行任务
						_idlThrNum++;
						_temprun--;
						if (_temprun == 0)
							_wait_var.notify_one();
					}
				});
				_idlThrNum++;
			}
		}
	};

}

#endif  
//https://github.com/lzpong/

//################### usage ########################
//std::threadpool pool(4);
//std::vector< std::future<int> > results;
//
//for (int i = 0; i < 8; ++i) {
//results.emplace_back(
//        pool.commit([i] {
//std::cout << "hello " << i << std::endl;
//std::this_thread::sleep_for(std::chrono::seconds(1));
//std::cout << "world " << i << std::endl;
//return i*i;
//})
//);
//}
//std::cout << " =======  commit all2 ========= " << std::this_thread::get_id() << std::endl;
//
//for (auto && result : results)
//std::cout << result.get() << ' ';
//std::cout << std::endl;
//return 0;

//################### usage ########################
//std::threadpool executor{ 50 };
//A a;
//std::future<void> ff = executor.commit(fun1,0);
//std::future<int> fg = executor.commit(gfun{},0);
//std::future<int> gg = executor.commit(a.Afun, 9999); //IDE提示错误,但可以编译运行
//std::future<std::string> gh = executor.commit(A::Bfun, 9998,"mult args", 123);
//std::future<std::string> fh = executor.commit([]()->std::string { std::cout << "hello, fh !  " << std::this_thread::get_id() << std::endl; return "hello,fh ret !"; });