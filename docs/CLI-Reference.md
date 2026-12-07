# RUPT Bot CLI Reference

RUPT Bot CLI v1.0.0 — официальная командная строка для управления ботами Duzzter.

## Синтаксис

```
rupt bot <команда> [параметры]
```

Или просто:

```
rupt-bot <команда> [параметры]
```

## Команды

### Создание ботов

#### rupt bot create

Создаёт нового бота в платформе Duzzter.

```
rupt bot create --name <имя> [--runtime <runtime>]
```

**Параметры:**
- `--name` — имя бота (обязательно)
- `--runtime` — runtime (по умолчанию: `rupt`)

**Пример:**
```
rupt bot create --name my-echo-bot
```

#### rupt bot init

Инициализирует локальный проект бота. Создаёт файлы `rupt-bot.json` и `main.rupt`.

```
rupt bot init [--name <имя>]
```

**Пример:**
```
rupt bot init --name my-bot
```

#### rupt bot clone

Клонирует существующего бота из Duzzter.

```
rupt bot clone --bot-id <ID> [--target <путь>]
```

**Пример:**
```
rupt bot clone --bot-id bot_123 --target ./my-bot
```

#### rupt bot list

Выводит список ваших ботов в Duzzter.

```
rupt bot list
```

### Авторизация

#### rupt bot login

Выполняет вход в Duzzter.

```
rupt bot login [--email <email>] [--password <пароль>]
```

**Пример:**
```
rupt bot login --email user@example.com --password mypass
```

#### rupt bot logout

Выполняет выход из Duzzter и очищает учетные данные.

```
rupt bot logout
```

#### rupt bot auth status

Показывает статус авторизации.

```
rupt bot auth status
```

### Разработка

#### rupt bot build

Собирает бота (компиляция сценариев RUPT в байткод).

```
rupt bot build
```

#### rupt bot test

Запускает тесты бота.

```
rupt bot test
```

#### rupt bot validate

Проверяет валидность проекта бота.

```
rupt bot validate
```

#### rupt bot debug

Переводит бота в режим отладки.

```
rupt bot debug
```

### Управление

#### rupt bot run

Запускает бота в инфраструктуре Duzzter.

**Требования:**
1. Проект инициализирован (`rupt bot init`)
2. Пользователь авторизован (`rupt bot login`)
3. Бот опубликован (`rupt bot publish`)

```
rupt bot run
```

**Пример вывода:**
```
Бот 'my-bot' запущен в Duzzter.
ID: bot_12345
Статус: RUNNING
```

#### rupt bot stop

Останавливает бота.

```
rupt bot stop
```

#### rupt bot restart

Перезапускает бота.

```
rupt bot restart
```

#### rupt bot status

Показывает текущий статус бота.

```
rupt bot status
```

**Возможные статусы:**
- `CREATED` — создан
- `BUILDING` — сборка
- `BUILT` — собран
- `PUBLISHED` — опубликован
- `INSTALLING` — установка
- `CONNECTING` — подключение
- `RUNNING` — запущен
- `STOPPING` — остановка
- `STOPPED` — остановлен
- `DISCONNECTED` — отключён
- `ERROR` — ошибка
- `DISABLED` — отключён

#### rupt bot logs

Выводит логи бота.

```
rupt bot logs [--lines <N>] [--follow]
```

**Пример:**
```
rupt bot logs --lines 100
```

### Публикация

#### rupt bot publish

Опубликовывает бота в Duzzter.

```
rupt bot publish [--bot-id <ID>]
```

#### rupt bot unpublish

Снимает бота с публикации.

```
rupt bot unpublish [--bot-id <ID>]
```

#### rupt bot version

Показывает версию бота.

```
rupt bot version
```

#### rupt bot rollback

Откатывает бота к предыдущей версии.

```
rupt bot rollback --version <версия>
```

### Скачивание и установка

#### rupt bot download

Скачивает пакет бота с manifest, конфигурацией, сценариями и Runtime Agent.

```
rupt bot download --bot-id <ID> [--output <путь>]
```

**Содержимое пакета:**
- `rupt-bot.json` — manifest
- `main.rupt` — сценарий бота
- `INSTALL.md` — инструкция по установке
- Runtime Agent (для связи с Duzzter)

**Важно:** пакет не является автономной платформой. Бот выполняется только в инфраструктуре Duzzter.

#### rupt bot install

Устанавливает Runtime Agent на собственный хостинг/VPS.

```
rupt bot install [--bot-id <ID>] [--package <путь>]
```

**Шаги установки:**
1. Проверка ОС и архитектуры
2. Проверка системных зависимостей
3. Установка Runtime Agent
4. Настройка подключения к Duzzter
5. Создание безопасного хранилища credentials
6. Проверка соединения
7. Регистрация хостинга в Duzzter

#### rupt bot deploy

Развёртывает бота на зарегистрированном хостинге.

```
rupt bot deploy --bot-id <ID>
```

#### rupt bot update

Обновляет бота до последней версии.

```
rupt bot update --bot-id <ID>
```

#### rupt bot uninstall

Удаляет бота и отключает хостинг от Duzzter.

```
rupt bot uninstall
```

### Диагностика

#### rupt bot doctor

Выполняет полную проверку системы.

```
rupt bot doctor
```

#### rupt bot connection

Проверяет соединение с Duzzter API.

```
rupt bot connection
```

#### rupt bot resources

Показывает ресурсы бота (CPU, RAM, сеть).

```
rupt bot resources
```

## Прочие команды

```
rupt bot --help       Справка
rupt bot --version    Версия CLI
```

## Статусы бота

| Статус | Описание |
|--------|----------|
| CREATED | Бот создан, но не инициализирован |
| BUILDING | Идёт сборка |
| BUILT | Бот собран |
| PUBLISHED | Бот опубликован в Duzzter |
| INSTALLING | Установка на хостинг |
| CONNECTING | Подключение к Duzzter |
| RUNNING | Бот запущен и работает |
| STOPPING | Идёт остановка |
| STOPPED | Бот остановлен |
| DISCONNECTED | Сотеряно соединение с Duzzter |
| ERROR | Произошла ошибка |
| DISABLED | Бот отключён администратором |

## Безопасность

- Учетные данные хранятся в зашифрованном виде в `~/.rupt-bot/credentials.json`
- Постоянные API-ключи не включаются в скачиваемые архивы
- Каждый хостинг имеет уникальный идентификатор
- Поддерживается отзыв доступа и ротация токенов
- Агент не имеет произвольного доступа к файловой системе
- Весь аудит действий ведётся на стороне Duzzter
