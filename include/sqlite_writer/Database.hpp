#pragma once

#include <sqlite3.h>

#include <string>

namespace sqlite_writer {

class Statement;

class Database {
public:
    struct Options {
        bool enable_wal = false;
        std::string synchronous = "NORMAL";
    };

    explicit Database(std::string path);
    Database(std::string path, Options options);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    Database(Database&& other) noexcept;
    Database& operator=(Database&& other) noexcept;

    void exec(const std::string& sql);
    Statement prepare(const std::string& sql);

    sqlite3* handle() const noexcept { return db_; }

    void begin_transaction();
    void commit_transaction();
    void rollback_transaction();
    bool transaction_active() const noexcept { return transaction_active_; }

private:
    void open(const std::string& path);
    void close();
    void apply_pragmas();

    sqlite3* db_ = nullptr;
    Options options_;
    bool transaction_active_ = false;
};

}  // namespace sqlite_writer
