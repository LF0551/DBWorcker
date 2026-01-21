#include "sqlite_writer/Transaction.hpp"

#include "sqlite_writer/Database.hpp"

namespace sqlite_writer {

Transaction::Transaction(Database& db) : db_(&db) {
    db_->begin_transaction();
}

Transaction::~Transaction() {
    if (db_ != nullptr && !committed_ && !rolled_back_) {
        db_->rollback_transaction();
    }
}

void Transaction::commit() {
    if (db_ != nullptr && !committed_ && !rolled_back_) {
        db_->commit_transaction();
        committed_ = true;
    }
}

void Transaction::rollback() {
    if (db_ != nullptr && !committed_ && !rolled_back_) {
        db_->rollback_transaction();
        rolled_back_ = true;
    }
}

}  // namespace sqlite_writer
