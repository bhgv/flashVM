# Copyright (c) 2026 bhgv
"""Render typed ActionScript 3 API articles. / Сформировать типизированные статьи API AS3."""

from dataclasses import dataclass
from functools import lru_cache
from pathlib import Path
import re

from as3_reference_examples import OPERATIONS
from reference_parameters import declaration_parameters, parameter_note

DATA = Path(__file__).with_name("reference") / "as3"  # Checked declarations / проверенные объявления.

HEADINGS = {  # Per-language article sections / разделы статей по языкам.
    "en": ("Syntax", "Parameters", "Result", "Value", "Example", "Implementation guide"),
    "ru": ("Синтаксис", "Параметры", "Результат", "Значение", "Пример", "Руководство по реализации"),
}

FORMAL_NOTES = {  # Meaning derived from the exact receiving API / значение параметра конкретного API.
    ("flash.text.engine.TextElement.replaceText", "beginIndex"): ("First UTF-16 unit to replace.", "Первая заменяемая единица UTF-16."),
    ("flash.text.engine.TextElement.replaceText", "endIndex"): ("Exclusive UTF-16 end index.", "Исключающий конечный индекс UTF-16."),
    ("flash.text.engine.TextElement.replaceText", "newText"): ("Replacement, or null to delete.", "Замена либо null для удаления."),
    ("parseInt", "s"): ("String to parse. Leading whitespace is allowed.", "Строка для разбора. Допустимы пробелы в начале."),
    ("parseInt", "radix"): ("Radix from 2 through 36, or 0 to infer the radix from the prefix.",
                            "Основание от 2 до 36 либо 0, чтобы определить основание по префиксу."),
    ("Array.push", "values"): ("Zero or more values to append, in argument order.",
                                "Ноль или больше добавляемых значений в порядке аргументов."),
    ("Array.join", "separator"): ("Text inserted between array elements. The default is a comma.",
                                  "Строка между элементами массива. По умолчанию используется запятая."),
    ("Array.splice", "items"): ("Pass the start index first. The next argument is the deletion count. Further arguments are inserted in order. A negative start counts from the end.",
                                 "Сначала передайте начальный индекс, затем число удаляемых элементов. Остальные аргументы вставляются по порядку. Отрицательный индекс отсчитывается от конца."),
    ("Array.sort", "args"): ("Pass option flags, a comparison function, or a comparison function followed by flags. A comparator returns a negative number, zero, or a positive number.",
                              "Передайте флаги, функцию сравнения или функцию и затем флаги. Функция сравнения возвращает отрицательное число, ноль или положительное число."),
    ("flash.display.MovieClip.gotoAndStop", "frame"): (
        "One-based frame number or exact label within the selected scene.",
        "Номер кадра от единицы либо точная метка в выбранной сцене."),
    ("flash.events.EventDispatcher.dispatchEvent", "event"): (
        "Event instance with the type and the bubbling and cancellation flags for this dispatch.",
        "Объект Event с типом и флагами всплытия и отмены для этой отправки."),
    ("flash.display.Graphics.beginFill", "color"): ("RGB color packed as 0xRRGGBB.", "Цвет RGB в виде 0xRRGGBB."),
    ("flash.display.Graphics.beginFill", "alpha"): ("Opacity from 0 (transparent) through 1 (opaque).",
                                                   "Непрозрачность от 0 (прозрачно) до 1 (непрозрачно)."),
    ("flash.utils.setTimeout", "closure"): ("Callback invoked when the delay expires.", "Обработчик, вызываемый по истечении задержки."),
    ("flash.utils.setTimeout", "delay"): ("Delay in milliseconds before the owner can deliver the callback.",
                                         "Задержка в миллисекундах до момента, когда владелец может вызвать обработчик."),
    ("flash.utils.setInterval", "delay"): ("Interval in milliseconds between deliveries.",
                                          "Интервал в миллисекундах между вызовами."),
    ("flash.utils.clearTimeout", "id"): ("Identifier returned by setTimeout.", "Идентификатор, возвращённый setTimeout."),
    ("flash.utils.clearInterval", "id"): ("Identifier returned by setInterval.", "Идентификатор, возвращённый setInterval."),
    ("flash.utils.ByteArray.readUTFBytes", "length"): ("Number of bytes to consume, independent of the number of decoded characters.",
                                                     "Число читаемых байтов, независимо от количества декодированных символов."),
    ("flashvm.Async.run", "entry"): ("Package function, portable closure, static method, or bound method with a portable receiver.",
                                    "Функция пакета, переносимое замыкание, статический метод или связанный метод с переносимым получателем."),
    ("flashvm.Task.onDone", "callback"): ("Owner callback accepting TaskResult. Pass null to remove the pending registration.",
                                          "Обработчик владельца, принимающий TaskResult. Передайте null, чтобы снять ожидающую регистрацию."),
    ("flashvm.Channel.open", "path"): ("Channel name in the mounted session.", "Имя канала в смонтированной сессии."),
    ("flashvm.Channel.open", "capacity"): ("Buffer size from 0 through 8. Zero requests a rendezvous channel.",
                                          "Размер буфера от 0 до 8. Ноль задаёт канал со встречей отправителя и получателя."),
    ("flashvm.Channel.open", "mode"): ('Receive view: "mixed", "srecord", or "bytes".',
                                       'Представление получаемых данных: "mixed", "srecord" или "bytes".'),
}

