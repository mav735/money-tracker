# Money Tracker

Мобильное приложение для учёта личных финансов: счета и переводы между ними, доходы и расходы, дерево категорий и теги, займы, совместные покупки и частичные возвраты, импорт операций из чеков через ChatGPT. Все функции учёта доступны без подписки.

Этот репозиторий — backend: REST API на Drogon (C++20) и PostgreSQL.

## Структура

| Путь | Что там |
| --- | --- |
| `backend/` | REST API на Drogon (C++20) |
| `migrations/backend/` | Миграции PostgreSQL (golang-migrate) |
| `docker/dockerfiles/` | Dockerfile сервисов |
| `docs/api/openapi.yaml` | Контракт API |

## Запуск

Нужен только Docker.

```bash
cp .env.example .env   # задать POSTGRES_PASSWORD
docker compose up -d --build
curl http://127.0.0.1:8080/v1/health
```

`compose.yml` поднимает PostgreSQL, применяет миграции одноразовым контейнером `migrate` и запускает backend на `127.0.0.1:${BACKEND_PORT:-8080}`.

## Соглашения

Правила для разработчиков и агентов — в [`AGENTS.md`](AGENTS.md).
