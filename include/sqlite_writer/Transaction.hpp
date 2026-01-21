#pragma once

namespace sqlite_writer {

class Database;

class Transaction {
public:
    explicit Transaction(Database& db);
    ~Transaction();

    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;
    Transaction(Transaction&& other) = delete;
    Transaction& operator=(Transaction&& other) = delete;

    void commit();
    void rollback();

private:
    Database* db_;
    bool committed_ = false;
    bool rolled_back_ = false;
};

}  // namespace sqlite_writer