PARAMETERS = {  # Shared operand roles where the spelling identifies the purpose.
    "listener": ("Listener called with the dispatched event.", "Обработчик, которому передаётся отправленное событие."),
    "useCapture": ("Selects the capture phase when true.", "При true выбирает фазу захвата."),
    "useWeakReference": ("Requests a weak reference to the listener when true.", "При true запрашивает слабую ссылку на обработчик."),
    "frame": ("Frame number or frame label.", "Номер или метка кадра."),
    "scene": ("Name of the scene; null selects the current scene.", "Имя сцены. Значение null выбирает текущую сцену."),
    "alpha": ("Opacity.", "Непрозрачность."),
    "radius": ("Radius in local drawing units.", "Радиус в локальных единицах рисования."),
    "child": ("Display object to place or remove.", "Объект отображения, который добавляется или удаляется."),
}

ARRAY_FLAGS = {  # Each sorting flag changes a different part of the call contract.
    "CASEINSENSITIVE": ("Ignores case in string comparisons.", "Игнорирует регистр при сравнении строк.", '["Z", "a"]', "a,Z"),
    "DESCENDING": ("Orders larger values before smaller values.", "Ставит большие значения перед меньшими.", "[2, 1, 3]", "3,2,1"),
    "UNIQUESORT": ("Causes sorting to return 0 and keep the original array when two keys compare equal.",
                  "Если два ключа равны, сортировка возвращает 0 и сохраняет исходный массив.", "[2, 1, 2]", "0"),
    "RETURNINDEXEDARRAY": ("Returns the ordered indices without rearranging the array.",
                           "Возвращает упорядоченные индексы, не переставляя элементы массива.", "[2, 1, 3]", "1,0,2"),
    "NUMERIC": ("Uses numeric rather than string comparison.", "Сравнивает числа по значениям.", "[20, 3, 10]", "3,10,20"),
}

CONSTANT_FAMILIES = {  # Purpose shared across options of one concrete AS3 type.
    "BitmapDataChannel": ("Bit selecting a component in pixel channel operations.",
                          "Бит, выбирающий компонент при операциях с каналами пикселей."),
    "BlendMode": ("Compositing mode assigned to a display object's blendMode property.",
                  "Режим композиции для свойства blendMode объекта отображения."),
    "MultitouchInputMode": ("Requested device routing policy for Multitouch.inputMode.",
                            "Запрашиваемая политика устройства для Multitouch.inputMode."),
    "StageAlign": ("Alignment value for Stage.align.", "Значение выравнивания для Stage.align."),
    "StageScaleMode": ("Scaling policy for Stage.scaleMode.", "Политика масштабирования для Stage.scaleMode."),
    "StageQuality": ("Rendering quality option for Stage.quality.", "Режим качества отрисовки для Stage.quality."),
    "TextFieldType": ("Controls whether a TextField is display-only or editable.",
                      "Задаёт режим TextField: отображение или редактирование."),
    "TextFormatAlign": ("Paragraph alignment assigned to TextFormat.align.",
                        "Выравнивание абзаца для TextFormat.align."),
    "URLRequestMethod": ("HTTP method assigned to URLRequest.method.", "Метод HTTP для свойства URLRequest.method."),
    "URLLoaderDataFormat": ("Result representation selected through URLLoader.dataFormat.",
                            "Представление результата, выбираемое свойством URLLoader.dataFormat."),
    "Keyboard": ("Key code compared with KeyboardEvent.keyCode.", "Код клавиши для сравнения с KeyboardEvent.keyCode."),
    "Endian": ("Byte order assigned to ByteArray.endian.", "Порядок байтов для ByteArray.endian."),
    "ObjectEncoding": ("AMF format assigned to objectEncoding for serialization.",
                       "Формат AMF, который задают через objectEncoding для сериализации."),
    "EventPhase": ("Propagation phase read from Event.eventPhase.", "Фаза распространения из Event.eventPhase."),
    "Math": ("Numeric constant defined by the Math class.", "Числовая константа класса Math."),
    "ShaderParameterType": ("PBJ parameter type name.", "Имя типа параметра PBJ."),
    "ShaderPrecision": ("Stored shader precision selector.", "Сохраняемый селектор точности шейдера."),
}


