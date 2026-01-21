#include "sqlite_writer/Database.hpp"
#include "sqlite_writer/SqliteError.hpp"
#include "sqlite_writer/Statement.hpp"

#include <utility>

namespace sqlite_writer {

namespace {
void throw_on_error(int rc, sqlite3* db, const std::string& message_prefix) {
    if (rc != SQLITE_OK) {
        std::string message = message_prefix;
        if (db != nullptr) {
            message += ": ";
            message += sqlite3_errmsg(db);
        }
        throw SqliteError(rc, message);
    }
}
}  // namespace

Database::Database(std::string path) : Database(std::move(path), Options{}) {}

Database::Database(std::string path, Options options)
    : options_(std::move(options)) {
    open(path);
    apply_pragmas();
}

Database::~Database() {
    close();
}

Database::Database(Database&& other) noexcept
    : db_(std::exchange(other.db_, nullptr)),
      options_(std::move(other.options_)),
      transaction_active_(other.transaction_active_) {
    other.transaction_active_ = false;
}

Database& Database::operator=(Database&& other) noexcept {
    if (this != &other) {
        close();
        db_ = std::exchange(other.db_, nullptr);
        options_ = std::move(other.options_);
        transaction_active_ = other.transaction_active_;
        other.transaction_active_ = false;
    }
    return *this;
}

void Database::exec(const std::string& sql) {
    char* error_message = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &error_message);
    if (rc != SQLITE_OK) {
        std::string message = error_message ? error_message : "SQLite exec failed";
        sqlite3_free(error_message);
        throw SqliteError(rc, message);
    }
}

Statement Database::prepare(const std::string& sql) {
    return Statement(db_, sql);
}

void Database::begin_transaction() {
    if (transaction_active_) {
        throw SqliteError(SQLITE_ERROR, "Nested transactions are not supported");
    }
    exec("BEGIN TRANSACTION");
    transaction_active_ = true;
}

void Database::commit_transaction() {
    if (!transaction_active_) {
        throw SqliteError(SQLITE_ERROR, "No active transaction to commit");
    }
    exec("COMMIT");
    transaction_active_ = false;
}

void Database::rollback_transaction() {
    if (!transaction_active_) {
        throw SqliteError(SQLITE_ERROR, "No active transaction to rollback");
    }
    exec("ROLLBACK");
    transaction_active_ = false;
}

void Database::open(const std::string& path) {
    int rc = sqlite3_open(path.c_str(), &db_);
    if (rc != SQLITE_OK) {
        std::string message = sqlite3_errmsg(db_);
        sqlite3_close(db_);
        db_ = nullptr;
        throw SqliteError(rc, message);
    }
}

void Database::close() {
    if (db_ != nullptr) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

void Database::apply_pragmas() {
    exec("PRAGMA foreign_keys = ON");
    if (options_.enable_wal) {
        exec("PRAGMA journal_mode = WAL");
    }
    if (!options_.synchronous.empty()) {
        exec("PRAGMA synchronous = " + options_.synchronous);
    }
}

}  // namespace sqlite_writer
