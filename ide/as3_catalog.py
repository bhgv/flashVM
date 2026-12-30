# Copyright (c) 2026 bhgv
"""Index repository AS3 API declarations. / Индексировать объявления API AS3 из репозитория."""

from pathlib import Path
import re
import sys

from as3_reference_api import article_sections, declarations

ROOT = Path(__file__).resolve().parents[1]  # Repository root / корень репозитория.
AVM2 = ROOT / "flashVM/src/avm2"  # Native declaration tables / таблицы нативных объявлений.
CORPUS = ROOT / "flashVM/scripts"  # Flash Player 9 declaration evidence / список проверяемых объявлений.
TRAITS = {  # Public ABC trait kinds / виды публичных членов ABC.
    "const": "constant", "get": "property", "set": "property", "slot": "property", "method": "method",
}
PACKAGE = {  # Native flags whose names differ from the Flash package / особые имена пакетов.
    "AdobeUtils": "adobe.utils", "Public": "", "Extension": "flashvm",
    "TextEngine": "flash.text.engine", "Display3D": "flash.display3D",
    "Textures": "flash.display3D.textures", "Vector": "__AS3__.vec",
}


# EN: Read the verified member identities from the existing Player 9 corpus.
# RU: Прочитать проверяемые имена членов из штатного корпуса Player 9.
def corpus_rows():
    sys.path.insert(0, str(CORPUS))
    try:
        from swf9_behavior_cases import REFERENCE_CASES
    finally:
        sys.path.pop(0)
    for owner, _, kind, name, namespace in sorted(REFERENCE_CASES):
        owner = owner.replace("::", ".")
        if kind == "constructor":
            yield owner, "class", f"import {owner};" if "." in owner else owner, ""
        elif kind in TRAITS and (not namespace or namespace.startswith("flash.")):
            yield f"{owner}.{name}", TRAITS[kind], "", ""


# EN: Convert a native identity to its AS3 package.
# RU: Преобразовать идентификатор нативного пакета в имя AS3.
def package_name(flag):
    return PACKAGE.get(flag, "flash." + flag.lower())


# EN: Read the exact class gates used by the runtime, not a second version table.
# RU: Читать точные пороги runtime, не вторую таблицу версий.
def native_profile_levels():
    source = (ROOT / "common/as3profile/native_names.inc").read_text(encoding="utf-8")
    return {name: int(level) for name, level in
            re.findall(r'FVM_AS3_NATIVE_LEVEL\(Native\w+, "([^"]+)", (\d+)\)', source)}


# EN: Add native classes, functions, option constants and extension methods.
# RU: Добавить нативные классы, функции, константы параметров и методы расширений.
def native_rows():
    builtins = (AVM2 / "builtin_names.cpp").read_text(encoding="utf-8")
    library = (AVM2 / "native_library_table.inc").read_text(encoding="utf-8")
    options = (AVM2 / "display_options.cpp").read_text(encoding="utf-8")
    # Each table has repeated package keys, so keep its rows rather than a package dictionary.
    classes = re.findall(r'\{(\w+)Package, "([\w:]+)", Native\w+, \w+Type\}', builtins)
    classes += re.findall(r'\{(\w+)Package, "([\w.:]+)"\}', options)
    classes += re.findall(r'\{Native\w+, \w+Type, (\w+)Package, "([\w.:]+)"\}', library)
    named = set()
    for flag, name in classes:
        package = package_name(flag)
        qualified = name.replace("::", ".") if ":" in name else f"{package}.{name}" if package else name
        named.add(qualified)
        yield qualified, "class", f"import {qualified};" if "." in qualified else qualified, ""
    # EN/RU: Include named option classes; generic instantiations are not filenames.
    # Именованные классы параметров; специализации generic не имена файлов.
    for qualified in native_profile_levels():
        if qualified not in named and not qualified.startswith("__AS3__.vec."):
            yield qualified, "class", f"import {qualified};", ""
    for flag, name in re.findall(r'\{Native\w+, (\w+)Package, "(\w+)", \d+, \d+\}', library):
        package = package_name(flag)
        yield f"{package}.{name}" if package else name, "function", "", ""
    for owner, name, value, number in re.findall(r'\{Native(\w+), "(\w+)", ("[^"]*"|0), (\w+)\}', options):
        qualified = next((name_ for _, name_ in classes if name_.endswith("::" + owner)), "")
        if qualified:
            short = owner + "." + name
            declaration = f"{short}:String = {value}" if value != "0" else (
                f"{short}:uint = {number}" if number.isdecimal() else "")
            yield qualified.replace("::", ".") + "." + name, "constant", declaration, ""
    for name in ("undefined", "NaN", "Infinity"):
        yield name, "constant", name, ""
    for name in ("parseInt", "parseFloat", "isNaN", "isFinite", "encodeURI", "decodeURI",
                 "encodeURIComponent", "decodeURIComponent", "escape", "unescape", "isXMLName"):
        yield name, "function", "", ""
    for name in ("getTimer", "setTimeout", "clearTimeout", "setInterval", "clearInterval",
                 "getDefinitionByName", "getQualifiedClassName", "getQualifiedSuperclassName"):
        yield "flash.utils." + name, "function", "", ""
    yield "flash.display.BitmapData.drawMesh3D", "method", "drawMesh3D(records:Array):Number", ""
    yield from constant_rows()


