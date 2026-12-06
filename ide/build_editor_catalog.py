# Copyright (c) 2026 bhgv
"""Package IDE declaration/help data. / Подготовить объявления и справку IDE."""

import json
from pathlib import Path
import re
from build_tutorials import action_data
from editor_reference_data import (
    AVM1_EXTENSION_MEMBERS, AVM1_EXTENSION_ROOTS, AVM1_IMPLEMENTATION_NAMES, AVM1_LEGACY_NAMES,
    as3_reference, avm1_facts, avm1_guide, edition, limbo_manuals, reference_chunks,
)
from reference_parameters import declaration_parameters, parameter_note

ROOT = Path(__file__).resolve().parents[1]  # Repository holding the language definitions / корень исходников языков.
STRING = r'"(?:\\.|[^"\\])*"'  # Quoted declaration field / строковое поле объявления.
ITEM = re.compile(rf'item\(({STRING}),\s*(\w+),\s*({STRING}),\s*({STRING}),')  # Limbo catalogue item / запись справки Limbo.
PARAMETER = re.compile(rf'parameter\(({STRING}),\s*{STRING},\s*[01],\s*({STRING})\)')  # Authored parameter text.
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
    "MovieClip", "TextField", "TextFormat", "Button", "Key", "Mouse", "Selection", "Stage", "Sound", "System",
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
    ("trace", "function", "trace(...arguments):void", "Write values to the AS3 runtime's debug output."),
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
def documented_body(language):
    text = (ROOT / "ide/dis/bridge/idebuiltins.b").read_text()
    start = "limbo()" if language == "limbo" else "actionscript()"
    return text.split(start, 1)[1].split("\n}\n", 1)[0]


# EN: Decode the editor's typed declaration data for the requested language.
# RU: Декодировать типизированные объявления редактора для выбранного языка.
def documented(language):
    body = documented_body(language)
    for name, kind, signature, summary in ITEM.findall(body):
        name, signature, summary = map(json.loads, (name, signature, summary))
        if kind not in KINDS or kind == "Keyword":
            continue
        if language == "as3" and (name.split(".", 1)[0] in AS3_LEGACY | AVM1_EXTENSION_ROOTS or name.startswith("_")):
            continue
        yield name, KINDS[kind], signature, summary


# EN: Reuse authored parameter explanations from the installed declaration provider.
# RU: Переиспользовать авторские пояснения параметров поставщика объявлений.
def documented_parameters(language):
    body = documented_body(language)
    declarations = tuple(ITEM.finditer(body))
    for index, match in enumerate(declarations):
        end = declarations[index + 1].start() if index + 1 < len(declarations) else len(body)
        explanations = {json.loads(name): json.loads(text) for name, text in PARAMETER.findall(body[match.end():end])}
        if explanations:
            yield json.loads(match[1]), explanations


# EN: Resolve stock and DisVM-supplied Limbo interface sources with their module declaration.
# RU: Найти исходники стандартных и добавленных интерфейсов Limbo с объявлением модуля.
def limbo_module_sources():
    for name in MODULES:
        path = ROOT / f"disVM/module/{name}.m"
        if not path.is_file():
            path = ROOT / f"disVM/upstream/module/{name}.m"
        if not path.is_file():
            continue
        source = path.read_text()
        module = re.search(r"(?m)^\s*(\w+)\s*:\s*module\b", source)
        if module:
            yield name, path, source, module


# EN: Yield standard Limbo module members from their own installed interface declarations.
# RU: Выдать члены стандартных модулей Limbo из объявлений их интерфейсов.
def limbo_headers():
    for name, path, source, module in limbo_module_sources():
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


