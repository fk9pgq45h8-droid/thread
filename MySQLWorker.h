#pragma once
#include<thread>

class MySQLConn;

template<typename T>
class BlockingQueue;

class MySQLWorker{
    public:
    MySQLWorker(MySQLConn *conn,BlockingQueue<MySQLConn*> &task_queue);
    ~MySQLWorker();
    void Start();
    void Stop();
private:
    MySQLConn *conn_;
    std::thread worker_;
    BlockingQueue<MySQLConn*> &task_queue_;
};