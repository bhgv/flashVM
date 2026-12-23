# Copyright (c) 2026 bhgv
"""Extract parameter types and defaults without reconstructing the language grammar.
Извлечь типы и значения по умолчанию из готовых деклараций справочника.
"""

import re

NAME = re.compile(r"(?:\.\.\.)?[A-Za-z_$][\w$]*\Z")  # Public parameter, including rest syntax.
ARGUMENT_NOTES = {  # Verified parameter contracts shared by both reference locales.
    ("MovieClip.moveTo", "x"): ("Horizontal destination in the clip's local pixels.",
                               "Координата назначения по горизонтали в локальных пикселях клипа."),
    ("MovieClip.moveTo", "y"): ("Vertical destination in the clip's local pixels.",
                               "Координата назначения по вертикали в локальных пикселях клипа."),
    ("MovieClip.lineTo", "x"): ("Horizontal end point in the clip's local pixels.",
                               "Горизонтальная координата конца отрезка в локальных пикселях клипа."),
    ("MovieClip.lineTo", "y"): ("Vertical end point in the clip's local pixels.",
                               "Вертикальная координата конца отрезка в локальных пикселях клипа."),
    ("MovieClip.createEmptyMovieClip", "depth"): ("Depth in the receiver's display list. A new placement at an occupied depth replaces the previous child.",
                                                  "Глубина в списке отображения получателя. Размещение на занятой глубине заменяет предыдущего потомка."),
    ("TextField.replaceText", "beginIndex"): ("First UTF-16 code unit. The index must be on a scalar boundary.",
                                             "Начальная позиция в единицах UTF-16. Индекс должен совпадать с границей символа Unicode."),
    ("TextField.replaceText", "endIndex"): ("Exclusive UTF-16 end. Equal start and end insert without deleting.",
                                           "Правая граница в единицах UTF-16, не входящая в диапазон. Равные границы означают вставку."),
    ("TextField.replaceText", "newText"): ("Replacement string. An empty value deletes the range.",
                                          "Строка для замены. Пустая строка удаляет диапазон."),
    ("Array.splice", "startIndex"): ("Zero-based start. A negative start is relative to the array length.",
                                     "Начальный индекс от нуля. Отрицательный индекс отсчитывается от длины массива."),
    ("Array.splice", "deleteCount"): ("Number of elements to remove starting at the resolved index.",
                                      "Число элементов, удаляемых с вычисленного начального индекса."),
    ("String.split", "delimiter"): ("Separator used to break the input into an array of substrings.",
                                     "Разделитель, по которому исходная строка делится на элементы массива."),
    ("String.split", "limit"): ("Maximum elements requested in the resulting array.",
                                 "Запрашиваемый максимум элементов полученного массива."),
    ("String.substr", "start"): ("Offset in UTF-16 units. Negative offsets count from the end.",
                                 "Смещение в единицах UTF-16. Отрицательные значения отсчитываются от конца."),
    ("String.substr", "length"): ("Maximum length of the returned part, in UTF-16 units.",
                                  "Максимальная длина возвращаемой части в единицах UTF-16."),
    ("parseInt", "radix"): ("Numeric base, usually 2 through 36. See the implementation guide for prefixes and the default.",
                           "Основание системы счисления, обычно от 2 до 36. Префиксы и режим по умолчанию описаны в руководстве."),
    ("setInterval", "interval"): ("Period in milliseconds between owner-loop timer deliveries.",
                                  "Период в миллисекундах между вызовами таймера в цикле владельца."),
    ("setTimeout", "delay"): ("Milliseconds until the one-shot callback becomes eligible.",
                              "Задержка в миллисекундах до готовности однократного вызова."),
    ("vfs.read", "count"): ("Maximum requested bytes, from 0 to 2048. EOF can produce a shorter result.",
                            "Максимум запрошенных байтов от 0 до 2048. На конце файла результат может быть короче."),
    ("vfs.write", "bytes"): ("Dense array with up to 2048 integers in 0–255. The call snapshots these bytes.",
                             "Плотный массив до 2048 целых значений от 0 до 255. Вызов копирует байты."),
    ("vfs.open", "mode"): ('Use "r" for read, "w" for write without truncation, "rw" for both, or "wx" for exclusive creation.',
                           'Используйте "r" для чтения, "w" для записи без усечения, "rw" для обеих операций или "wx" для эксклюзивного создания.'),
    ("vfs.close", "token"): ("Positive ticket returned by launch. Closing a pending ticket requests cancellation.",
                             "Положительный номер от launch. Закрытие незавершённого запроса запрашивает отмену."),
    ("vfs.chan", "slots"): ("Integer queue capacity from 0 through 8. Zero selects the rendezvous form.",
                            "Целая ёмкость очереди от 0 до 8. Ноль выбирает режим встречи отправителя и получателя."),
    ("Sys.open", "mode"): ("Operation mode and allowed flags, such as Sys->OREAD or Sys->OWRITE.",
                            "Режим открытия и допустимые флаги, например Sys->OREAD или Sys->OWRITE."),
    ("Sys.create", "perm"): ("Permissions and entry-type bits. Use Sys->DMDIR to create a directory with Sys->OREAD.",
                             "Права и биты типа записи. Для каталога передайте Sys->DMDIR и режим Sys->OREAD."),
}


