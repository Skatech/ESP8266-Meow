#ifndef helpers_noncopyable_h
#define helpers_noncopyable_h

#define NONCOPYABLE(T) T(const T&)=delete; T(T&&)=delete; T& operator=(const T&)=delete; T& operator=(T&&)=delete;

#endif