import json
import os

import httpx
from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.responses import FileResponse

API_KEY = os.environ["API_KEY"]
HEADERS = {
    "Authorization": f"Bearer {API_KEY}",
    "Content-Type": "application/json",
}
MODEL = "deepseek/deepseek-v4.1-flash-1017"
API_URL = "https://routerai.ru/api/v1/chat/completions"
MCP_URL = os.getenv("MCP_URL", "http://127.0.0.1:8100/mcp")

app = FastAPI()

TOOLS = [
    {
        "type": "function",
        "function": {
            "name": "list_md",
            "description": "Список .md файлов",
            "parameters": {"type": "object", "properties": {}},
        },
    },
    {
        "type": "function",
        "function": {
            "name": "read_md",
            "description": "Прочитать .md файл",
            "parameters": {
                "type": "object",
                "properties": {"name": {"type": "string"}},
                "required": ["name"],
            },
        },
    },
    {
        "type": "function",
        "function": {
            "name": "create_md",
            "description": "Создать .md файл",
            "parameters": {
                "type": "object",
                "properties": {"name": {"type": "string"}, "content": {"type": "string"}},
                "required": ["name", "content"],
            },
        },
    },
]


async def call_mcp(client, name, arguments):
    body = {
        "jsonrpc": "2.0",
        "id": 1,
        "method": "tools/call",
        "params": {"name": name, "arguments": arguments},
    }
    response = await client.post(MCP_URL, json=body)
    return response.json()["result"]["content"][0]["text"]


@app.get("/")
def read_root():
    return FileResponse("index.html")


@app.websocket("/ws")
async def websocket_endpoint(websocket: WebSocket):
    await websocket.accept()
    messages = []
    try:
        async with httpx.AsyncClient(timeout=60.0) as client:
            while True:
                user_text = await websocket.receive_text()
                messages.append({"role": "user", "content": user_text})
                answer = "Не удалось получить ответ"
                try:
                    for _ in range(4):
                        payload = {"model": MODEL, "messages": messages, "tools": TOOLS}
                        response = await client.post(API_URL, headers=HEADERS, json=payload)
                        response.raise_for_status()
                        message = response.json()["choices"][0]["message"]
                        messages.append(message)
                        if not message.get("tool_calls"):
                            answer = message.get("content") or ""
                            break
                        for tool_call in message["tool_calls"]:
                            arguments = json.loads(tool_call["function"]["arguments"] or "{}")
                            text = await call_mcp(client, tool_call["function"]["name"], arguments)
                            messages.append(
                                {
                                    "role": "tool",
                                    "tool_call_id": tool_call["id"],
                                    "content": text,
                                }
                            )
                except Exception as error:
                    answer = f"Ошибка: {error}"
                await websocket.send_json({"reply": answer})
    except WebSocketDisconnect:
        print("WebSocket disconnected")


if __name__ == "__main__":
    import uvicorn

    uvicorn.run("chat_server:app", host="127.0.0.1", port=8200)