@dataclass(frozen=True)
class Declaration:
    """One public API declaration. / Одно публичное объявление API."""

    kind: str  # Callable, property or constant / вызов, свойство или константа.
    scope: str  # Global, class-side or on an instance / глобальная, статическая или экземплярная.
    syntax: str  # Verified declaration without the owner name / проверенная сигнатура без имени владельца.
    guide: str = ""  # Optional mounted FlashVM guide / необязательное руководство FlashVM.


# EN: Read reusable SDK facts and verified local declarations, retaining local additions.
# RU: Прочитать факты SDK и проверенные местные объявления, сохранив дополнения FlashVM.
@lru_cache(maxsize=1)
def declarations():
    result = {}
    for filename in ("player9.tsv", "flashvm.tsv"):
        for line in (DATA / filename).read_text(encoding="utf-8").splitlines():
            if not line or line.startswith("#"):
                continue
            name, kind, scope, signature, *guide = line.split("\t")
            valid_kind = kind in {"function", "method", "constant", "property"}
            valid_scope = scope in {"global", "static", "instance"}
            if kind == "property":
                member, separator, value_type = signature.partition(":")
                valid_scope = scope in {"instance", "static"} and bool(name.rpartition(".")[0])
                valid_kind = member == name.rsplit(".", 1)[-1] and bool(separator and value_type)
            if name in result or not valid_kind or not valid_scope or not signature:
                raise ValueError(f"{filename}: duplicate or invalid declaration {name}")
            result[name] = Declaration(kind, scope, signature, guide[0] if guide else "")
    return result


# EN: Show an exact parameter, its optionality and its role when established.
# RU: Показать точный параметр, необязательность и назначение, если оно известно.
def parameter_lines(name, parameters, ru):
    if not parameters:
        return "Аргументов нет." if ru else "Takes no arguments."
    lines = []
    for parameter, type_, optional, default in parameters:
        formal = parameter.lstrip(".")
        pair = FORMAL_NOTES.get((name, formal)) or parameter_note(name, formal, "")
        if not pair[0] or not pair[1]:
            pair = PARAMETERS.get(formal, pair)
        if parameter.startswith("...") and not pair[0]:
            pair = ("Additional positional arguments, in the order supplied.",
                    "Дополнительные позиционные аргументы в порядке передачи.")
        label = f"{parameter}:{type_}" if type_ else parameter
        lines.append(f"- `{label}`")
        if optional == "1":
            lines[-1] += (f" — по умолчанию `{default}`" if ru else f" — defaults to `{default}`") if default else (
                " — необязательный" if ru else " — optional")
        if pair[ru]:
            lines[-1] += (" " if optional == "1" else " — ") + pair[ru]
    return "\n".join(lines)


# EN: Produce a typed call example where prepared demo data is supplied by its caller.
# RU: Сформировать пример типизированного вызова с данными, переданными вызывающей стороной.
def call_example(name, declaration, parameters, types):
    owner, _, member = name.rpartition(".")
    short = owner.rsplit(".", 1)[-1]
    result = declaration.syntax.rsplit("):", 1)[-1]
    imports = set()
    for type_ in [result] + [item[1] for item in parameters]:
        imports.update(types[k] for k in re.findall(r"[A-Za-z_]\w*", type_) if k in types)
    if declaration.scope == "global":
        receiver = member
        if owner:
            imports.add(name)
    else:
        if "." in owner:
            imports.add(owner)
        receiver = f"{short}.{member}" if declaration.scope == "static" else f"receiver.{member}"
    arguments = [p for p, _, _, _ in parameters if not p.startswith("...")]
    declarations_ = [f"{p}:{type_ or '*'}" for p, type_, _, _ in parameters if not p.startswith("...")]
    if declaration.scope == "instance":
        declarations_.insert(0, f"receiver:{short}")
    rest = any(p.startswith("...") for p, _, _, _ in parameters)
    if rest:
        declarations_.append("...extra")
        bound = "receiver" if declaration.scope == "instance" else short if declaration.scope == "static" else "null"
        expression = f"{receiver}.apply({bound}, [{', '.join(arguments)}].concat(extra))"
    else:
        expression = f"{receiver}({', '.join(arguments)})"
    source = "\n".join(f"import {item};" for item in sorted(imports))
    statement = expression + ";" if result == "void" else "return " + expression + ";"
    return (source + "\n\n" if source else "") + (
        f"function call{member[0].upper() + member[1:]}({', '.join(declarations_)}):{result} {{\n    {statement}\n}}")


