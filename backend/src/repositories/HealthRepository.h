#pragma once

#include <drogon/orm/DbClient.h>
#include <drogon/utils/coroutine.h>

#include <memory>

namespace money::repositories {

class HealthRepository {
   public:
    explicit HealthRepository(std::shared_ptr<drogon::orm::DbClient> db) : db_(std::move(db)) {}

    // SELECT 1; throws when the database is unreachable.
    drogon::Task<void> pingCoro();

   private:
    std::shared_ptr<drogon::orm::DbClient> db_;
};

}  // namespace money::repositories
