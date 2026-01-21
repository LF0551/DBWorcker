#pragma once

#include <sqlite3.h>

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace sqlite_writer {

using Blob = std::vector<std::uint8_t>;
using SqlValue = std::variant<std::nullptr_t, std::int64_t, double, std::string, Blob>;

class Statement {
public:
    Statement(sqlite3* db, const std::string& sql);
    ~Statement();

    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    Statement(Statement&& other) noexcept;
    Statement& operator=(Statement&& other) noexcept;

    void bind(int index, std::nullptr_t);
    void bind(int index, std::int64_t value);
    void bind(int index, double value);
    void bind(int index, const std::string& value);
    void bind(int index, const Blob& value);
    void bind(int index, const SqlValue& value);
    void bind_all(const std::vector<SqlValue>& values);

    bool step();
    void execute();
    void reset();
    void clear_bindings();

    std::int64_t column_int64(int index) const;
    double column_double(int index) const;
    std::string column_text(int index) const;

private:
    void finalize();

    sqlite3_stmt* stmt_ = nullptr;
};

}  // namespace sqlite_writer