# EN: Use each constant in its actual option, listener or sampled-object context.
# RU: Использовать константу в её реальном контексте параметра, события или образца.
def constant_example(name, declaration):
    owner, _, member = name.rpartition(".")
    short = owner.rsplit(".", 1)[-1]
    import_ = f"import {owner};\n" if "." in owner else ""
    if owner == "Array" and member in ARRAY_FLAGS:
        _, _, items, result = ARRAY_FLAGS[member]
        return f"var items:Array = {items};\nvar result:* = items.sort(Array.{member});\ntrace(result); // {result}"
    if declaration.scope == "instance":
        return f"{import_}function inspect(sample:{short}):void {{\n    trace(sample.{member});\n}}"
    if owner.startswith("flash.events.") and short.endswith("Event"):
        return (f"{import_}addEventListener({short}.{member}, function(event:{short}):void {{\n"
                "    trace(event.type);\n});")
    if short == "MultitouchInputMode":
        return (f"{import_}import flash.ui.Multitouch;\n"
                f"Multitouch.inputMode = {short}.{member};\ntrace(Multitouch.inputMode);")
    if short == "Keyboard":
        return (f"{import_}import flash.events.KeyboardEvent;\n"
                "function isPressed(event:KeyboardEvent):Boolean {\n"
                f"    return event.keyCode == Keyboard.{member};\n}}")
    if short == "Endian":
        return f"{import_}import flash.utils.ByteArray;\nvar bytes:ByteArray = new ByteArray();\nbytes.endian = Endian.{member};"
    if short == "ObjectEncoding":
        return f"{import_}import flash.utils.ByteArray;\nvar bytes:ByteArray = new ByteArray();\nbytes.objectEncoding = ObjectEncoding.{member};"
    if short in {"URLRequestMethod", "URLLoaderDataFormat", "TextFieldType", "TextFormatAlign"}:
        receiver, property_, argument = {
            "URLRequestMethod": ("flash.net.URLRequest", "method", '"status"'),
            "URLLoaderDataFormat": ("flash.net.URLLoader", "dataFormat", ""),
            "TextFieldType": ("flash.text.TextField", "type", ""),
            "TextFormatAlign": ("flash.text.TextFormat", "align", ""),
        }[short]
        type_ = receiver.rsplit(".", 1)[-1]
        return (f"{import_}import {receiver};\nvar target:{type_} = new {type_}({argument});\n"
                f"target.{property_} = {short}.{member};")
    assignments = {
        "StageAlign": "stage.align", "StageScaleMode": "stage.scaleMode", "StageQuality": "stage.quality",
        "BlendMode": "blendMode", "StageDisplayState": "stage.displayState",
    }
    if short in assignments:
        return f"{import_}{assignments[short]} = {short}.{member};"
    return f"{import_}trace({short + '.' if short else ''}{member});"


