#pragma once

#include <string>

namespace money::config {

// Process-wide settings read once from the environment at startup. Secrets
// never live in config.json; Drogon's config file does not expand ${ENV}.
struct AppConfig {
    // PostgreSQL, registered in main.cc as the "default" DbClient.
    std::string db_host{"127.0.0.1"};
    int db_port{5432};
    std::string db_name{"money"};
    std::string db_user{"money"};
    std::string db_password;
    int db_connections{4};

    // Throws std::invalid_argument naming the bad variable.
    static void load();
    static const AppConfig& instance();
};

}  // namespace money::config
