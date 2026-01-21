#pragma once

#include <string>
#include <utility>
#include <vector>

namespace sqlite_writer {

class Database;

class Column {
public:
    Column(std::string name, std::string type);

    Column& primary_key(bool autoincrement = false);
    Column& not_null();
    Column& unique();
    Column& default_value(std::string value_expression);
    Column& references(std::string table, std::string column, std::string on_delete = {});

    const std::string& name() const noexcept { return name_; }
    std::string definition() const;

private:
    std::string name_;
    std::string type_;
    std::vector<std::string> constraints_;
};

class ForeignKey {
public:
    ForeignKey(std::string column, std::string ref_table, std::string ref_column, std::string on_delete);
    std::string definition() const;

private:
    std::string column_;
    std::string ref_table_;
    std::string ref_column_;
    std::string on_delete_;
};

class Table {
public:
    explicit Table(std::string name);

    Table& column(Column column);
    Table& foreign_key(ForeignKey key);

    const std::string& name() const noexcept { return name_; }
    std::string create_statement() const;

private:
    std::string name_;
    std::vector<Column> columns_;
    std::vector<ForeignKey> foreign_keys_;
};

class Schema {
public:
    Schema& table(Table table);
    void create(Database& db) const;

private:
    std::vector<Table> tables_;
};

}  // namespace sqlite_writer
