# Copyright (c) 2026 bhgv
"""Package IDE declaration/help data. / Подготовить объявления и справку IDE."""

import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]  # Repository holding the language definitions / корень исходников языков.
STRING = r'"(?:\\.|[^"\\])*"'  # Quoted declaration field / строковое поле объявления.
ITEM = re.compile(rf'item\(({STRING}),\s*(\w+),\s*({STRING}),\s*({STRING}),')  # Limbo catalogue item / запись справки Limbo.
KINDS = {  # Presentation categories / категории в интерфейсе.
    "Keyword": "keyword", "TypeName": "type", "Function": "function", "ModuleName": "module",
    "ObjectName": "object", "Method": "method", "Property": "property",
}
MODULES = (  # Headers for the bundled standard interfaces / заголовки штатных интерфейсов.
    "arg", "asinctasks", "asincviews", "bigtable", "bufio", "daytime", "debug", "dis", "draw", "env",
    "filepat", "fircompiler", "limboscript", "loader", "math", "processctl", "readdir", "regex", "scriptcmd",
    "sh", "srv", "string", "styx", "styxchannel", "styxexec", "styxmodule", "styxnamed", "styxnodes",
    "styxservers", "styxupload", "styxvalue", "sys", "terminal", "uibridge", "unibus", "vfsctl", "vfsnative",
    "vfspublish", "workdir",
)
AS3_LEGACY = {  # AVM1-only entries replaced by AS3 package declarations / имена AVM1 для замены в AS3.
    "MovieClip", "TextField", "Button", "Key", "Mouse", "Selection", "Stage", "Sound", "System",
    "LoadVars", "XML", "XMLNode", "NetConnection", "NetStream", "SharedObject", "Accessibility", "Color",
}
AS3_DECLARATIONS = (  # AS3 language references implemented as editor help data / справочные записи AS3.
    ("flash.display", "module", "flash.display", "Display objects and the stage hierarchy."),
    ("flash.display.Sprite", "class", "Sprite", "Display container with a drawing surface and mouse interaction."),
    ("flash.display.MovieClip", "class", "MovieClip", "A Sprite with frames and a controllable timeline."),
    ("flash.display.Stage", "class", "Stage", "Root of the displayed object tree."),
    ("flash.display.Sprite.graphics", "property", "graphics:Graphics", "Drawing surface for fills, strokes and paths."),
    ("flash.display.Sprite.addChild", "method", "addChild(child:DisplayObject):DisplayObject", "Add a child to the top of the display list."),
    ("flash.display.MovieClip.gotoAndPlay", "method", "gotoAndPlay(frame:Object, scene:String = null):void", "Seek to the frame or label and start timeline playback."),
    ("flash.display.MovieClip.gotoAndStop", "method", "gotoAndStop(frame:Object, scene:String = null):void", "Seek to the frame or label and stop timeline playback."),
    ("flash.display.MovieClip.play", "method", "play():void", "Resume the current timeline."),
    ("flash.display.MovieClip.stop", "method", "stop():void", "Stop the current timeline at its playhead."),
    ("flash.text", "module", "flash.text", "Display text and its formatting."),
    ("flash.text.TextField", "class", "TextField", "A display object that presents text and can accept input."),
    ("flash.text.TextField.text", "property", "text:String", "Plain Unicode text held by the field."),
    ("flash.text.TextField.setTextFormat", "method", "setTextFormat(format:TextFormat, beginIndex:int = -1, endIndex:int = -1):void", "Apply a format to an existing text range."),
    ("flash.text.TextFormat", "class", "TextFormat", "Font, paragraph and color properties for text runs."),
    ("flash.events", "module", "flash.events", "Event dispatch, listeners and input event classes."),
    ("flash.events.Event", "class", "Event", "A dispatched notification with a type and propagation state."),
    ("flash.events.Event.COMPLETE", "constant", "COMPLETE:String", "Event type used when a completed operation publishes its result."),
    ("flash.events.EventDispatcher.addEventListener", "method", "addEventListener(type:String, listener:Function, useCapture:Boolean = false, priority:int = 0, useWeakReference:Boolean = false):void", "Subscribe a function to one event type."),
    ("flash.events.EventDispatcher", "class", "EventDispatcher", "Registers listeners and dispatches events."),
    ("Vector", "type", "Vector.<T>", "An indexed collection whose elements have a declared type."),
    ("Vector.length", "property", "length:uint", "Number of elements in the vector."),
    ("Vector.push", "method", "push(...args):uint", "Append values of the element type and return the new length."),
)
AS3_PACKAGES = {  # Standard namespaces used in AS3 editing / стандартные пространства имён AS3 для редактора.
    "flash.accessibility": "Accessibility AccessibilityImplementation AccessibilityProperties",
    "flash.display": "AVM1Movie Bitmap BitmapData DisplayObject DisplayObjectContainer Graphics InteractiveObject "
                     "Loader LoaderInfo MorphShape Shape SimpleButton Sprite Stage",
    "flash.events": "ActivityEvent AsyncErrorEvent DataEvent ErrorEvent EventDispatcher FocusEvent FullScreenEvent "
                    "HTTPStatusEvent IOErrorEvent KeyboardEvent MouseEvent NetStatusEvent ProgressEvent "
                    "SecurityErrorEvent StatusEvent TextEvent TimerEvent",
    "flash.external": "ExternalInterface",
    "flash.filters": "BevelFilter BitmapFilter BlurFilter ColorMatrixFilter ConvolutionFilter DisplacementMapFilter "
                     "DropShadowFilter GlowFilter GradientBevelFilter GradientGlowFilter",
    "flash.geom": "ColorTransform Matrix Point Rectangle Transform",
    "flash.media": "Camera ID3Info Microphone Sound SoundChannel SoundLoaderContext SoundMixer SoundTransform Video",
    "flash.net": "FileFilter FileReference FileReferenceList LocalConnection NetConnection NetStream ObjectEncoding "
                 "SharedObject Socket URLLoader URLRequest URLRequestHeader URLStream URLVariables XMLSocket",
    "flash.printing": "PrintJob PrintJobOptions",
    "flash.system": "ApplicationDomain Capabilities LoaderContext Security SecurityDomain System",
    "flash.text": "Font StaticText StyleSheet TextField TextFormat TextLineMetrics",
    "flash.ui": "ContextMenu ContextMenuItem Keyboard Mouse",
    "flash.utils": "ByteArray Dictionary Endian Proxy Timer",
    "flash.xml": "XMLDocument XMLNode XMLNodeType",
}


