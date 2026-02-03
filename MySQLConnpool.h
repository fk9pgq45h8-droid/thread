#pragma once

#include <vector>
#include <memory>
#include <functional>
#include <string>
#include <unordered_map>
#include "QueryCallback.h"

// 前置声明
namespace sql {
    class ResultSet;
}

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <functional>


class MySQLConn;
namespace sql { class ResultSet; }


template<typename T>
class BlockingQueue;


using QueryCallback = void; 

class MySQLConnPool {
public:

    static MySQLConnPool& GetInstance(const std::string &db);
    void InitPool(const std::string &url, int pool_size);
    QueryCallback Query(const std::string &sql, std::function<void(std::unique_ptr<sql::ResultSet>)> cb);

private:
    // Constructor and Destructor fixes
    MySQLConnPool(const std::string &db) : database_(db) {}
    ~MySQLConnPool(); // Added semicolon

    std::string database_;
    // Using smart pointers in the vector is safer, but keeping pointers for now
    std::vector<MySQLConn*> pool_; 
    
    // Fixed typo: 'std:unordered_map' -> 'std::unordered_map'
    static std::unordered_map<std::string, MySQLConnPool*> instances_;

    // Ensure BlockingQueue is properly managed
    std::unique_ptr<BlockingQueue<MySQLConn*>> conn_queue_;
};