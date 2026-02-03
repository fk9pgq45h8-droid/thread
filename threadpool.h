#pragma once
#include <thread>
#include <functional>
#include <vector>
#include <memory>   // 必须加

template<typename T>
class BlockingQueue;

class ThreadPool {
public:
    explicit ThreadPool(int threads_num);
    ~ThreadPool();
    void Post(std::function<void()> task);

private:
    void Worker();
    std::unique_ptr<BlockingQueue<std::function<void()>>> task_queue_;
    std::vector<std::thread> workers_;
};