# EN: Read the per-language keywords admitted by the repository's existing frontends.
# RU: Прочитать ключевые слова, принимаемые штатными фронтендами по языкам.
def keywords(language):
    if language == "limbo":
        text = (ROOT / "ide/syntax/limbolex.atg").read_text().split("PRODUCTIONS", 1)[1]
        return sorted(set(re.findall(r'"(\w+)"', text)) | {"raises", "table", "typeof"})
    text = (ROOT / f"compiler/{language}/frontend/{language}.atg").read_text()
    reserved = text.split("const reserved[] = {", 1)[1].split("};", 1)[0]
    words = set(re.findall(r'"(\w+)"', reserved)) | {"asinc", "include", "use"}
    return sorted(words)


# EN: Read existing public signatures and help summaries, keeping language ownership.
# RU: Прочитать существующие сигнатуры и справку с учётом их языка.
def documented(language):
    text = (ROOT / "ide/dis/bridge/idebuiltins.b").read_text()
    start = "limbo()" if language == "limbo" else "actionscript()"
    body = text.split(start, 1)[1].split("\n}\n", 1)[0]
    for name, kind, signature, summary in ITEM.findall(body):
        name, signature, summary = map(json.loads, (name, signature, summary))
        if kind not in KINDS or kind == "Keyword":
            continue
        if language == "as3" and (name.split(".", 1)[0] in AS3_LEGACY or name.startswith("_")):
            continue
        yield name, KINDS[kind], signature, summary


