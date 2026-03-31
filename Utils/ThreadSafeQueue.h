//
// Created by tianji on 18-9-29.
//

#ifndef REFINE_THREADSAFEQUEUE_H
#define REFINE_THREADSAFEQUEUE_H


#include <queue>
#include <memory>
#include <mutex>
#include <condition_variable>
template<typename T>

class threadsafe_queue
{
public:
	//bool bOK;

private:
    mutable std::mutex mut;
    std::queue<T> data_queue;
    std::condition_variable data_cond;
	//HANDLE g_event;
	//HANDLE g_mutex;
//    std::condition_variable insert;
//    int max_size = 100;
    size_t _maxsize;
    std::condition_variable cv_empty, _cv_full;
    mutable std::mutex mtx;

public:
    threadsafe_queue(size_t max_size = SIZE_MAX){
        //g_event = CreateEvent(NULL, TRUE, FALSE, NULL);
        //g_mutex = NULL;
        //g_mutex = CreateMutex(NULL, false, NULL);
        //bOK = (NULL == g_mutex) ? false : true;
        _maxsize = max_size;
    }
    threadsafe_queue(threadsafe_queue const& other)
    {
        std::lock_guard<std::mutex> lk(other.mut);
        data_queue = other.data_queue;
        _maxsize = other._maxsize;
    }

//    void push(T new_value, int& size)//入队操作
//    {
////        std::mutex mtx;
//
//        {
//            std::lock_guard<std::mutex> lk(mut);
//			//WaitForSingleObject(g_mutex, INFINITE);
//			//data_queue.push(std::move(new_value));
//			size = data_queue.size();
//            data_queue.push(new_value);
//            data_cond.notify_one();
//			SetEvent(g_event);
//			//ReleaseMutex(g_mutex);
//        }
//    }

    void push(T new_value)//入队操作
    {
        //        std::mutex mtx;
        {
//			std::lock_guard<std::mutex> lk(mut);
//            std::cout << "start to push safeguard queue" << std::endl;
            std::unique_lock<std::mutex> lk(mut);
//            cout << "befor wait: " << lk.owns_lock() << endl;
//            std::cout << data_queue.size() << ", " << _maxsize << std::endl;
            _cv_full.wait(lk, [this]{return data_queue.size() < _maxsize; });
//            cout << "end wait: " << lk.owns_lock() << endl;
            data_queue.push(std::move(new_value));
            lk.unlock();
            data_cond.notify_one();
//            std::cout << "end to push safeguard queue" << std::endl;
        }
    }

    bool wait_and_pop(T& value, int64_t milliseconds = 0)//直到有元素可以删除为止
    {
//        std::cout << "enter wait_and_pop " << milliseconds << std::endl;
        std::unique_lock<std::mutex> lk(mut);
        if(milliseconds > 0)
        {
//            std::cout << "start to try pop timeout " << milliseconds << std::endl;
            if(!data_cond.wait_for(lk, std::chrono::milliseconds(milliseconds), [&] { return !data_queue.empty(); }))
            {
//                std::cout << "wait false " << milliseconds << std::endl;
                lk.unlock();
                return false;
            }
//            std::cout << "wait true " << milliseconds << std::endl;
        }
        else {
            data_cond.wait(lk, [this] { return !data_queue.empty(); });
        }
//        std::cout << "threadsafequeue start move and pop " << milliseconds << std::endl;
        value = std::move(data_queue.front());
        data_queue.pop();
        lk.unlock();
        _cv_full.notify_one();
//        std::cout << "end move wait_and_pop" << milliseconds << std::endl;
        return true;
    }

    //void wait_and_pop(T& value, int& size)//直到有元素可以删除为止
    //{
    //	std::unique_lock<std::mutex> lk(mut);
    //	data_cond.wait(lk, [this]{return !data_queue.empty(); });
    //
    //	//WaitForSingleObject(g_event, INFINITE);
    //	//WaitForSingleObject(g_mutex, INFINITE);
    //	size = data_queue.size();
    //	value = data_queue.front();
    //	int i = 3;
    //	data_queue.pop();
    //	int j = 4;
    //	if (data_queue.empty())
    //		ResetEvent(g_event);
    //	//ReleaseMutex(g_mutex);
    //}

    std::shared_ptr<T> wait_and_pop()
    {
        std::unique_lock<std::mutex> lk(mut);
        data_cond.wait(lk, [&]{return !data_queue.empty(); });
        std::shared_ptr<T> res(std::make_shared<T>(data_queue.front()));
        data_queue.pop();
        lk.unlock();
        _cv_full.notify_one();
        return res;
    }

    bool try_pop(T& value)//不管有没有队首元素直接返回
    {

        {
            std::lock_guard<std::mutex> lk(mut);
            if (data_queue.empty())
                return false;
            value = std::move(data_queue.front());
            data_queue.pop();
        }
        _cv_full.notify_one();
        return true;
    }

    std::shared_ptr<T> try_pop()
    {
        std::unique_lock<std::mutex> lk(mut);
        if (data_queue.empty())
            return std::shared_ptr<T>();
        std::shared_ptr<T> res(std::make_shared<T>(data_queue.front()));
        data_queue.pop();
        lk.unlock();
        _cv_full.notify_one();
        return res;
    }

    bool empty() const
    {
        std::lock_guard<std::mutex> lk(mut);
        return data_queue.empty();
    }

    void clear()
    {
        std::lock_guard<std::mutex> lk(mut);
        std::queue<T> t;
        data_queue.swap(t);
    }

    size_t size()
    {
        std::lock_guard<std::mutex> lk(mut);
        //WaitForSingleObject(g_mutex, INFINITE);
        size_t rt = data_queue.size();
        //ReleaseMutex(g_mutex);
        return rt;
    }

    T& front()
    {
        std::lock_guard<std::mutex> lk(mut);
        return data_queue.front();
    }
};


#endif //REFINE_THREADSAFEQUEUE_H

//class CTimeCount
//{
//public:
//	CTimeCount()
//	{
//		Start();
//	}
//	~CTimeCount();
//	void Start()
//	{
//
//	}
//	double End()
//	{
//		return 0;
//	}
//
//private:
//	std::chrono::time_point<std::chrono::high_resolution_clock> tbegin, tend;
//};