# EN: Index the runtime's option and event literals with their actual public owner.
# RU: Индексировать литералы параметров и событий с их фактическим публичным владельцем.
def constant_rows():
    for file, package in (("text_field.cpp", "flash.text"), ("graphics_gradient.cpp", "flash.display"),
                          ("payload_events.cpp", "flash.events")):
        literals = (AVM2 / file).read_text(encoding="utf-8")
        for owner, name, value in re.findall(r'\{Native(\w+), "(\w+)", ("[^"]*")\}', literals):
            yield f"{package}.{owner}.{name}", "constant", f"{owner}.{name}:String = {value}", ""
    keyboard = (AVM2 / "keyboard_constants.inc").read_text(encoding="utf-8")
    for name, value in re.findall(r'\{"(\w+)", (\d+)\}', keyboard):
        yield f"flash.ui.Keyboard.{name}", "constant", f"Keyboard.{name}:uint = {value}", ""
    loader = (AVM2 / "loader_values.cpp").read_text(encoding="utf-8")
    events = loader.split("const EventSpelling Events[]", 1)[1].split("GlobalNative event_class", 1)[0]
    for value, name in re.findall(r'\{"(\w+)", "(\w+)"\}', events):
        if name.startswith(("ROLL_", "MOUSE_", "MIDDLE_MOUSE_")) and name not in ("MOUSE_LEAVE", "MOUSE_FOCUS_CHANGE") or name in (
                "CLICK", "DOUBLE_CLICK", "RIGHT_CLICK"):
            owner = "MouseEvent"
        elif name.startswith("TOUCH_"):
            owner = "TouchEvent"
        elif name == "GESTURE_TWO_FINGER_TAP":
            owner = "GestureEvent"
        elif name == "GESTURE_PRESS_AND_TAP":
            owner = "PressAndTapGestureEvent"
        elif name in ("GESTURE_PAN", "GESTURE_ROTATE", "GESTURE_SWIPE", "GESTURE_ZOOM"):
            owner = "TransformGestureEvent"
        elif name.startswith("KEY_") and name != "KEY_FOCUS_CHANGE":
            owner = "KeyboardEvent"
        elif name.startswith("TIMER"):
            owner = "TimerEvent"
        elif "FOCUS_" in name or name.startswith("FOCUS_"):
            owner = "FocusEvent"
        else:
            owner = {"IO_ERROR": "IOErrorEvent", "PROGRESS": "ProgressEvent", "SOCKET_DATA": "ProgressEvent",
                     "SECURITY_ERROR": "SecurityErrorEvent", "FULLSCREEN": "FullScreenEvent"}.get(name, "Event")
        yield f"flash.events.{owner}.{name}", "constant", f'{owner}.{name}:String = "{value}"', ""
    groups = {
        "Math": ("Number", "E LN10 LN2 LOG10E LOG2E PI SQRT1_2 SQRT2"),
        "Number": ("Number", "MIN_VALUE MAX_VALUE NaN POSITIVE_INFINITY NEGATIVE_INFINITY"),
        "int": ("int", "MIN_VALUE MAX_VALUE"), "uint": ("uint", "MIN_VALUE MAX_VALUE"),
        "Array": ("uint", "CASEINSENSITIVE DESCENDING UNIQUESORT RETURNINDEXEDARRAY NUMERIC"),
        "flash.utils.Endian": ("String", "BIG_ENDIAN LITTLE_ENDIAN"),
        "flash.events.EventPhase": ("uint", "CAPTURING_PHASE AT_TARGET BUBBLING_PHASE"),
        "flash.net.ObjectEncoding": ("uint", "AMF0 AMF3 DEFAULT"),
    }
    for owner, (type_, members) in groups.items():
        for name in members.split():
            yield f"{owner}.{name}", "constant", f"{owner.rsplit('.', 1)[-1]}.{name}:{type_}", ""


