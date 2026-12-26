"""Embed the self-contained page as read-only flash with no runtime filesystem."""
from pathlib import Path
import json
src=Path("src")
page=(src/"setup.html").read_text(encoding="utf-8")
header=src/"setup_page.h"
body="static const char portal_page[]=\n"+"\n".join(json.dumps(line,ensure_ascii=False) for line in page.splitlines(True))+";\n"
if not header.exists() or header.read_text(encoding="utf-8")!=body:
    header.write_text(body,encoding="utf-8")
