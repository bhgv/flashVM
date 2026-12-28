#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Package small, self-contained SWF 9 views from the IDE.
Собрать небольшие самостоятельные представления SWF 9 из IDE.
"""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
IDE = HERE.parent
sys.path.insert(0, str(IDE))
sys.path.insert(0, str(IDE.parent / "tools/native-as3"))
from build_tutorials import illustration
from build_as3_view import desktop_skin
from movie import compile_movie

# EN/RU: Exact per-movie dependencies / точные зависимости каждого фильма.
PARTS = {
    "MarkdownView": ("HelpArticle", "HelpMarkdown", "TutorialPicture", "ToolbarButton", "DesktopSkin", "VectorDrawing"),
    "SvgView": ("TutorialPicture", "VectorDrawing"),
    "CodeEditor": (),
    "ListView": ("ToolbarButton", "DesktopSkin"),
    "VectorEditor": ("VectorPath", "VectorDrawing"),
}


def original(name):
    """Read one canonical IDE definition. / Прочитать исходное определение IDE."""
    return (IDE / "as3" / (name + ".as3")).read_text(encoding="utf-8")


def part(name):
    """Keep only the cubic renderer and omit pane damage for a standalone stage.
    Оставить отрисовку кубической кривой и исключить уведомления панели отдельной сцены.
    """
    text = original(name)
    if name == "DesktopSkin":
        return desktop_skin(IDE / "assets/fvm-welcome.svg", text)
    if name == "VectorDrawing":
        start = text.index("        public static function strokeCubic(")
        text = text[:text.index("        // EN:")] + text[start:]
    if name == "VectorPath":
        start = text.index("        // EN: Update the old and new tail")
        end = text.index("        // EN: Move just the live handle", start)
        text = (text[:start] + text[end:]).replace("    import flashvm.StyxTerminal;", "")
        text = text.replace("            this.presentTail(old, page);", "")
        text = text.replace("            var old:* = this.tailBounds;", "")
    return text


def project(args):
    """Prepare literal data only. / Подготовить только литеральные данные."""
    width, height, rows = illustration(args.svg)
    document = args.markdown.read_text(encoding="utf-8")
    lines = args.listing.read_text(encoding="utf-8").splitlines()
    if len(lines) > 10:
        raise ValueError("ListView accepts one page of up to ten rows")
    source = args.code.read_text(encoding="utf-8")
    return {"DRAWING": f"{width}\t{height}\n{rows}", "IMAGE": args.image_key,
            "DOCUMENT": document, "LINES": lines, "SOURCE": source}


def assemble(name, data):
    """Substitute literals in a single pass so user text never becomes a template.
    Подставить литералы за один проход, чтобы пользовательский текст не стал шаблоном.
    """
    text = (HERE / (name + ".as")).read_text(encoding="utf-8")
    if name == "CodeEditor":
        owner = original("WorkspaceSource")
        begin = owner.index("        // EN: Remove previous runs")
        end = owner.index("        // EN: Copy or replace only", begin)
        paint = owner[begin:end].replace("            var keys:* = this.keys;\n", "")
        paint = paint.replace("            keys.finishSelection();\n", "")
        text = text.replace("        // @workspace-paint", paint.rstrip())
    text = re.sub(r"@([A-Z]+)@", lambda m: literal(data[m[1]]), text)
    return text, [(dependency + ".as3", part(dependency)) for dependency in PARTS[name]]


def literal(value):
    """Keep UTF-8 literal tokens within the native source scanner's budget.
    Уложить литералы UTF-8 в бюджет токена нативного анализатора.
    """
    if isinstance(value, list):
        return "[" + ", ".join(literal(item) for item in value) + "]"
    parts = [json.dumps(value[i:i + 48], ensure_ascii=False) for i in range(0, len(value), 48)]
    return " + ".join(parts) or '""'


def main():
    """Compile each document independently. / Собрать каждый документ отдельно."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--markdown", type=Path, default=IDE / "tutorials/add-layer.md")
    parser.add_argument("--svg", type=Path, default=IDE / "tutorials/images/add-layer.svg")
    parser.add_argument("--image-key", default="images/add-layer.svg")
    parser.add_argument("--listing", type=Path, default=HERE / "rows.txt")
    parser.add_argument("--code", type=Path, default=HERE / "sample.as")
    parser.add_argument("--only", choices=(*PARTS, "FileWindow"))
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    if not args.only or args.only == "FileWindow":
        chooser = IDE.parent / "flashVM/frontend/linux/chooser/build.py"
        subprocess.run([sys.executable, chooser, "--compiler", args.compiler.resolve(),
                        "--output", args.output.resolve()], check=True)
    if args.only == "FileWindow":
        return
    data = project(args)
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        for name in PARTS:
            if args.only and args.only != name:
                continue
            entry, dependencies = assemble(name, data)
            (args.output / (name + ".swf")).write_bytes(
                compile_movie(args.compiler, root, name, entry, dependencies, 580, 340))


if __name__ == "__main__":
    main()
