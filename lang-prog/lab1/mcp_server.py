from pathlib import Path

from fastapi import FastAPI, Response

BASE = Path("md")
BASE.mkdir(exist_ok=True)
app = FastAPI()

TOOLS = [
    {
        "name": "list_md",
        "description": "Список .md файлов",
        "inputSchema": {"type": "object", "properties": {}},
    },
    {
        "name": "read_md",
        "description": "Прочитать .md файл",
        "inputSchema": {
            "type": "object",
            "properties": {"name": {"type": "string"}},
            "required": ["name"],
        },
    },
    {
        "name": "create_md",
        "description": "Создать .md файл",
        "inputSchema": {
            "type": "object",
            "properties": {"name": {"type": "string"}, "content": {"type": "string"}},
            "required": ["name", "content"],
        },
    },
]


def list_md():
    return "\n".join(sorted(path.name for path in BASE.glob("*.md")))


def read_md(name):
    return (BASE / name).read_text(encoding="utf-8")


def create_md(name, content):
    path = BASE / name
    if path.exists():
        raise ValueError("Файл уже существует")
    path.write_text(content, encoding="utf-8")
    return f"Создан {name}"


@app.post("/mcp")
async def mcp(body: dict):
    method = body.get("method")
    if method == "notifications/initialized":
        return Response(status_code=202)
    if method == "initialize":
        result = {
            "protocolVersion": "2025-06-18",
            "capabilities": {"tools": {}},
            "serverInfo": {"name": "md-mcp", "version": "1.0"},
        }
    elif method == "tools/list":
        result = {"tools": TOOLS}
    elif method == "tools/call":
        name = body["params"]["name"]
        arguments = body["params"].get("arguments", {})
        try:
            if name == "list_md":
                text = list_md()
            elif name == "read_md":
                text = read_md(arguments["name"])
            elif name == "create_md":
                text = create_md(arguments["name"], arguments["content"])
            else:
                raise ValueError("Неизвестный инструмент")
            result = {"content": [{"type": "text", "text": text}], "isError": False}
        except Exception as error:
            result = {"content": [{"type": "text", "text": str(error)}], "isError": True}
    else:
        return {
            "jsonrpc": "2.0",
            "id": body.get("id"),
            "error": {"code": -32601, "message": "Method not found"},
        }
    return {"jsonrpc": "2.0", "id": body.get("id"), "result": result}


if __name__ == "__main__":
    import uvicorn

    uvicorn.run(app, host="0.0.0.0", port=8100)
