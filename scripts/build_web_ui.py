import os

try:
    Import("env")
    PROJECT_DIR = env.subst("$PROJECT_DIR")
except NameError:
    PROJECT_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))


def build_web_ui_header(project_dir=PROJECT_DIR):
    web_dir = os.path.join(project_dir, "web")
    out_path = os.path.join(project_dir, "include", "web_ui_html.h")

    with open(os.path.join(web_dir, "index.html"), "r", encoding="utf-8") as f:
        html = f.read()
    with open(os.path.join(web_dir, "style.css"), "r", encoding="utf-8") as f:
        css = f.read().strip()
    with open(os.path.join(web_dir, "app.js"), "r", encoding="utf-8") as f:
        js = f.read().strip()

    if "<!-- INLINE_CSS -->" not in html or "<!-- INLINE_JS -->" not in html:
        raise ValueError("web/index.html must contain <!-- INLINE_CSS --> and <!-- INLINE_JS -->")

    bundle = html.replace("<!-- INLINE_CSS -->", css, 1).replace("<!-- INLINE_JS -->", js, 1)
    if ")rawliteral\"" in bundle:
        raise ValueError("Bundled HTML contains rawliteral delimiter!")

    header = (
        "#pragma once\n"
        "#include <pgmspace.h>\n\n"
        "// Auto-generated from web/ by scripts/build_web_ui.py\n"
        "static const char WEB_UI_HTML[] PROGMEM = R\"rawliteral("
        + bundle
        + ")rawliteral\";\n"
    )

    existing = None
    if os.path.isfile(out_path):
        with open(out_path, "r", encoding="utf-8", newline="") as f:
            existing = f.read()

    if existing != header:
        with open(out_path, "w", encoding="utf-8", newline="\n") as f:
            f.write(header)
        print(f"[WEB-BUILD] Updated {out_path} ({len(bundle)} bytes HTML)")
    return len(bundle)


build_web_ui_header()
