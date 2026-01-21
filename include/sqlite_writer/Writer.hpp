#pragma once

#include "sqlite_writer/Statement.hpp"

#include <string>
#include <utility>
#include <vector>

namespace sqlite_writer {

class Database;

struct WhereClause {
    std::string clause;
    std::vector<SqlValue> params;
};

class Writer {
public:
    explicit Writer(Database& db);

    void insert(const std::string& table,
                const std::vector<std::string>& columns,
                const std::vector<SqlValue>& values);

    void update(const std::string& table,
                const std::vector<std::pair<std::string, SqlValue>>& assignments,
                const WhereClause& where);

    void upsert(const std::string& table,
                const std::vector<std::string>& key_columns,
                const std::vector<std::string>& columns,
                const std::vector<SqlValue>& values);

private:
    Database& db_;
};

}  // namespace sqlite_writer
