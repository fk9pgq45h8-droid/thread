#include <iostream>
#include <thread>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>
#include <chrono>
#include <random>

// ====== 你的 BlockingQueuePro + ThreadPool（原样拷过来）======

template<typename T>
class BlockingQueuePro {
public:
    BlockingQueuePro(bool nonblock = false) : nonblock_(nonblock) {}

    void Push(const T &value) {
        std::lock_guard<std::mutex> lock(prod_mutex_);
        prod_queue_.push(value);
        not_empty.notify_one();
    }

    bool Pop(T &value) {
        std::unique_lock<std::mutex> lock(cons_mutex_);
        if (cons_queue_.empty() && SwapQueue() == 0) {
            return false;
        }
        value = cons_queue_.front();
        cons_queue_.pop();
        return true;
    }

    void Cancel() {
        std::lock_guard<std::mutex> lock(prod_mutex_);
        nonblock_ = true;
        not_empty.notify_all();
    }

private:
    int SwapQueue() {
        std::unique_lock<std::mutex> lock(prod_mutex_);
        not_empty.wait(lock, [this] { return !prod_queue_.empty() || nonblock_; });

        std::swap(prod_queue_, cons_queue_);
        return (int)cons_queue_.size();
    }

    bool nonblock_;
    std::queue<T> prod_queue_;
    std::queue<T> cons_queue_;
    std::mutex prod_mutex_;
    std::mutex cons_mutex_;
    std::condition_variable not_empty;
};

class ThreadPool {
public:
    explicit ThreadPool(int threads_num) {
        for (int i = 0; i < threads_num; ++i) {
            workers_.emplace_back([this]() { Worker(); });
        }
    }

    ~ThreadPool() {
        task_queue_.Cancel();
        for (std::thread &worker : workers_) {
            if (worker.joinable()) worker.join();
        }
    }

    void Post(std::function<void()> task) {
        task_queue_.Push(task);
    }

private:
    void Worker() {
        while (true) {
            std::function<void()> task;
            if (!task_queue_.Pop(task)) break;
            task();
        }
    }

    BlockingQueuePro<std::function<void()>> task_queue_;
    std::vector<std::thread> workers_;
};

// ====== 测试代码 ======

int main() {
    using namespace std::chrono;

    const int kThreads = 4;
    const int kTasks   = 30;

    std::cout << "Start thread pool with " << kThreads << " threads\n";

    std::atomic<int> done{0};
    std::mutex print_mtx;

    {
        ThreadPool pool(kThreads);

        // 随机睡眠（让并发更明显）
        std::mt19937 rng((unsigned)std::chrono::steady_clock::now().time_since_epoch().count());
        std::uniform_int_distribution<int> dist_ms(10, 80);

        for (int i = 0; i < kTasks; ++i) {
            pool.Post([i, &done, &print_mtx, &rng, &dist_ms]() mutable {
                // 模拟任务工作量
                int ms = dist_ms(rng);
                std::this_thread::sleep_for(std::chrono::milliseconds(ms));

                {
                    std::lock_guard<std::mutex> lk(print_mtx);
                    std::cout << "[task " << i << "] run on thread "
                              << std::this_thread::get_id()
                              << ", cost " << ms << "ms\n";
                }
                done.fetch_add(1, std::memory_order_relaxed);
            });
        }

        // 等待所有任务完成（线程池析构前保证任务跑完）
        while (done.load(std::memory_order_relaxed) < kTasks) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        std::cout << "All tasks done: " << done.load() << "/" << kTasks << "\n";
    } // pool 析构：Cancel + join，worker 退出

    std::cout << "ThreadPool destroyed, exit main.\n";
    return 0;
}
