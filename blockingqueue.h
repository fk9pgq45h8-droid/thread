#pragma once
#include<condition_variable>
#include<functional>
#include<queue>
#include<mutex>
#include<thread>

template<typename T>
class BlockingQueue{
public:
BlockingQueue(bool nonblock = false):nonblock_(nonblock){}
    //入队操作
    void Push(const T &value)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push(value);
        not_empty_.notify_one();
    }
    //正常 pop 弹出元素
    //异常 pop 没有弹出元素
    bool Pop(T &value)
    {
        std::unique_lock<std::mutex> lock(mutex_);

        //1.lock.unlock()
        //2.条件为空且阻塞 线程wait
        //notify_one notify_all 唤醒线程
        //3.假设满足条件 mutex_.lock()
        //4.不满足条件 回到2
        not_empty_.wait(lock,[this]{return !queue_.empty() || nonblock_;});
        if(queue_.empty())return false;

        value = queue_.front();
        queue_.pop();
        return true;
        //lock.unlock();
    }

    //解除阻塞在当前队列的线程
    void Cancel()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        nonblock_ = true;
        not_empty_.notify_all();
  }

private:
    bool nonblock_;
    std::queue<T> queue_;
    std::mutex mutex_;
    std::condition_variable not_empty_;
};

template<typename T>
class BlockingQueuePro { // 修正类名拼写
public:
    BlockingQueuePro(bool nonblock = false) : nonblock_(nonblock) {}

    void Push(const T &value) {
        std::lock_guard<std::mutex> lock(prod_mutex_);
        prod_queue_.push(value); // 修正：在 queue 上 push，而不是 mutex
        not_empty.notify_one();
    }

    bool Pop(T &value) {
        std::unique_lock<std::mutex> lock(cons_mutex_);
        // 如果消费队列为空，则尝试从生产队列“进货”
        if (cons_queue_.empty() && SwapQueue() == 0) { // 修正：去掉多余下划线
            return false;
        }
        value = cons_queue_.front();
        cons_queue_.pop();
        return true;
    }

    void Cancel() {
        std::lock_guard<std::mutex> lock(prod_mutex_);
        nonblock_ = true;
        not_empty.notify_all(); // 修正：统一成员变量名
    }

private:
    int SwapQueue() {
        std::unique_lock<std::mutex> lock(prod_mutex_);
        // 等待直到有任务入队，或者队列被取消
        not_empty.wait(lock, [this] { return !prod_queue_.empty() || nonblock_; });
        
        // 核心：交换生产队列和消费队列，减少锁的持有时间
        std::swap(prod_queue_, cons_queue_);
        
        return cons_queue_.size();
    }

    bool nonblock_;
    std::queue<T> prod_queue_; // 生产者操作的队列
    std::queue<T> cons_queue_; // 消费者操作的队列
    std::mutex prod_mutex_;
    std::mutex cons_mutex_;
    std::condition_variable not_empty;
};

