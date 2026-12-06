#!/usr/bin/env python3
"""Site extras owned by this repository: the cheatsheet page and its print sheet.

base/ stays pristine upstream (fm1-base, a submodule), so anything the site grows beyond
upstream's make_site.py lives here: the cheatsheet page is built from app/site/cheatsheet.md
with upstream's manual_html.py, and the print stylesheet (one landscape sheet next to the
instrument) is injected into the generated page. tools/publish_site.sh runs this between
make_site.py and tools/check_site.sh; the gate asserts the result, so the page can never
ship without its print sheet.

  tools/site_extras.py SITE_DIR
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "base" / "tools"))
from build import read_conf  # noqa: E402  (same helper make_site.py uses)

# paper and printer: drop the chrome, tighten the type, keep tables whole across a break;
# the cheatsheet's page size is landscape so one sheet holds all five blocks
PRINT_CSS = """
@media print {
  body { background: #fff; color: #000; padding: 0; font-size: 12px; line-height: 1.45; }
  main { max-width: none; }
  .site nav, .skip { display: none; }
  h1 { font-size: 1.6rem; }
  h2 { margin: 1.1rem 0 .4rem; padding-top: .4rem; border-top-color: #000; }
  table, figure, blockquote { break-inside: avoid; }
  a { color: inherit; text-decoration: none; }
  code, pre { background: none; }
}
@page { size: A4 landscape; margin: 10mm; }
"""


def main(out):
    out = Path(out)
    src = ROOT / "app" / "site" / "cheatsheet.md"
    if not src.exists():
        return
    conf = read_conf(ROOT / "app" / "fm1.toml")
    conf.setdefault("name", "app")
    dst = out / "cheatsheet"
    dst.mkdir(exist_ok=True)
    subprocess.run([sys.executable, str(ROOT / "base" / "tools" / "manual_html.py"),
                    str(src), str(dst / "index.html"),
                    "--name", conf["name"], "--repo", conf.get("repo", ""),
                    "--tagline", conf.get("tagline", "")], check=True, capture_output=True)
    page = (dst / "index.html").read_text(encoding="utf-8")
    if page.count("</style>") != 1:
        raise SystemExit(f"{dst}/index.html: expected exactly one </style> to inject into")
    (dst / "index.html").write_text(page.replace("</style>", PRINT_CSS + "</style>"), encoding="utf-8")
    print(f"extras: {dst}/index.html (cheatsheet + print sheet)")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
