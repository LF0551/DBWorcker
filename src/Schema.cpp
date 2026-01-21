#include "sqlite_writer/Schema.hpp"

#include "sqlite_writer/Database.hpp"

#include <sstream>

namespace sqlite_writer {

Column::Column(std::string name, std::string type)
    : name_(std::move(name)), type_(std::move(type)) {}

Column& Column::primary_key(bool autoincrement) {
    constraints_.push_back("PRIMARY KEY");
    if (autoincrement) {
        constraints_.push_back("AUTOINCREMENT");
    }
    return *this;
}

Column& Column::not_null() {
    constraints_.push_back("NOT NULL");
    return *this;
}

Column& Column::unique() {
    constraints_.push_back("UNIQUE");
    return *this;
}

Column& Column::default_value(std::string value_expression) {
    constraints_.push_back("DEFAULT " + std::move(value_expression));
    return *this;
}

Column& Column::references(std::string table, std::string column, std::string on_delete) {
    std::string clause = "REFERENCES " + std::move(table) + "(" + std::move(column) + ")";
    if (!on_delete.empty()) {
        clause += " ON DELETE " + on_delete;
    }
    constraints_.push_back(std::move(clause));
    return *this;
}

std::string Column::definition() const {
    std::ostringstream out;
    out << name_ << " " << type_;
    for (const auto& constraint : constraints_) {
        out << " " << constraint;
    }
    return out.str();
}

ForeignKey::ForeignKey(std::string column, std::string ref_table, std::string ref_column, std::string on_delete)
    : column_(std::move(column)),
      ref_table_(std::move(ref_table)),
      ref_column_(std::move(ref_column)),
      on_delete_(std::move(on_delete)) {}

std::string ForeignKey::definition() const {
    std::string clause = "FOREIGN KEY(" + column_ + ") REFERENCES " + ref_table_ + "(" + ref_column_ + ")";
    if (!on_delete_.empty()) {
        clause += " ON DELETE " + on_delete_;
    }
    return clause;
}

Table::Table(std::string name) : name_(std::move(name)) {}

Table& Table::column(Column column) {
    columns_.push_back(std::move(column));
    return *this;
}

Table& Table::foreign_key(ForeignKey key) {
    foreign_keys_.push_back(std::move(key));
    return *this;
}

std::string Table::create_statement() const {
    std::ostringstream out;
    out << "CREATE TABLE IF NOT EXISTS " << name_ << " (";
    bool first = true;
    for (const auto& column : columns_) {
        if (!first) {
            out << ", ";
        }
        out << column.definition();
        first = false;
    }
    for (const auto& key : foreign_keys_) {
        if (!first) {
            out << ", ";
        }
        out << key.definition();
        first = false;
    }
    out << ")";
    return out.str();
}

Schema& Schema::table(Table table) {
    tables_.push_back(std::move(table));
    return *this;
}

void Schema::create(Database& db) const {
    for (const auto& table : tables_) {
        db.exec(table.create_statement());
    }
}

}  // namespace sqlite_writer