# EN: Optimize reference pages for the installed vocabulary without claiming unknown signatures.
# RU: Подготовить статьи по установленному словарю без выдуманных сигнатур.
def generated_articles(rows, authored):
    locales = {
        "en": ("Русский", "Declaration", "Related API", "API reference", {
            "class": "Class", "constant": "Constant", "function": "Function", "method": "Method",
            "module": "Package", "property": "Property", "type": "Type",
        }),
        "ru": ("English", "Объявление", "Связанные элементы API", "Справочник API", {
            "class": "Класс", "constant": "Константа", "function": "Функция", "method": "Метод",
            "module": "Пакет", "property": "Свойство", "type": "Тип",
        }),
    }
    names = {row[1] for row in rows if row[2] != "keyword"}
    typed = declarations()
    native_levels = native_profile_levels()
    classes = {}
    for _, name, kind, *_ in rows:
        if kind in {"class", "type"} and "." in name:
            classes.setdefault(name.rsplit(".", 1)[-1], []).append(name)
    types = {name: matches[0] for name, matches in classes.items() if len(matches) == 1}
    children = {}
    for name in sorted(names):
        owner, sep, _ = name.rpartition(".")
        if sep:
            children.setdefault(owner, []).append(name)
    for _, name, kind, syntax, summary, _, _, source, *_ in rows:
        if name not in names:
            continue
        owner = name.rpartition(".")[0]
        for locale, (switch, declaration, related, official, labels) in locales.items():
            key = ("as3", locale, name)
            if key in authored:
                continue
            other = "ru" if locale == "en" else "en"
            links = ([owner] if owner in names else []) + children.get(name, [])
            text = [f"# {name}", f"[{switch}](../{other}/{name}.md)"]
            declaration_info = typed.get(name)
            if declaration_info:
                text.extend(article_sections(name, declaration_info, locale == "ru", types))
                links += [types[key] for key in re.findall(r"[A-Za-z_]\w*", declaration_info.syntax)
                          if key in types and types[key] != name]
                links = list(dict.fromkeys(links))
            else:
                if kind in {"constant", "function", "method"}:
                    raise ValueError(f"{name}: add a verified AS3 declaration or an authored article")
                label = labels.get(kind, "API")
                if locale == "en":
                    text.append(summary or f"{label} in the ActionScript 3 API.")
                else:
                    text.append(f"{label} API ActionScript 3.")
                if syntax and syntax != name:
                    text.append(f"## {declaration}\n\n```actionscript\n{syntax}\n```")
            minimum = native_levels.get(name)
            if kind == "class" and minimum:
                version = f"{minimum // 100}.{minimum % 100}"
                if locale == "ru":
                    text.append(f"## Версионный допуск\n\nНативное имя: профиль FP {version} или выше. "
                                "Это порог имени runtime, не гарантия всех членов или компиляции.")
                else:
                    text.append(f"## Version admission\n\nNative name: FP {version} profile or newer. "
                                "This is the runtime name gate, not a guarantee of all members or compilation.")
            if links:
                text.append(f"## {related}\n\n" + "\n".join(f"- [`{item}`]({item}.md)" for item in links))
            if source:
                text.append(f"[{official}]({source})")
            yield key, "\n\n".join(text)
