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
sys.path.insert(0, str(IDE.parent / "flashVM/tests/fixtures/avm2/swf10"))
from build_tutorials import illustration
from run_asc_trace import asc_timeout, build_imports, movie
from prepare_asc import prepare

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
        text = text.replace("        // @workspace-paint", owner[begin:end].rstrip())
    text = re.sub(r"@([A-Z]+)@", lambda m: json.dumps(data[m[1]]), text)
    return "\n".join([text] + [part(p) for p in PARTS[name]])


def main():
    """Compile each document independently. / Собрать каждый документ отдельно."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ruffle", type=Path, help="existing pinned ASC checkout (offline)")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--markdown", type=Path, default=IDE / "tutorials/add-layer.md")
    parser.add_argument("--svg", type=Path, default=IDE / "tutorials/images/add-layer.svg")
    parser.add_argument("--image-key", default="images/add-layer.svg")
    parser.add_argument("--listing", type=Path, default=HERE / "rows.txt")
    parser.add_argument("--code", type=Path, default=HERE / "sample.as")
    parser.add_argument("--only", choices=(*PARTS, "FileWindow"))
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    ruffle = prepare(args.ruffle)
    if not args.only or args.only == "FileWindow":
        chooser = IDE.parent / "flashVM/frontend/linux/chooser/build.py"
        subprocess.run([sys.executable, chooser, "--ruffle", ruffle,
                        "--output", args.output.resolve()], check=True)
    if args.only == "FileWindow":
        return
    data = project(args)
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        jar, imports = build_imports(ruffle, root)
        for name in PARTS:
            if args.only and args.only != name:
                continue
            script = root / (name + ".as")
            script.write_text(assemble(name, data), encoding="utf-8")
            subprocess.run(["java", "-cp", jar, "macromedia.asc.embedding.Main",
                            "-AS3", "-md", "-optimize", "-import", imports, script.name],
                           cwd=root, check=True, timeout=asc_timeout(60))
            abc = script.with_suffix(".abc").read_bytes()
            (args.output / (name + ".swf")).write_bytes(movie(abc, "desktop." + name, 9, 580, 340))


if __name__ == "__main__":
    main()
