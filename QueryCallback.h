#pragma once
#include <future>
#include <functional>
#include <memory>

namespace sql {
    class ResultSet;
}

class QueryCallback {
public:
    QueryCallback() = default;

private:
    std::future<std::unique_ptr<sql::ResultSet>> future_;
    std::function<void()> cb_;
};