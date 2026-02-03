#pragma once

namespace sql {
    class Driver;
    class Connection;
}

class MySQLWorker;

class MySQLConn {
private:
    sql::Driver *driver_;
    sql::Connection *conn_;
    MySQLWorker *worker;
};