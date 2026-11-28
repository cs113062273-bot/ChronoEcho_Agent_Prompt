"""Optional: cache direct external image URLs for offline reading. Run with Internet access. Reference only; check licenses before using assets."""
from pathlib import Path
import re, urllib.request, urllib.parse, hashlib, json
root = Path(__file__).resolve().parent
text = (root / "PROMPT.md").read_text(encoding="utf-8")
out = root / "references" / "downloaded"
out.mkdir(exist_ok=True)
urls = list(dict.fromkeys(re.findall(r"!\[[^\]]*\]\((https://[^)]+)\)", text)))
report = {}
for url in urls:
    ext = Path(urllib.parse.urlparse(url).path).suffix.lower()
    if ext not in (".jpg", ".jpeg", ".png", ".gif", ".webp", ".svg"): ext = ".img"
    dest = out / (hashlib.sha256(url.encode()).hexdigest()[:14] + ext)
    try:
        req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
        with urllib.request.urlopen(req, timeout=30) as resp:
            if not resp.headers.get("Content-Type", "").startswith("image/"): raise ValueError("Not an image")
            dest.write_bytes(resp.read())
        rel = dest.relative_to(root).as_posix()
        text = text.replace("](" + url + ")", "](" + rel + ")")
        report[url] = rel
    except Exception as e:
        report[url] = "FAILED: " + str(e)
(root / "PROMPT_OFFLINE.md").write_text(text, encoding="utf-8")
(out / "download-report.json").write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
print(report)
