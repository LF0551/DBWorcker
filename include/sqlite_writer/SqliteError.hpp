#pragma once

#include <stdexcept>
#include <string>

namespace sqlite_writer {

class SqliteError : public std::runtime_error {
public:
    SqliteError(int code, std::string message)
        : std::runtime_error(std::move(message)), code_(code) {}

    int code() const noexcept { return code_; }

private:
    int code_;
};

}  // namespace sqlite_writer
