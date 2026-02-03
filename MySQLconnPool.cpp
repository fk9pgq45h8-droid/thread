#include "MySQLConnpool.h" // 注意大小写与头文件一致

// 1. 静态成员变量的定义（正确）
std::unordered_map<std::string, MySQLConnPool*> MySQLConnPool::instances_;

// 2. 修正函数签名和内部逻辑
MySQLConnPool& MySQLConnPool::GetInstance(const std::string &db) {
    // 检查是否已经存在该数据库的实例
    if (instances_.find(db) == instances_.end()) {

        instances_[db] = new MySQLConnPool(db);
    }
    // 3. 返回引用（解引用指针）
    return *instances_[db];
}