#include "sqlite_writer/Writer.hpp"

#include "sqlite_writer/Database.hpp"
#include "sqlite_writer/SqliteError.hpp"

#include <algorithm>
#include <sstream>

namespace sqlite_writer {

namespace {
std::string join_columns(const std::vector<std::string>& columns, const std::string& sep) {
    std::ostringstream out;
    for (std::size_t i = 0; i < columns.size(); ++i) {
        if (i > 0) {
            out << sep;
        }
        out << columns[i];
    }
    return out.str();
}

std::string placeholders(std::size_t count) {
    std::ostringstream out;
    for (std::size_t i = 0; i < count; ++i) {
        if (i > 0) {
            out << ", ";
        }
        out << "?";
    }
    return out.str();
}

bool contains_column(const std::vector<std::string>& columns, const std::string& name) {
    return std::find(columns.begin(), columns.end(), name) != columns.end();
}
}  // namespace

Writer::Writer(Database& db) : db_(db) {}

void Writer::insert(const std::string& table,
                    const std::vector<std::string>& columns,
                    const std::vector<SqlValue>& values) {
    if (columns.size() != values.size()) {
        throw SqliteError(SQLITE_MISMATCH, "Insert columns and values size mismatch");
    }
    std::string sql = "INSERT INTO " + table + " (" + join_columns(columns, ", ")
                      + ") VALUES (" + placeholders(values.size()) + ")";
    auto stmt = db_.prepare(sql);
    stmt.bind_all(values);
    stmt.execute();
}

void Writer::update(const std::string& table,
                    const std::vector<std::pair<std::string, SqlValue>>& assignments,
                    const WhereClause& where) {
    if (assignments.empty()) {
        throw SqliteError(SQLITE_MISUSE, "Update assignments cannot be empty");
    }
    std::ostringstream out;
    out << "UPDATE " << table << " SET ";
    for (std::size_t i = 0; i < assignments.size(); ++i) {
        if (i > 0) {
            out << ", ";
        }
        out << assignments[i].first << " = ?";
    }
    if (!where.clause.empty()) {
        out << " " << where.clause;
    }
    auto stmt = db_.prepare(out.str());
    int index = 1;
    for (const auto& assignment : assignments) {
        stmt.bind(index++, assignment.second);
    }
    for (const auto& param : where.params) {
        stmt.bind(index++, param);
    }
    stmt.execute();
}

void Writer::upsert(const std::string& table,
                    const std::vector<std::string>& key_columns,
                    const std::vector<std::string>& columns,
                    const std::vector<SqlValue>& values) {
    if (columns.size() != values.size()) {
        throw SqliteError(SQLITE_MISMATCH, "Upsert columns and values size mismatch");
    }
    std::string sql = "INSERT INTO " + table + " (" + join_columns(columns, ", ")
                      + ") VALUES (" + placeholders(values.size()) + ")";
    if (!key_columns.empty()) {
        sql += " ON CONFLICT(" + join_columns(key_columns, ", ") + ")";
        std::vector<std::string> update_columns;
        for (const auto& column : columns) {
            if (!contains_column(key_columns, column)) {
                update_columns.push_back(column);
            }
        }
        if (update_columns.empty()) {
            sql += " DO NOTHING";
        } else {
            sql += " DO UPDATE SET ";
            for (std::size_t i = 0; i < update_columns.size(); ++i) {
                if (i > 0) {
                    sql += ", ";
                }
                sql += update_columns[i] + " = excluded." + update_columns[i];
            }
        }
    }
    auto stmt = db_.prepare(sql);
    stmt.bind_all(values);
    stmt.execute();
}

}  // namespace sqlite_writer