# EN: Yield standard Limbo module members from their own installed interface declarations.
# RU: Выдать члены стандартных модулей Limbo из объявлений их интерфейсов.
def limbo_headers():
    for name in MODULES:
        path = ROOT / f"disVM/module/{name}.m"
        if not path.is_file():
            path = ROOT / f"disVM/upstream/module/{name}.m"
        if not path.is_file():
            continue
        source = path.read_text()
        module = re.search(r"(?m)^\s*(\w+)\s*:\s*module\b", source)
        if not module:
            continue
        owner = module[1]
        yield owner, "module", f"{owner}: module", f"Standard Limbo interface declared by {name}.m."
        depth = 0
        nested = []
        pending = ""
        for line in source[module.end():].splitlines():
            code, _, comment = line.partition("#")
            braces = re.sub(STRING, "", code)
            while nested and nested[-1][0] > depth:
                nested.pop()
            match = re.match(r"\s*([\w, ]+)\s*:\s*(fn\b|con\b|adt\b|type\b|[\w\[])(.*)", code)
            if match and depth:
                names, form, tail = match.groups()
                kind = {"fn": "method", "con": "constant", "adt": "type", "type": "type"}.get(form, "property")
                signature = (form + tail).strip().rstrip(";{").rstrip()
                parent = nested[-1][1] if nested else owner
                for member in names.replace(" ", "").split(","):
                    summary = comment.strip() or f"Declared in {owner} ({name}.m)."
                    yield f"{parent}.{member}", kind, f"{member}: {signature}", summary
                    if form == "adt":
                        pending = f"{parent}.{member}"
            if pending and "{" in braces:
                nested.append((depth + 1, pending))
                pending = ""
            depth += braces.count("{") - braces.count("}")


# EN: Keep the AS3 namespace tree available for editing regardless of the runtime.
# RU: Давать дерево пространств имён AS3 редактору независимо от режима VM.
def as3_headers():
    for package, names in AS3_PACKAGES.items():
        yield package, "module", package, f"Standard ActionScript 3 package {package}."
        for name in names.split():
            qualified = f"{package}.{name}"
            yield qualified, "class", f"import {qualified};", f"Standard class in {package}."


# EN: Emit small AS units, retaining authored docs and keyword/profile distinctions.
# RU: Записать небольшие модули AS с исходной справкой и профилями ключевых слов.
def editor_catalog_sources(work):
    block = ['desktopCodeCatalogText = "";']
    block_bytes = len(block[0])
    sequence = 0
    for language in ("limbo", "as1", "as2", "as3"):
        reserved = keywords(language)
        data = {word: (word, "keyword", word, f"Reserved word in {language.upper()}.") for word in reserved}
        data.update((row[0], row) for row in documented(language))
        if language == "limbo":
            for row in limbo_headers():
                data.setdefault(row[0], row)
        if language == "as3":
            data.update((row[0], row) for row in as3_headers())
            data.update((row[0], row) for row in AS3_DECLARATIONS)
        for row in sorted(data.values()):
            record = "\t".join((language, *(value.replace("\t", " ").replace("\n", " ") for value in row)))
            line = f"desktopCodeCatalogText = desktopCodeCatalogText + {json.dumps(record + chr(10))};"
            if block_bytes + len(line) > 7200:
                path = work / f"editor-catalog-{sequence}.as"
                path.write_text("// Copyright (c) 2026 bhgv\n" + "\n".join(block) + "\n")
                yield path
                block = []
                block_bytes = 0
                sequence += 1
            block.append(line)
            block_bytes += len(line) + 1
    if block:
        path = work / f"editor-catalog-{sequence}.as"
        path.write_text("// Copyright (c) 2026 bhgv\n" + "\n".join(block) + "\n")
        yield path


# EN: Compile authored Markdown into primitive strings without a runtime Python dependency.
# RU: Включить исходники Markdown как строки без зависимости от Python при запуске.
def editor_help_sources(work):
    for locale in ("en", "ru"):
        for page in sorted((ROOT / "ide/reference" / locale).glob("*.md")):
            title = locale + ":" + page.stem
            text = page.read_text(encoding="utf-8")
            segments = [json.dumps(text[at:at+48], ensure_ascii=False) for at in range(0, len(text), 48)]
            path = work / f"editor-help-{locale}-{page.stem.replace('.', '-')}.as"
            body = " +\n    ".join(segments)
            path.write_text(f"desktopCodeHelpDocs[{json.dumps(title)}] = {body};\n", encoding="utf-8")
            yield path
