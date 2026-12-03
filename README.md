# search_engine

Локальный поисковый движок для корпоративного портала: консольное приложение на C++17, которое индексирует текстовые файлы, обрабатывает поисковые запросы из JSON-файла и сохраняет ранжированные результаты в `answers.json`.

## Как это работает

1. Из `config.json` читаются название движка, версия, максимальное число ответов на запрос и список файлов для поиска.
2. Документы индексируются: для каждого слова строится инвертированный индекс (в какой документ слово входит и сколько раз). Каждый документ индексируется в отдельном потоке.
3. Запросы читаются из `requests.json`. Каждый запрос разбивается на уникальные слова.
4. Для каждого найденного документа считается абсолютная релевантность (сумма количества вхождений слов запроса), затем относительная (деление на максимальную абсолютную среди найденных документов).
5. Документы сортируются по убыванию релевантности, список обрезается до `max_responses`, результат записывается в `answers.json`.

Идентификатор документа (`docid`) соответствует порядку файлов в поле `files`, идентификатор запроса (`request001`, `request002`, ...) соответствует порядку запросов в `requests.json`.

## Стек технологий

- C++17
- CMake (минимум 3.14)
- [nlohmann/json](https://github.com/nlohmann/json) 3.11.3 для работы с JSON
- [GoogleTest](https://github.com/google/googletest) для модульных тестов
- `std::thread` для параллельной индексации

Обе библиотеки скачиваются автоматически при конфигурации проекта (`FetchContent`), поэтому нужен доступ в интернет.

## Структура проекта

```
search_engine/
├── CMakeLists.txt
├── config.json
├── requests.json
├── resources/            тексты для поиска
├── include/              converter_json.h, inverted_index.h, search_server.h
├── src/                  реализация классов и main.cpp
└── tests/                модульные тесты
```

Классы: `ConverterJSON` (работа с JSON-файлами), `InvertedIndex` (инвертированный индекс), `SearchServer` (поиск и расчёт релевантности).

## Сборка и запуск

Нужны компилятор с поддержкой C++17 и потоков (GCC, Clang, MSVC; для MinGW нужна версия с posix-потоками) и CMake.

```
cd search_engine
mkdir build
cd build
cmake ..
cmake --build .
```

Запуск приложения выполняется из папки `build`:

```
./search_engine
```

На Windows: `search_engine.exe`.

При сборке файлы `config.json` и `requests.json` копируются в папку с исполняемым файлом. Пути к документам в `config.json` (`../resources/file001.txt`) заданы относительно папки `build`, поэтому запускать программу нужно именно оттуда. После запуска в этой же папке появляется `answers.json`.

Запуск тестов (из папки `build`):

```
ctest --output-on-failure
```

или напрямую `./search_engine_tests`.

В CLion достаточно открыть папку проекта, выбрать цель `search_engine` и запустить. Рабочая директория должна быть папкой сборки (`cmake-build-debug`), где лежат скопированные `config.json` и `requests.json`.

## Формат файлов

`config.json`:

```json
{
    "config": {
        "name": "SkillboxSearchEngine",
        "version": "0.1",
        "max_responses": 5
    },
    "files": [
        "../resources/file001.txt",
        "../resources/file002.txt"
    ]
}
```

`requests.json`:

```json
{
    "requests": [
        "milk water",
        "sugar"
    ]
}
```

`answers.json`:

```json
{
    "answers": {
        "request001": {
            "result": "true",
            "relevance": [
                { "docid": 2, "rank": 1.0 },
                { "docid": 1, "rank": 0.4 }
            ]
        },
        "request002": {
            "result": "false"
        }
    }
}
```

## Обработка ошибок

- нет файла `config.json`: `config file is missing`
- в конфиге нет поля `config`: `config file is empty`
- версия в конфиге не совпадает с версией приложения (`0.1`): `config.json has incorrect file version`
- файл из списка `files` не найден: в консоль выводится сообщение, работа продолжается, `docid` остальных файлов не сдвигаются
- `max_responses` не указано: используется значение 5
