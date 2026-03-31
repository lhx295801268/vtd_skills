#ifndef __Single_T__
#define __Single_T__
#include <memory>
#include <mutex>
class IDispose {
public:
	virtual void Dispose() = 0;
};
template <typename T>
class Singleton :public IDispose {
protected:
	struct token {};
	Singleton()noexcept = default;
public:
	static T& GetInstance() noexcept(std::is_nothrow_constructible<T>::value)
	{
		static T t{ token() };
		return t;
	}
	Singleton(const Singleton&) = delete;
	Singleton& operator=(const Singleton&) = delete;
	~Singleton() {};
};

#endif // !__Single_T__


