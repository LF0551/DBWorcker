#include "sqlite_writer/Database.hpp"
#include "sqlite_writer/Schema.hpp"
#include "sqlite_writer/Statement.hpp"
#include "sqlite_writer/Transaction.hpp"
#include "sqlite_writer/Writer.hpp"

#include <cassert>
#include <iostream>

using namespace sqlite_writer;

namespace {
void setup_schema(Database& db) {
    Schema schema;
    schema.table(Table("users")
                     .column(Column("id", "INTEGER").primary_key(true))
                     .column(Column("name", "TEXT").not_null().unique())
                     .column(Column("email", "TEXT").not_null()))
        .table(Table("events")
                   .column(Column("id", "INTEGER").primary_key(true))
                   .column(Column("user_id", "INTEGER").not_null())
                   .column(Column("type", "TEXT").not_null())
                   .foreign_key(ForeignKey("user_id", "users", "id", "CASCADE")));
    schema.create(db);
}

std::int64_t query_count(Database& db, const std::string& table) {
    auto stmt = db.prepare("SELECT COUNT(*) FROM " + table);
    bool has_row = stmt.step();
    assert(has_row);
    return stmt.column_int64(0);
}
}  // namespace

int main() {
    Database db(":memory:");
    setup_schema(db);

    Writer writer(db);
    {
        Transaction tx(db);
        writer.insert("users", {"name", "email"}, {std::string("Alice"), std::string("alice@example.com")});
        tx.commit();
    }

    assert(query_count(db, "users") == 1);

    writer.upsert("users", {"name"}, {"name", "email"},
                  {std::string("Alice"), std::string("alice+upsert@example.com")});

    {
        auto stmt = db.prepare("SELECT email FROM users WHERE name = ?");
        stmt.bind(1, std::string("Alice"));
        bool has_row = stmt.step();
        assert(has_row);
        assert(stmt.column_text(0) == "alice+upsert@example.com");
    }

    {
        Transaction tx(db);
        writer.insert("users", {"name", "email"}, {std::string("Bob"), std::string("bob@example.com")});
        tx.rollback();
    }

    assert(query_count(db, "users") == 1);

    std::cout << "All tests passed." << std::endl;
    return 0;
}
