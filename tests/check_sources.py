"""Check sketch structure and embedded/standalone JavaScript syntax without hardware."""
from pathlib import Path
import re, subprocess, tempfile
from html.parser import HTMLParser
root=Path(__file__).resolve().parents[1]
class Scripts(HTMLParser):
    def __init__(self):
        super().__init__(); self.current=None; self.scripts=[]
    def handle_starttag(self,tag,attrs):
        if tag=="script":
            a=dict(attrs); self.current=[] if not a.get("src") and a.get("type","") in ("","module","text/javascript","application/javascript") else None
    def handle_data(self,data):
        if self.current is not None: self.current.append(data)
    def handle_endtag(self,tag):
        if tag=="script" and self.current is not None: self.scripts.append("".join(self.current)); self.current=None
def check_js(text,source):
    with tempfile.NamedTemporaryFile(suffix=".mjs",mode="w",encoding="utf-8") as f:
        f.write(text); f.flush()
        result=subprocess.run(["node","--check",f.name],capture_output=True,text=True)
        if result.returncode: raise RuntimeError(str(source)+": "+result.stderr)
def check_html(text,source):
    p=Scripts(); p.feed(text)
    for s in p.scripts: check_js(s,source)
    return len(p.scripts)
sketches=sorted(root.rglob("*.ino"))
for path in sketches:
    text=path.read_text()
    assert re.search(r"void\s+setup\s*\(",text) and re.search(r"void\s+loop\s*\(",text),path
    for _,snippet in re.findall(r'R"([A-Za-z0-9_]*)\((.*?)\)\1"',text,re.S):
        if '<script' in snippet: check_html(snippet,path)
htmls=sorted(root.rglob("*.html"))
for path in htmls: check_html(path.read_text(),path)
modules=list(root.rglob("*.mjs"))
for path in modules: check_js(path.read_text(),path)
main=(root/"firmware/ECHO_3D_Live/ECHO_3D_Live.ino").read_text()
for endpoint in ("/data","/start","/stop","/clear"): assert 'server.on("'+endpoint+'"' in main,endpoint
assert "STEPS=2048, BINS=91" in main
print(f"PASS: {len(sketches)} sketch entry points and embedded scripts; {len(htmls)} HTML files; {len(modules)} Node modules; final endpoint declarations.")
