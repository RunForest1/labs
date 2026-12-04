# Чат с DeepSeek и MCP

Веб-чат на WebSocket с моделью DeepSeek V4.1 Flash. Модель может вызывать три
инструмента MCP-сервера и работать с локальными `.md` файлами.

## Требования

- Python 3.15 (проверено на 3.15.2)
- Зависимости: `fastapi[standard]`
- Переменная окружения `API_KEY`

## Запуск

1. Создать и активировать виртуальное окружение:

   ```bash
   python3.15 -m venv .venv
   ```

   Windows:

   ```powershell
   .venv\Scripts\activate
   ```

   Linux/macOS:

   ```bash
   source .venv/bin/activate
   ```

2. Установить зависимости:

   ```bash
   pip install "fastapi[standard]"
   ```

3. Задать ключ API:

   Windows PowerShell:

   ```powershell
   $env:API_KEY="sk-..."
   ```

   Linux/macOS:

   ```bash
   export API_KEY="sk-..."
   ```

4. Запустить MCP-сервер (порт 8100):

   ```bash
   python mcp_server.py
   ```

5. Запустить чат-сервер (порт 8200):

   ```bash
   python chat_server.py
   ```

6. Открыть в браузере: <http://127.0.0.1:8200/>

## Переменные окружения

- `API_KEY` — ключ RouterAI (обязательно)
- `MCP_URL` — адрес MCP-сервера, по умолчанию `http://127.0.0.1:8100/mcp`

Модель: `deepseek/deepseek-v4.1-flash-1017` через
`https://routerai.ru/api/v1/chat/completions`.

## MCP-сервер

`.md` файлы лежат в папке `md/` рядом с `mcp_server.py`. Поддерживаются операции:

- `list_md` — получить список `.md` файлов;
- `read_md` — прочитать файл по имени;
- `create_md` — создать новый файл; если файл уже существует, возвращается ошибка.

MCP работает по HTTP и слушает `0.0.0.0:8100`, поэтому доступен в локальной сети:
`http://<IP-адрес>:8100/mcp`. Используется JSON-RPC 2.0: `initialize`,
`tools/list`, `tools/call`.

## Демонстрация

`demo.gif` в корне репозитория.

## Структура

- `chat_server.py` — WebSocket-чат, запросы к LLM и вызовы MCP;
- `mcp_server.py` — MCP-сервер с тремя операциями над `.md`;
- `index.html` — фронтенд без фреймворков.
