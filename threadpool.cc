#include "blockingqueue.h"
#include <memory>
#include "threadpool.h"

ThreadPool::ThreadPool(int threads_num)
{
    // 确保使用正确的类名 BlockingQueuePro
    task_queue_ = std::make_unique<BlockingQueue<std::function<void()>>>();
    
    for (int i = 0; i < threads_num; ++i)
    {
        // 使用 lambda 捕获 this 以调用成员函数 Worker
        workers_.emplace_back([this]() { this->Worker(); });
    }
}

// 停止线程池
ThreadPool::~ThreadPool()
{
    // 1. 通知所有线程准备退出 (假设你的 BlockingQueuePro 有 Cancel 方法)
    task_queue_->Cancel();

    // 2. 等待所有线程结束
    for(std::thread &worker : workers_)
    {
        if(worker.joinable())
        {
            worker.join(); 
        }
    }
}

void ThreadPool::Post(std::function<void()> task)
{
    task_queue_->Push(std::move(task)); // 使用 std::move 提高效率
}

void ThreadPool::Worker()
{
    while(true)
    {
        std::function<void()> task;
        // 如果 Pop 返回 false，说明队列已关闭且为空
        if (!task_queue_->Pop(task)) break; 

        
        if (task) {
            task(); // 执行任务
        }
    }
}