#include "sqlite_writer/Statement.hpp"
#include "sqlite_writer/SqliteError.hpp"

#include <utility>

namespace sqlite_writer {

namespace {
void throw_on_step_error(int rc, sqlite3* db) {
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) {
        throw SqliteError(rc, sqlite3_errmsg(db));
    }
}

void throw_on_bind_error(int rc, sqlite3* db) {
    if (rc != SQLITE_OK) {
        throw SqliteError(rc, sqlite3_errmsg(db));
    }
}
}  // namespace

Statement::Statement(sqlite3* db, const std::string& sql) {
    int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt_, nullptr);
    if (rc != SQLITE_OK) {
        throw SqliteError(rc, sqlite3_errmsg(db));
    }
}

Statement::~Statement() {
    finalize();
}

Statement::Statement(Statement&& other) noexcept
    : stmt_(std::exchange(other.stmt_, nullptr)) {}

Statement& Statement::operator=(Statement&& other) noexcept {
    if (this != &other) {
        finalize();
        stmt_ = std::exchange(other.stmt_, nullptr);
    }
    return *this;
}

void Statement::bind(int index, std::nullptr_t) {
    throw_on_bind_error(sqlite3_bind_null(stmt_, index), sqlite3_db_handle(stmt_));
}

void Statement::bind(int index, std::int64_t value) {
    throw_on_bind_error(sqlite3_bind_int64(stmt_, index, value), sqlite3_db_handle(stmt_));
}

void Statement::bind(int index, double value) {
    throw_on_bind_error(sqlite3_bind_double(stmt_, index, value), sqlite3_db_handle(stmt_));
}

void Statement::bind(int index, const std::string& value) {
    throw_on_bind_error(sqlite3_bind_text(stmt_, index, value.c_str(),
                                         static_cast<int>(value.size()), SQLITE_TRANSIENT),
                        sqlite3_db_handle(stmt_));
}

void Statement::bind(int index, const Blob& value) {
    const auto* data = value.empty() ? nullptr : value.data();
    throw_on_bind_error(sqlite3_bind_blob(stmt_, index, data,
                                         static_cast<int>(value.size()), SQLITE_TRANSIENT),
                        sqlite3_db_handle(stmt_));
}

void Statement::bind(int index, const SqlValue& value) {
    std::visit([this, index](const auto& v) { bind(index, v); }, value);
}

void Statement::bind_all(const std::vector<SqlValue>& values) {
    for (std::size_t i = 0; i < values.size(); ++i) {
        bind(static_cast<int>(i + 1), values[i]);
    }
}

bool Statement::step() {
    int rc = sqlite3_step(stmt_);
    throw_on_step_error(rc, sqlite3_db_handle(stmt_));
    return rc == SQLITE_ROW;
}

void Statement::execute() {
    int rc = sqlite3_step(stmt_);
    if (rc != SQLITE_DONE) {
        throw SqliteError(rc, sqlite3_errmsg(sqlite3_db_handle(stmt_)));
    }
}

void Statement::reset() {
    int rc = sqlite3_reset(stmt_);
    if (rc != SQLITE_OK) {
        throw SqliteError(rc, sqlite3_errmsg(sqlite3_db_handle(stmt_)));
    }
}

void Statement::clear_bindings() {
    int rc = sqlite3_clear_bindings(stmt_);
    if (rc != SQLITE_OK) {
        throw SqliteError(rc, sqlite3_errmsg(sqlite3_db_handle(stmt_)));
    }
}

std::int64_t Statement::column_int64(int index) const {
    return sqlite3_column_int64(stmt_, index);
}

double Statement::column_double(int index) const {
    return sqlite3_column_double(stmt_, index);
}

std::string Statement::column_text(int index) const {
    const unsigned char* text = sqlite3_column_text(stmt_, index);
    if (text == nullptr) {
        return {};
    }
    return reinterpret_cast<const char*>(text);
}

void Statement::finalize() {
    if (stmt_ != nullptr) {
        sqlite3_finalize(stmt_);
        stmt_ = nullptr;
    }
}

}  // namespace sqlite_writer