# EN: Combine declarations with their edition, historical version and exact reference location.
# RU: Соединить объявления с разделом, исторической версией и адресом справки.
def catalog_records(language):
    data = {word: (word, "keyword", word, "") for word in keywords(language)}
    data.update((row[0], row) for row in documented(language))
    facts = {}
    notes = dict(documented_parameters(language))
    headers = {}
    manuals = {}
    if language == "limbo":
        headers = {module[1]: path.relative_to(ROOT).as_posix()
                   for _, path, _, module in limbo_module_sources()}
        manuals = limbo_manuals()
        for row in limbo_headers():
            data.setdefault(row[0], row)
    if language == "as3":
        data.update((row[0], row) for row in as3_headers())
        data.update((row[0], row) for row in AS3_DECLARATIONS)
    if language in {"as1", "as2"}:
        for name, kind, syntax, since, url in avm1_facts():
            summary = data.get(name, ("", "", "", ""))[3]
            data[name] = (name, kind, syntax, summary)
            facts[name] = (since, url)
        for name, kind, syntax in native_signatures():
            summary = data.get(name, ("", "", "", ""))[3]
            data[name] = (name, kind, syntax, summary)
    for row in sorted(data.values()):
        name = row[0]
        version, source = facts.get(name, ("", ""))
        if language == "limbo":
            root = name.split(".", 1)[0]
            if name in manuals:
                source = manuals[name]
            elif root in headers:
                source = f"https://github.com/bhgv/flashVM/blob/master/{headers[root]}"
        elif language == "as3":
            source = as3_reference(name, row[1])
        provider = avm1_guide(name) if language in {"as1", "as2"} else ""
        parameters = []
        if row[1] in {"function", "method", "class"}:
            for param, typ, optional, default in declaration_parameters(row[2], language):
                summary = notes.get(name, {}).get(param, "")
                translated = parameter_note(name, param, summary)
                parameters.append("~:".join((param, typ, optional, default, *translated)))
        yield (language, *row, edition(language, name), version, source, provider, "|~|".join(parameters))


# EN: Read callable and property signatures that exist only in the native FlashVM libraries.
# RU: Прочитать сигнатуры, существующие только в штатных библиотеках FlashVM.
def native_signatures():
    for row in (ROOT / "ide/reference/native.tsv").read_text(encoding="utf-8").splitlines():
        if row and not row.startswith("#"):
            name, kind, syntax = row.split("\t")
            yield name, kind, syntax
            if name == "vfs" or name.startswith("vfs."):
                alias = "styxRpc" if name == "vfs" else syntax.replace("vfs.", "styxRpc.")
                yield "styxRpc" + name[3:], kind, alias


# EN: Emit bounded catalogue pieces for the AS2 compiler, preserving exact spellings.
# RU: Записать ограниченные части каталога для компилятора AS2 с точными именами.
def editor_catalog_sources(work):
    header = work / "editor-catalog-start.as"
    root_names = "|" + "|".join(sorted(AVM1_EXTENSION_ROOTS)) + "|"
    members = "|" + "|".join(sorted(AVM1_EXTENSION_MEMBERS)) + "|"
    legacy = "|" + "|".join(sorted(AVM1_LEGACY_NAMES | AVM1_IMPLEMENTATION_NAMES)) + "|"
    header.write_text(
        'desktopCodeCatalogText = "";\n'
        f'desktopCodeVersion = "{(ROOT / "flashVM/VERSION.txt").read_text().strip()}";\n'
        f"desktopCodeExtensionRoots = {action_data(root_names)};\n"
        f"desktopCodeExtensionMembers = {action_data(members)};\n"
        f"desktopCodeLegacyNames = {action_data(legacy)};\n", encoding="utf-8",
    )
    yield header
    records = []
    for language in ("limbo", "as1", "as2", "as3"):
        for fields in catalog_records(language):
            records.append("\t".join(value.replace("\t", " ").replace("\n", " ") for value in fields) + "\n")
    catalogue = "".join(records)
    for at, text in enumerate(reference_chunks(catalogue)):
        path = work / f"editor-catalog-{at}.as"
        chunk = action_data(text)
        path.write_text(f"desktopCodeCatalogText = desktopCodeCatalogText + {chunk};\n", encoding="utf-8")
        yield path
