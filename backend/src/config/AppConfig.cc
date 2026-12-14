#include "config/AppConfig.h"

#include <cstdlib>
#include <stdexcept>
#include <string>

namespace money::config {

namespace {

AppConfig g_config;

std::string envOr(const char* name, std::string fallback = {}) {
    const char* v = std::getenv(name);
    return v ? std::string(v) : fallback;
}

int envInt(const char* name, int fallback) {
    const std::string v = envOr(name);
    if (v.empty()) return fallback;
    std::size_t used = 0;
    int n = 0;
    try {
        n = std::stoi(v, &used);
    } catch (const std::exception&) {
        throw std::invalid_argument(std::string(name) + " must be an integer");
    }
    if (used != v.size()) throw std::invalid_argument(std::string(name) + " must be an integer");
    return n;
}

}  // namespace

void AppConfig::load() {
    AppConfig cfg;
    cfg.db_host = envOr("DB_HOST", cfg.db_host);
    cfg.db_port = envInt("DB_PORT", cfg.db_port);
    if (cfg.db_port <= 0 || cfg.db_port > 65535) throw std::invalid_argument("DB_PORT must be 1-65535");
    cfg.db_name = envOr("DB_NAME", cfg.db_name);
    cfg.db_user = envOr("DB_USER", cfg.db_user);
    cfg.db_password = envOr("DB_PASSWORD");
    cfg.db_connections = envInt("DB_CONNECTIONS", cfg.db_connections);
    if (cfg.db_connections <= 0) throw std::invalid_argument("DB_CONNECTIONS must be positive");
    g_config = std::move(cfg);
}

const AppConfig& AppConfig::instance() { return g_config; }

}  // namespace money::config
