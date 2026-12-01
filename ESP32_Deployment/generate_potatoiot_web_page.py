"""Embed the offline PotatoIoT dashboard in flash; no filesystem upload needed."""
from pathlib import Path

ROOT = Path(__file__).resolve().parent


def main():
    web = ROOT / "web"
    html = (web / "dashboard.html").read_text(encoding="utf-8")
    html = html.replace("<!-- PotatoIoT_STYLE -->", (web / "dashboard.css").read_text(encoding="utf-8"))
    html = html.replace("<!-- PotatoIoT_SCRIPT -->", (web / "dashboard.js").read_text(encoding="utf-8"))
    (web / "index.html").write_text(html, encoding="utf-8")
    assert ')PotatoIoTHTML"' not in html
    target = ROOT / "PotatoIoT_ESP32/PotatoIoT_web_page.h"
    target.write_text('// PotatoIoT: generated from web/index.html.\n#pragma once\n'
                      '#include <Arduino.h>\n'
                      'static const char PotatoIoT_web_page[] PROGMEM = R"PotatoIoTHTML('
                      + html + ')PotatoIoTHTML";\n', encoding="utf-8")
    print(f"PotatoIoT dashboard embedded: {len(html.encode('utf-8'))} bytes")


if __name__ == "__main__":
    main()
