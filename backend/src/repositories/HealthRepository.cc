#include "repositories/HealthRepository.h"

namespace money::repositories {

drogon::Task<void> HealthRepository::pingCoro() {
    co_await db_->execSqlCoro("SELECT 1");
}

}  // namespace money::repositories