# EN: Render an authored usage or a typed invocation consistent with the declaration.
# RU: Вывести авторский пример или типизированный вызов по объявлению.
def article_sections(name, declaration, ru, types):
    syntax, parameters_heading, result_heading, value_heading, example_heading, guide_heading = HEADINGS[
        "ru" if ru else "en"]
    operation = OPERATIONS.get(name)
    short_owner = name.rpartition(".")[0].rsplit(".", 1)[-1]
    short_name = name.rsplit(".", 1)[-1]
    if declaration.kind == "constant":
        return constant_sections(name, declaration, ru, syntax, value_heading, example_heading)
    if declaration.kind == "property":
        return property_sections(name, declaration, ru, syntax, value_heading, example_heading, guide_heading)
    parameters = declaration_parameters(declaration.syntax, "as3")
    result = declaration.syntax.rsplit("):", 1)[-1]
    if name == "flash.text.engine.ElementFormat.getFontMetrics":
        intro = ("Создаёт независимый снимок метрик зарегистрированного или встроенного CFF-шрифта."
                 if ru else "Create an independent design metric snapshot for a registered or embedded CFF face.")
        example = ("import flash.text.engine.ElementFormat;\nimport flash.text.engine.FontDescription;\n"
                   "import flash.text.engine.FontMetrics;\n"
                   'var f:ElementFormat = new ElementFormat(new FontDescription("FVM Device", "bold"), 20);\n'
                   "var m:FontMetrics = f.getFontMetrics();\ntrace(m.emBox.width);")
    elif short_owner in {"TextJustifier", "SpaceJustifier", "EastAsianJustifier"}:
        intro = ("Независимая конфигурация выравнивания абзаца до компоновки."
                 if ru else "Independent paragraph justification settings before composition.")
        if short_name == "getJustifierForLocale":
            example = ("import flash.text.engine.TextJustifier;\n"
                       'var j:TextJustifier = TextJustifier.getJustifierForLocale("ja-JP");\ntrace(j.locale);')
        else:
            concrete = "EastAsianJustifier" if short_owner == "EastAsianJustifier" else "SpaceJustifier"
            example = (f"import flash.text.engine.{concrete};\nimport flash.text.engine.TextJustifier;\n"
                       f"var j:{concrete} = new {concrete}();\n"
                       "var copy:TextJustifier = j.clone();\ntrace(copy.locale);")
    elif short_owner == "GroupElement":
        intro = ("Действие над деревом содержимого FTE; подробнее см. отдельный справочник."
                 if ru else "Edit or inspect the FTE content tree; see the linked method reference.")
        prefix = ("import flash.text.engine.ContentElement;\nimport flash.text.engine.TextElement;\n"
                  "import flash.text.engine.GroupElement;\n"
                  'var a:TextElement = new TextElement("ab");\n'
                  "var v:Vector.<ContentElement> = new Vector.<ContentElement>();\n"
                  "v.push(a);\nvar g:GroupElement = new GroupElement(v);\n")
        calls = {
            "getElementAt": "trace(g.getElementAt(0) === a);",
            "getElementAtCharIndex": "trace(g.getElementAtCharIndex(1) === a);",
            "getElementIndex": "trace(g.getElementIndex(a));",
            "groupElements": "trace(g.groupElements(0, 1).elementCount);",
            "ungroupElements": "g.groupElements(0, 1);\ng.ungroupElements(0);",
            "mergeTextElements": 'v = new Vector.<ContentElement>();\nv.push(new TextElement("cd"));\n'
                                 "g.replaceElements(1, 1, v);\ntrace(g.mergeTextElements(0, 2).text);",
            "splitTextElement": "trace(g.splitTextElement(0, 1).text);",
            "replaceElements": "trace(g.replaceElements(0, 1, null).length);",
            "setElements": "g.setElements(null);\ntrace(g.elementCount);",
        }
        example = prefix + calls[short_name]
    elif operation:
        intro, example = operation[ru], operation[2]
    else:
        intro = (f"Метод `{short_name}` класса `{short_owner}`." if ru else
                 f"`{short_name}` is a method of `{short_owner}`.") if declaration.kind == "method" else (
                     f"Функция `{name}`." if ru else f"Call `{name}` as a package function.")
        example = call_example(name, declaration, parameters, types)
    result_note = ("Не возвращает значения." if ru else "Returns no value.") if result == "void" else (
        f"Тип возвращаемого значения — `{result}`." if ru else f"The return type is `{result}`.")
    qualifier = "public static function " if declaration.scope == "static" else "public function "
    sections = [intro, block(syntax, qualifier + declaration.syntax),
                "## " + parameters_heading + "\n\n" + parameter_lines(name, parameters, ru),
                "## " + result_heading + "\n\n" + result_note, block(example_heading, example)]
    if declaration.guide:
        leaf = declaration.guide + (".ru" if ru else "") + ".md"
        sections.append(f"[{guide_heading}]({leaf})")
    return sections


