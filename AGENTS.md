# AGENTS.md

Conventions for humans and AI agents working in this repo. Be brief in comments, docs and plans.

Never mention your identity in commits, comments or PRs, and never add a Co-Authored-By trailer.

## Workflow

- `main` is always deployable. Every logical piece of work lands through its own branch and pull request.
- Branch names: `feat/<topic>`, `fix/<topic>`, `chore/<topic>`, `docs/<topic>`.
- Commit messages follow Conventional Commits (`feat(backend): ...`).
- Do not break a paragraph across several lines in Markdown.

## Read Drogon's docs before you touch the backend

The backend is Drogon v1.9.13 (C++20). Before adding, changing or refactoring anything in `backend/`, consult the framework's own documentation: it is the source of truth, and the notes below can drift.

Required reading by topic:

- Controllers and routing: wiki `ENG-04` and `ENG-04-2` (parameter mapping), `lib/inc/drogon/HttpController.h`.
- Filters and middleware: wiki `ENG-05`, the `HttpFilter` and `HttpMiddleware` headers in `lib/inc/`.
- Database: wiki `ENG-08-1` (DbClient) and `ENG-08-2` (Transaction), `orm_lib/inc/drogon/orm/DbClient.h` and `SqlBinder.h`.
- Coroutines: wiki `ENG-17`, `lib/inc/drogon/utils/coroutine.h`.
- Plugins: wiki `ENG-10`.
- Configuration: `config.example.json` at the pinned tag is the canonical knob list, `lib/src/ConfigLoader.cc` the canonical reader.

Wiki: `https://github.com/drogonframework/drogon/wiki`. Source at the pinned tag (`DROGON_VERSION` in `docker/dockerfiles/backend.Dockerfile`): `https://github.com/drogonframework/drogon/blob/<tag>/<path>`.

Rules of engagement:

1. Follow the documented idiom even when a shortcut would work: `HttpController<T>` with `METHOD_LIST_BEGIN/END`, `drogon::Task<HttpResponsePtr>` coroutine handlers, `drogon::Plugin<T>` for background work, fully-qualified filter names in `ADD_METHOD_TO` constraints.
2. Verify the API against the pinned version, not against memory or older tutorials.
3. When the docs and this file disagree, the docs are right: update this file.
4. Do not introduce a Drogon feature without reading its docs page first.

## Backend layers

Layers go one way: controllers -> services -> repositories. Controllers parse and validate HTTP and never hold SQL; services hold the accounting rules and never touch HTTP types; repositories hold SQL and nothing else.

Every error answer has the body `{"code": "...", "message": "..."}` built with `utils::makeError`; `code` is a stable token the mobile app can switch on.

## Repositories own all SQL

Every database operation goes through a class under `backend/src/repositories/` named `<Domain>Repository` (`AccountRepository`, `OperationRepository`, `CategoryRepository`). Controllers, services and plugins never call `execSqlCoro` / `execSqlSync` directly; if no repository fits, create one. One repository per table or domain concept; a join belongs to the repository whose primary table drives the query.

```cpp
namespace money::repositories {

class <Domain>Repository {
   public:
    explicit <Domain>Repository(std::shared_ptr<drogon::orm::DbClient> db) : db_(std::move(db)) {}

    drogon::Task<...> someQueryCoro(...);

   private:
    std::shared_ptr<drogon::orm::DbClient> db_;
};

}  // namespace money::repositories
```

- Repository methods are coroutines (`Task<T>` + `co_await db_->execSqlCoro`). A sync method is legal only for a caller on a thread Drogon did not create; `db_clients.is_fast` must then stay `false`.
- Repository methods take the owner (`user_id`) and never look a row up by its id alone: one user must never read or change another user's data.
- A change that touches several rows of one operation (a split, a repayment, a transfer) runs in one transaction (`newTransactionCoro`).

Pitfalls:

- No `co_await` inside a ternary: split it into `if/else`.
- Never build a temporary inside a `co_await` full-expression (an inline aggregate, a ternary, an inline `std::string`): GCC destroys it twice and the coroutine frame teardown aborts with `free(): invalid pointer`. Hoist it into a named local first.

## Money

- Amounts are integers in minor units (kopecks), `BIGINT` in SQL and `std::int64_t` in C++, with an ISO 4217 currency code next to them. Never `double`, never `float`.
- Rounding of a split is explicit and deterministic: the parts always add up to the original amount.

## Database

- Migrations are golang-migrate pairs `migrations/backend/NNNNNN_name.up.sql` / `.down.sql`. Never edit a migration that reached `main`; add a new one.
- Statuses, operation kinds and other enums are `TEXT` + `CHECK`, kept in sync with the C++ code and `docs/api/openapi.yaml`.

## Filters

Auth and rate limiting are `drogon::HttpFilter<T>` subclasses in `backend/src/filters/`, attached in the controller's `ADD_METHOD_TO` constraint list by fully-qualified class name (`"money::filters::AuthFilter"`).

## OpenAPI is the contract

Every endpoint is documented in `docs/api/openapi.yaml`. Keep status codes, request bodies and examples in sync with the implementation.
