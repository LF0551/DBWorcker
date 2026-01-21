#include "sqlite_writer/Database.hpp"
#include "sqlite_writer/Schema.hpp"
#include "sqlite_writer/SqliteError.hpp"
#include "sqlite_writer/Transaction.hpp"
#include "sqlite_writer/Writer.hpp"

#include <iostream>

using namespace sqlite_writer;

int main() {
    try {
        Database db("example.db", Database::Options{.enable_wal = true, .synchronous = "NORMAL"});

        Schema schema;
        schema.table(Table("users")
                         .column(Column("id", "INTEGER").primary_key(true))
                         .column(Column("name", "TEXT").not_null().unique())
                         .column(Column("email", "TEXT").not_null()))
            .table(Table("events")
                       .column(Column("id", "INTEGER").primary_key(true))
                       .column(Column("user_id", "INTEGER").not_null())
                       .column(Column("type", "TEXT").not_null())
                       .column(Column("created_at", "TEXT").not_null().default_value("CURRENT_TIMESTAMP"))
                       .foreign_key(ForeignKey("user_id", "users", "id", "CASCADE")));
        schema.create(db);

        Writer writer(db);
        Transaction tx(db);

        writer.insert("users", {"name", "email"}, {std::string("Alice"), std::string("alice@example.com")});
        writer.insert("events", {"user_id", "type"}, {std::int64_t{1}, std::string("login")});

        writer.upsert("users", {"name"}, {"name", "email"},
                      {std::string("Alice"), std::string("alice@newdomain.com")});

        writer.update("users", {{"email", std::string("alice@updated.com")}},
                      WhereClause{"WHERE name = ?", {std::string("Alice")}});

        tx.commit();

        std::cout << "Database operations completed successfully." << std::endl;
        return 0;
    } catch (const SqliteError& err) {
        std::cerr << "SQLite error (" << err.code() << "): " << err.what() << std::endl;
    } catch (const std::exception& err) {
        std::cerr << "Error: " << err.what() << std::endl;
    }
    return 1;
}