# EN: Show a typed instance property as accessors. Use an unlocked request to
# demonstrate one valid edit, including the irreversible lock transition.
# RU: Показать типизированное свойство экземпляра через методы доступа.
# Изменить ещё не заблокированный запрос, в том числе показать саму блокировку.
def property_sections(name, declaration, ru, heading, value_heading, example_heading, guide_heading):
    owner, _, member = name.rpartition(".")
    short = owner.rsplit(".", 1)[-1]
    value_type = declaration.syntax.partition(":")[2]
    syntax = (f"public function get {member}():{value_type}\n"
              f"public function set {member}(value:{value_type}):void")
    intro = (f"Свойство экземпляра `{short}` для чтения и записи." if ru else
             f"Readable and writable instance property of `{short}`.")
    if owner in {"flash.display.Shader", "flash.display.ShaderParameter", "flash.display.ShaderInput", "flash.display.ShaderJob"}:
        readonly = (short == "ShaderParameter" and member in {"index", "type"} or
                    short == "ShaderInput" and member in {"index", "channels"} or
                    short == "ShaderJob" and member == "progress")
        writeonly = short == "Shader" and member == "byteCode"
        if readonly:
            syntax = syntax.split("\n", 1)[0]
            intro = ("Свойство только для чтения." if ru else "Read-only property.")
        if writeonly:
            syntax = syntax.split("\n", 1)[1]
            intro = ("Свойство только для записи." if ru else "Write-only property.")
        note = (("Синхронный конечный CPU-профиль." if ru else "Synchronous finite CPU profile.") if short == "ShaderJob" else
                ("Управляемые описания PBJ." if ru else "Managed PBJ descriptors."))
        example = (f"import {owner};\n" +
                   ("import flash.utils.ByteArray;\nfunction install(s:Shader, pbj:ByteArray):void {\n    s.byteCode = pbj;\n}"
                    if writeonly else f"function inspect(sample:{short}):void {{\n    trace(sample.{member});\n}}"))
    elif owner == "flash.ui.Multitouch":
        syntax = f"public static function get {member}():{value_type}"
        if member == "inputMode":
            syntax += "\npublic static function set inputMode(value:String):void"
            intro = ("Запрос режима ввода для хоста в профиле FP10.1."
                     if ru else "Host input-mode request in the FP10.1 profile.")
            note = ("Начальный режим gesture. Явные вызовы C API не синтезируют мышь."
                    if ru else "Initial mode is gesture. Explicit C API calls do not synthesize mouse events.")
            example = ("import flash.ui.Multitouch;\nimport flash.ui.MultitouchInputMode;\n"
                       "Multitouch.inputMode = MultitouchInputMode.TOUCH_POINT;\n"
                       "trace(Multitouch.inputMode);")
        else:
            intro = ("Статическое свойство только для чтения."
                     if ru else "Read-only static property.")
            notes = {
                "maxTouchPoints": ("Количество контактов, заявленное хостом.", "Host-declared concurrent contact count."),
                "supportsTouchEvents": ("Истина при ненулевом количестве контактов от хоста.", "True for a nonzero host-declared contact count."),
                "supportsGestureEvents": ("Пока false: доставка жестов AVM2 ещё не реализована.", "Currently false: AVM2 gesture delivery is not implemented yet."),
                "supportedGestures": ("Пока null: жесты AVM2 ещё не поддерживаются.", "Currently null: AVM2 gestures are not supported yet."),
            }
            note = notes[member][0 if ru else 1]
            example = f"import flash.ui.Multitouch;\ntrace(Multitouch.{member});"
    elif owner == "flash.events.TouchEvent":
        if member in {"stageX", "stageY"}:
            syntax = syntax.split("\n", 1)[0]
            intro = "Свойство только для чтения." if ru else "Read-only property."
            note = ("Координата сцены в пикселях; для хоста хранится точный снимок."
                    if ru else "Stage coordinate in pixels; host delivery retains the exact snapshot.")
        elif member in {"sizeX", "sizeY", "pressure"}:
            note = ("Данные датчика; NaN обозначает неизвестное значение."
                    if ru else "Sensor data; NaN denotes an unavailable value.")
        elif member in {"commandKey", "controlKey"}:
            note = ("Дополнительное поле AIR как данные события, не системный опрос."
                    if ru else "Additional AIR event data, not a physical modifier poll.")
        elif member == "isRelatedObjectInaccessible":
            note = ("Флаг данных события; не вводит отдельную проверку доступа."
                    if ru else "Event-data flag; does not introduce an access check.")
        else:
            note = ("Поле отдельного контакта в профиле FP10.1."
                    if ru else "An individual contact field in the FP10.1 profile.")
        example = (f"import {owner};\n"
                   f"function inspect(sample:{short}):void {{\n    trace(sample.{member});\n}}")
    elif owner == "flash.filters.ShaderFilter":
        note = ("Геометрия расширений и конечный профиль CPU-фильтра." if ru else
                "Extension geometry and finite CPU filter profile.")
        example = f"import {owner};\nfunction inspect(filter:ShaderFilter):void {{\n    trace(filter.{member});\n}}"
    elif owner == "flash.text.engine.FontDescription":
        values = {
            "fontName": '"Title"', "fontWeight": '"bold"', "fontPosture": '"italic"',
            "fontLookup": '"embeddedCFF"', "renderingMode": '"normal"',
            "cffHinting": '"none"', "locked": "true",
        }
        note = ("Измените свойство до блокировки. После блокировки редактируйте копию из `clone()`."
                if ru else "Edit before locking. Once locked, edit the copy returned by `clone()`.")
        example = (f"import {owner};\nvar face:{short} = new {short}();\n"
                   f"trace(face.{member});\nface.{member} = {values[member]};\ntrace(face.{member});")
    elif owner == "flash.text.engine.ElementFormat":
        values = {
            "fontDescription": 'new FontDescription("Title")', "fontSize": "20",
            "color": "0x225577", "alpha": "0.75", "textRotation": '"rotate90"',
            "dominantBaseline": '"ideographicCenter"', "alignmentBaseline": '"roman"',
            "baselineShift": "-2", "kerning": '"off"', "trackingRight": "1.5",
            "trackingLeft": "0.5", "locale": '"ru"', "breakOpportunity": '"all"',
            "digitCase": '"lining"', "digitWidth": '"tabular"', "ligatureLevel": '"none"',
            "typographicCase": '"uppercase"', "locked": "true",
        }
        note = ("Измените свойство до блокировки формата. Шрифт блокируется при присоединении."
                if ru else "Edit before locking the style. A font description locks when attached.")
        imports = f"import {owner};\n"
        if member == "fontDescription":
            imports += "import flash.text.engine.FontDescription;\n"
        example = (imports + f"var style:{short} = new {short}();\n"
                   f"trace(style.{member});\nstyle.{member} = {values[member]};\ntrace(style.{member});")
    elif owner == "flash.text.engine.FontMetrics":
        syntax = f"public var {member}:{value_type}"
        note = ("Изменяемый снимок. Размеры и смещения в пикселях, масштабы безразмерны; "
                "неизвестные метрики от шрифта — NaN." if ru else
                "Mutable snapshot. Lengths and offsets are pixels, scales are ratios; unavailable font metrics are NaN.")
        example = ("import flash.geom.Rectangle;\nimport flash.text.engine.FontMetrics;\n"
                   "var m:FontMetrics = new FontMetrics(new Rectangle(0, -16, 20, 20), "
                   "-5, 1, 2, 1, 3, 0.5, -8, 0.6);\n"
                   + f"trace(m.{member});\n")
        example += ("m.emBox = new Rectangle(0, -8, 10, 10);" if member == "emBox" else
                    f"m.{member} = 1;")
    elif short in {"TextBlock", "TabStop", "TextJustifier", "SpaceJustifier", "EastAsianJustifier"} and owner.startswith("flash.text.engine."):
        readonly = {"locale", "firstLine", "lastLine", "firstInvalidLine", "textLineCreationResult"}
        concrete = "SpaceJustifier" if short == "TextJustifier" else short
        imports = f"import flash.text.engine.{concrete};\n"
        values = {
            "content": 'new TextElement("Hello")', "tabStops": "tabs",
            "textJustifier": "new SpaceJustifier()", "lineRotation": '"rotate90"',
            "baselineZero": '"roman"', "bidiLevel": "1", "applyNonLinearFontScaling": "false",
            "baselineFontDescription": "new FontDescription()", "baselineFontSize": "18",
            "userData": "42", "alignment": '"decimal"', "position": "40",
            "decimalAlignmentToken": '"."', "lineJustification": '"allButLast"',
            "letterSpacing": "true", "justificationStyle": '"pushOutOnly"',
        }
        extra = {
            "content": "import flash.text.engine.TextElement;\n",
            "tabStops": "import flash.text.engine.TabStop;\n",
            "textJustifier": "import flash.text.engine.SpaceJustifier;\n",
            "baselineFontDescription": "import flash.text.engine.FontDescription;\n",
        }
        example = imports + extra.get(member, "") + f"var item:{concrete} = new {concrete}();\n"
        if member in readonly:
            syntax = f"public function get {member}():{value_type}"
            intro = "Свойство только для чтения." if ru else "Read-only property."
            note = ("Локаль из конструктора." if ru else "Locale from the constructor.") if member == "locale" else (
                "До компоновки значение равно null." if ru else "Null before line composition.")
        else:
            if member == "tabStops":
                example += 'var tabs:Vector.<TabStop> = new Vector.<TabStop>();\ntabs.push(new TabStop("start", 20));\n'
            example += f"item.{member} = {values[member]};\n"
            note = ("Настройка абзаца. Блок копирует записи табуляции и выравнивания."
                    if ru else "Paragraph setting; the block copies tabs and justifiers.")
        example += f"trace(item.{member});"
    elif owner == "flash.text.engine.GroupElement":
        syntax = "public function get elementCount():int"
        intro = "Свойство только для чтения." if ru else "Read-only property."
        note = ("Число непосредственных детей, не символов и не вложенных потомков."
                if ru else "Counts immediate children, not characters or nested descendants.")
        example = ("import flash.text.engine.GroupElement;\n"
                   "var g:GroupElement = new GroupElement();\ntrace(g.elementCount);")
    elif owner == "flash.text.engine.ContentElement":
        readonly = {"groupElement", "rawText", "text", "textBlock", "textBlockBeginIndex"}
        imports = "import flash.text.engine.ContentElement;\nimport flash.text.engine.TextElement;\n"
        example = imports + 'var leaf:ContentElement = new TextElement("Hello");\n'
        if member in readonly:
            syntax = f"public function get {member}():{value_type}"
            intro = "Свойство только для чтения." if ru else "Read-only property."
            note = ("У неприсоединённого листа ссылки на группу/блок равны null, индекс равен -1."
                    if ru else "An unattached leaf has null group/block references and index -1.")
        else:
            values = {"elementFormat": "new ElementFormat(null, 18)", "eventMirror": "new EventDispatcher()",
                      "textRotation": '"rotate90"', "userData": '{name:"example"}'}
            extra = {"elementFormat": "import flash.text.engine.ElementFormat;\n",
                     "eventMirror": "import flash.events.EventDispatcher;\n"}
            example = extra.get(member, "") + example + f"leaf.{member} = {values[member]};\n"
            note = ("Присвоенный стиль блокируется; остальные значения удерживаются."
                    if ru else "An attached style locks; the remaining values are retained.")
        example += f"trace(leaf.{member});"
    elif owner == "flash.text.engine.TextElement":
        syntax = "public function set text(value:String):void"
        intro = ("Запись текста; чтение наследуется от ContentElement."
                 if ru else "Text setter; the getter is inherited from ContentElement.")
        note = ("Строка UTF-16; null допустим." if ru else "Counted UTF-16; null is allowed.")
        example = ("import flash.text.engine.TextElement;\nimport flash.text.engine.ContentElement;\n"
                   'var leaf:TextElement = new TextElement("Hello");\nleaf.text = "Привет";\n'
                   "trace(ContentElement(leaf).text);")
    elif owner == "flash.text.engine.GraphicElement":
        values = {"elementHeight": "24", "elementWidth": "36", "graphic": "new Shape()"}
        imports = "import flash.text.engine.GraphicElement;\n"
        if member == "graphic":
            imports += "import flash.display.Shape;\n"
        example = (imports + f"var leaf:GraphicElement = new GraphicElement();\nleaf.{member} = "
                   + values[member] + f";\ntrace(leaf.{member});")
        note = ("Резерв места не меняет масштаб или родителя объекта."
                if ru else "Reserved dimensions do not change the object's scale or parent.")
    else:
        note = f"Тип значения — `{value_type}`." if ru else f"Value type is `{value_type}`."
        example = (f"import {owner};\nfunction update(item:{short}, value:{value_type}):void {{\n"
                   f"    item.{member} = value;\n    trace(item.{member});\n}}")
    sections = [intro, block(heading, syntax), f"## {value_heading}\n\n{note}", block(example_heading, example)]
    if declaration.guide:
        leaf = declaration.guide + (".ru" if ru else "") + ".md"
        sections.append(f"[{guide_heading}]({leaf})")
    return sections