# EN: Yield characters and their offsets outside quoted defaults, including escaped quotes.
# RU: Передать символы и смещения вне строковых значений, учитывая экранирование кавычек.
def declaration_structure(text):
    quote = ""
    escaped = False
    for offset, char in enumerate(text):
        if quote:
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == quote:
                quote = ""
        elif char in {'"', "'"}:
            quote = char
        else:
            yield offset, char


# EN: Split at outer delimiters, preserving nested types and literal defaults.
# RU: Делить параметры по внешним разделителям, сохраняя вложенные типы и строковые значения.
def parameter_fields(text, language):
    parentheses = 0
    brackets = 0
    angles = 0
    optional = False
    start = 0
    for offset, char in declaration_structure(text):
        if char == "(":
            parentheses += 1
        elif char == ")":
            parentheses -= 1
        elif char == "[" and not parentheses and not angles:
            brackets += 1
            optional = language != "limbo" and not text[start:offset].strip().rstrip("[")
        elif char == "]" and brackets:
            brackets -= 1
        elif char == "<":
            angles += 1
        elif char == ">" and angles:
            angles -= 1
        elif char == "," and not parentheses and not angles and (not brackets or optional):
            yield text[start:offset].strip(), optional
            start = offset + 1
            optional = optional and bool(brackets)
    if start < len(text):
        yield text[start:].strip(), optional


# EN: Return name, declared type, optional flag and default for each admissible parameter.
# RU: Вернуть имя, объявленный тип, необязательность и значение по умолчанию каждого параметра.
def declaration_parameters(signature, language):
    if "(" not in signature or ")" not in signature:
        return []
    start = signature.index("(")
    depth = 1
    fields = signature[start + 1:]
    end = 0
    for offset, char in declaration_structure(fields):
        if char == "(":
            depth += 1
        elif char == ")":
            depth -= 1
            if depth == 0:
                end = offset
                break
    if depth:
        return []
    grouped = []
    result = []
    for field, optional in parameter_fields(fields[:end], language):
        if language != "limbo":
            field = field.lstrip("[").rstrip("]")
        declaration, _, default = field.partition("=")
        name, separator, typ = (part.strip() for part in declaration.partition(":"))
        if not NAME.fullmatch(name):
            continue
        if language == "limbo" and not separator:
            grouped.append(name)
            continue
        for member in (*grouped, name):
            result.append((member, typ, "1" if optional or default else "0", default.strip()))
        grouped.clear()
    return result


# EN: Reuse scoped parameter descriptions and their translations where behavior is known.
# RU: Переиспользовать проверенные пояснения и переводы параметров в их контексте.
def parameter_note(symbol, parameter, authored):
    pair = ARGUMENT_NOTES.get((symbol, parameter))
    if not pair and symbol.startswith("vfs."):
        if parameter == "path":
            pair = ("Path in the mounted VFS. Relative names start at the session's working directory.",
                    "Путь в смонтированной VFS. Относительные имена разрешаются от рабочего каталога сессии.")
        if parameter == "offset":
            pair = ("Absolute byte offset. Use an exact integer from 0 to 2⁵³−1.",
                    "Абсолютное смещение в байтах. Передайте точное целое от 0 до 2⁵³−1.")
    if not pair and symbol.startswith("Math.") and parameter in {"x", "y", "tangent"}:
        pair = MATH_ARGUMENTS.get((symbol, parameter))
    return (authored, pair[1] if pair else "") if authored else pair or ("", "")


MATH_ARGUMENTS = {  # Operand semantics that depend on the exact numeric method.
    ("Math.atan2", "y"): ("Vertical component of the vector, passed first.", "Вертикальная составляющая вектора, передаётся первой."),
    ("Math.atan2", "x"): ("Horizontal component of the vector.", "Горизонтальная составляющая вектора."),
    ("Math.pow", "x"): ("Base of the power.", "Основание степени."),
    ("Math.pow", "y"): ("Exponent.", "Показатель степени."),
    ("Math.sin", "x"): ("Angle in radians.", "Угол в радианах."),
    ("Math.cos", "x"): ("Angle in radians.", "Угол в радианах."),
    ("Math.tan", "x"): ("Angle in radians.", "Угол в радианах."),
    ("Math.asin", "x"): ("Sine value from −1 through 1.", "Синус от −1 до 1."),
    ("Math.acos", "x"): ("Cosine value from −1 through 1.", "Косинус от −1 до 1."),
    ("Math.atan", "tangent"): ("Tangent of the desired angle.", "Тангенс искомого угла."),
    ("Math.sqrt", "x"): ("Nonnegative radicand.", "Неотрицательное подкоренное значение."),
    ("Math.log", "x"): ("Positive argument for a finite logarithm.", "Положительный аргумент для конечного логарифма."),
}
