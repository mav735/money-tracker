#include <drogon/drogon.h>
#include <drogon/orm/DbConfig.h>

#include <cstdio>
#include <cstdlib>
#include <string>

#include "config/AppConfig.h"
#include "utils/ErrorResponse.h"

namespace {

// Stable code for an error Drogon produced itself.
const char* errorCode(drogon::HttpStatusCode status) {
    switch (status) {
        case drogon::k400BadRequest: return "BAD_REQUEST";
        case drogon::k404NotFound: return "NOT_FOUND";
        case drogon::k405MethodNotAllowed: return "METHOD_NOT_ALLOWED";
        default: return static_cast<int>(status) >= 500 ? "INTERNAL_ERROR" : "REQUEST_REJECTED";
    }
}

// LOG_LEVEL (TRACE, DEBUG, INFO, WARN, ERROR) overrides config.json per environment.
void applyLogLevelFromEnv() {
    const char* raw = std::getenv("LOG_LEVEL");
    if (raw == nullptr || *raw == '\0') return;
    const std::string level = raw;
    if (level == "TRACE") drogon::app().setLogLevel(trantor::Logger::kTrace);
    else if (level == "DEBUG") drogon::app().setLogLevel(trantor::Logger::kDebug);
    else if (level == "INFO") drogon::app().setLogLevel(trantor::Logger::kInfo);
    else if (level == "WARN") drogon::app().setLogLevel(trantor::Logger::kWarn);
    else if (level == "ERROR") drogon::app().setLogLevel(trantor::Logger::kError);
    else LOG_WARN << "unknown LOG_LEVEL '" << level << "', keeping config.json level";
}

}  // namespace

int main(int argc, char* argv[]) {
    // stdout is a pipe under docker; force line buffering so logs show up live.
    std::setvbuf(stdout, nullptr, _IOLBF, 0);

    const std::string config_path = (argc > 1) ? argv[1] : "config.json";
    drogon::app().loadConfigFile(config_path);
    try {
        money::config::AppConfig::load();
    } catch (const std::exception& e) {
        LOG_FATAL << "backend: bad configuration: " << e.what();
        return EXIT_FAILURE;
    }
    applyLogLevelFromEnv();

    // Register the database before run(): handlers fetch it by name "default".
    {
        const auto& cfg = money::config::AppConfig::instance();
        drogon::orm::PostgresConfig pg{
            /*host*/ cfg.db_host,
            /*port*/ static_cast<unsigned short>(cfg.db_port),
            /*databaseName*/ cfg.db_name,
            /*username*/ cfg.db_user,
            /*password*/ cfg.db_password,
            /*connectionNumber*/ static_cast<size_t>(cfg.db_connections),
            /*name*/ "default",
            /*isFast*/ false,
            /*characterSet*/ "",
            /*timeout*/ 5.0,
            /*autoBatch*/ false,
            /*connectOptions*/ {},
        };
        drogon::app().addDbClient(pg);
    }

    // API-only service: never serve files from the working directory.
    drogon::app().setFileTypes({});
    drogon::app().setImplicitPageEnable(false);
    // Do not advertise the framework and its version.
    drogon::app().enableServerHeader(false);
    drogon::app().setCustom404Page(money::utils::makeError(drogon::k404NotFound, "NOT_FOUND", "No such endpoint."),
                                   false);

    // Uncaught exceptions become a JSON 500; details stay in the log only.
    drogon::app().setExceptionHandler([](const std::exception& e, const drogon::HttpRequestPtr& req,
                                         std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
        LOG_ERROR << "unhandled exception on " << req->methodString() << " " << req->getPath() << ": " << e.what();
        callback(money::utils::makeError(drogon::k500InternalServerError, "INTERNAL_ERROR",
                                         "An internal error occurred."));
    });

    drogon::app().registerPreSendingAdvice([](const drogon::HttpRequestPtr& req, const drogon::HttpResponsePtr& resp) {
        resp->addHeader("X-Content-Type-Options", "nosniff");
        resp->addHeader("Referrer-Policy", "no-referrer");
        // Every answer is personal financial data or an error: never cache it.
        resp->addHeader("Cache-Control", "no-store");
        // Errors Drogon answers itself (404, 405) are HTML; give every error
        // the same {"code","message"} body. (413 bypasses advices.)
        if (static_cast<int>(resp->getStatusCode()) >= 400 && resp->contentType() != drogon::CT_APPLICATION_JSON) {
            const auto status = resp->getStatusCode();
            const auto json = money::utils::makeError(status, errorCode(status), "Request rejected.");
            resp->setBody(std::string(json->getBody()));
            resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
        }
        // TLS ends at the reverse proxy; pin HTTPS only when the external
        // request really arrived over it.
        if (req->getHeader("X-Forwarded-Proto") == "https") {
            resp->addHeader("Strict-Transport-Security", "max-age=31536000; includeSubDomains");
        }
    });

    drogon::app().run();
    return EXIT_SUCCESS;
}