# EN: Distinguish literal constants from values assigned to each sample by its producer.
# RU: Различать литеральные константы и значения, присваиваемые при создании образца.
def constant_sections(name, declaration, ru, heading, value_heading, example_heading):
    owner, _, member = name.rpartition(".")
    short = owner.rsplit(".", 1)[-1]
    if owner == "Array" and member in ARRAY_FLAGS:
        purpose = ARRAY_FLAGS[member][ru]
    elif owner.startswith("flash.events.") and short.endswith("Event"):
        purpose = ("Строковый тип события для подписки через addEventListener." if ru else
                   "Event type string for subscriptions through addEventListener.")
    elif short in CONSTANT_FAMILIES:
        purpose = CONSTANT_FAMILIES[short][ru]
    elif declaration.scope == "instance":
        purpose = ("Свойство только для чтения. Значение задаёт источник при создании объекта." if ru else
                   "Read-only property populated by the producer when it creates the object.")
    else:
        purpose = f"Константа `{owner or 'ActionScript'}`." if ru else f"Constant of `{owner or 'ActionScript'}`."
    _, _, literal = declaration.syntax.partition(" = ")
    value = f"`{literal}`" if literal else (
        "Зависит от экземпляра." if ru else "Depends on the instance.")
    qualifier = "public static const " if declaration.scope == "static" else "public const "
    return [purpose, block(heading, qualifier + declaration.syntax), f"## {value_heading}\n\n{value}",
            block(example_heading, constant_example(name, declaration))]


# EN/RU: Wrap source without transforming its bytes / поместить исходник в блок без преобразований.
def block(heading, source):
    return f"## {heading}\n\n```actionscript\n{source}\n```"
