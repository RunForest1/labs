import json, re, sqlite3
from io import BytesIO

from fastapi import FastAPI, HTTPException, Request
from fastapi.responses import FileResponse, HTMLResponse, Response
from fastapi.staticfiles import StaticFiles
from xhtml2pdf import pisa

FONT = "@font-face{font-family:pdf;src:url(fonts/DejaVuSans.ttf)}body{font-family:pdf;font-size:12pt}"
MARK = re.compile(r"\{([A-Za-z_]\w*)\}")
app = FastAPI()
app.mount("/static", StaticFiles(directory="static"), name="static")
app.mount("/fonts", StaticFiles(directory="fonts"), name="fonts")
db = sqlite3.connect("templates.db", check_same_thread=False)
db.execute("CREATE TABLE IF NOT EXISTS templates (id INTEGER PRIMARY KEY, name TEXT, html TEXT)")
db.commit()

def run(sql, args=()):
    cur = db.execute(sql, args)
    db.commit()
    return cur

def html_of(tid):
    row = run("SELECT html FROM templates WHERE id = ?", (tid,)).fetchone()
    if not row: raise HTTPException(404, "Шаблон не найден")
    return row[0]

def fill(html, fields):
    parts, last = [], 0
    for m in MARK.finditer(html):
        parts.append(html[last:m.start()].replace("{", "{{").replace("}", "}}"))
        parts.append("{" + m.group(1) + "}")
        last = m.end()
    parts.append(html[last:].replace("{", "{{").replace("}", "}}"))
    try:
        template = eval("t" + repr("".join(parts)), {"__builtins__": {}}, dict(fields))
    except NameError as error:
        raise HTTPException(400, f"Не передано поле: {error.name}")
    out = []
    for s, value in zip(template.strings, template.interpolations + ("",)):
        out.append(s + str(getattr(value, "value", "")))
    return "".join(out)

def page(html, fields):
    return f"<html><head><style>{FONT}</style></head><body>{fill(html, fields)}</body></html>"

@app.get("/")
def index():
    return FileResponse("index.html")

@app.get("/templates")
def list_templates():
    rows = run("SELECT id, name FROM templates ORDER BY id").fetchall()
    return [{"id": r[0], "name": r[1]} for r in rows]

@app.post("/templates")
def create_template(body: dict):
    cur = run("INSERT INTO templates (name, html) VALUES (?, ?)", (body.get("name", ""), body.get("html", "")))
    return {"id": cur.lastrowid}

@app.get("/templates/{tid}")
def read_template(tid: int):
    row = run("SELECT id, name, html FROM templates WHERE id = ?", (tid,)).fetchone()
    if not row: raise HTTPException(404, "Шаблон не найден")
    return {"id": row[0], "name": row[1], "html": row[2]}

@app.put("/templates/{tid}")
def update_template(tid: int, body: dict):
    cur = run("UPDATE templates SET name = ?, html = ? WHERE id = ?", (body.get("name", ""), body.get("html", ""), tid))
    if cur.rowcount == 0: raise HTTPException(404, "Шаблон не найден")
    return {"id": tid}

@app.delete("/templates/{tid}")
def delete_template(tid: int):
    cur = run("DELETE FROM templates WHERE id = ?", (tid,))
    if cur.rowcount == 0: raise HTTPException(404, "Шаблон не найден")
    return {"deleted": tid}

@app.post("/render/{tid}")
def render(tid: int, fields: dict[str, str]):
    pdf = BytesIO()
    pisa.CreatePDF(page(html_of(tid), fields), dest=pdf, encoding="utf-8", path=".")
    return Response(pdf.getvalue(), media_type="application/pdf", headers={"Content-Disposition": f'attachment; filename="document-{tid}.pdf"'})

@app.get("/preview/{tid}")
async def preview(tid: int, request: Request):
    raw = await request.body()
    fields = json.loads(raw) if raw else dict(request.query_params)
    return HTMLResponse(page(html_of(tid), fields))

if __name__ == "__main__":
    import uvicorn

    uvicorn.run("pdf_server:app", host="127.0.0.1", port=8300, use_colors=False)
