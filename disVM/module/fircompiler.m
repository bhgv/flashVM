# Copyright (c) 2026 bhgv
# EN: Optional compiler service for source snapshots and owned output bytes.
# RU: Сервис компиляции снимков исходника с собственными выходными байтами.
Fircompiler: module
{
    PATH: con "$Fircompiler"; # Builtin present only in explicitly linked compiler hosts.
    AS1, # Numeric ActionScript 1 compatibility profile.
    AS2, # Numeric ActionScript 2 compatibility profile.
    AS3, # Scalar ActionScript 3 source profile.
    Limbo: con iota + 1; # Bounded executable Limbo source profiles.
    Dis, # Complete NC64 Dis module for this runtime contract.
    Fir, # Canonical textual FIR after optional optimization.
    Swf, # Complete SWF8 linked from the private SWO.
    Actions, # AS1 or optional AS2 View compile to a validated standard AVM1 action block.
    DebugActions: con iota + 1; # Same frontend with debugger marks, path is the numeric source unit.
    DebugSwf: con 6; # Compile one standalone movie and return its matching SWD.
    Swf9: con 7; # Compile a standalone AS3 script or document class into AVM2 SWF 9.
    ListSources: con 3; # Selected source paths with ordinary project code.
    DebugScene: con 2; # compileproject flag for generated scene classes with an authored body.
    Ok, # Complete independent artifact and debug bytes.
    Invalid, # Invalid language, target or optimization option.
    Source, # Source frontend failure; inspect the copied diagnostic kind/span.
    Verify, # FIR reader/verifier/optimizer failure.
    Backend, # Dis/object/linker rejection.
    Resource, # Allocation or temporary/output I/O failure.
    Limit: con iota; # Source or output byte budget exceeded.
    MaxSource: con 65536; # Exact UTF-8 byte budget for the unnamed profile.
    MaxFrameSource: con 8192; # Exact UTF-8 byte budget for the Actions target.
    MaxFrameActions: con 32767; # Bytecode budget, including ActionEnd.
    MaxWorkspaceSource: con 2097152; # Bytes per named Limbo input or AS3 project source.
    MaxResult: con 2097152; # Independent artifact and debug byte budgets.

    # EN: Capture source bytes. Limbo/Dis with path uses Coco/R, FIR and NC64
    # linking and returns a .sbl map. Resolve path and include in the caller's
    # namespace. With nil or empty path, use the bounded in-memory frontend
    # and FIRDBG1. Actions uses the selected AS1 or AS2 View frontend and returns raw AVM1.
    # For DebugActions use optimize=0 and the decimal source unit (1..4095) in path.
    # The other targets use the bounded frontend for any path.
    # optimize is 0 or 1. Return stage, copied artifact/debug, message, kind,
    # one-based line, zero-based byte offset, byte length, another source path
    # (nil for the input document), and the first located error text. Missing
    # coordinates are 0/-1/0. On failure both arrays are nil. Only the caller waits.
    # RU: Скопировать source. Limbo/Dis с path проходит Coco/R, FIR и линкер
    # NC64, возвращает .sbl. Path и include разрешаются в namespace caller.
    # Пустой path выбирает ограниченный фронтенд и FIRDBG1. Остальные цели
    # используют этот фронтенд. Actions выбирает AS1 или AS2 View и возвращает байткод
    # AVM1 без массива символов. Для DebugActions передать optimize=0 и номер
    # исходника 1..4095 десятичной строкой в path. Результат включает
    # стадию, копии артефакта/символов, сообщение, вид ошибки, строку от 1,
    # байтовое смещение от 0, длину, путь другого исходника (nil для входного
    # документа) и текст первой найденной ошибки. Без позиции 0/-1/0.
    # При ошибке массивы nil. Ожидает только вызывающий процесс.
    compile: fn(language, target, optimize: int, source: array of byte, path: string):
        (int, array of byte, array of byte, string, int, int, int, int, string, string);

    # EN: Compile a named Limbo module with copied VFS paths and in-memory
    # include buffers. Overrides are resolved before workspace files and the SDK.
    # RU: Собрать именованный Limbo модуль с копиями путей и буферов include
    # из памяти. Они проверяются прежде файлов рабочей области и SDK.
    compileworkspace: fn(optimize: int, source: array of byte, path: string, files: array of (string, array of byte)):
        (int, array of byte, array of byte, string, int, int, int, int, string, string);

    # EN: Compile a named AS1/AS2 program with textual includes; the editor
    # snapshots override VFS files. Debug SWD contains the expanded source.
    # RU: Собрать AS1/AS2 с текстовыми include; буферы редактора приоритетны.
    # SWD отладки содержит развёрнутый исходник.
    compilelegacy: fn(language, target, optimize: int, source: array of byte, path: string, files: array of (string, array of byte)):
        (int, array of byte, array of byte, string, int, int, int, int, string, string);

    # EN: Link an AS3 script or document with named source and SWC snapshots.
    # Return the same tuple as compile. Debug=1 embeds all ABC source locations.
    # DebugScene embeds positions in authored scene scripts. ListSources returns selected paths.
    # RU: Связать скрипт запуска или класс документа AS3 со снимками исходников и SWC.
    # Вернуть кортеж compile. Debug=1 встраивает все позиции исходников ABC.
    # DebugScene встраивает позиции только для пользовательского кода клипов проекта SWLP1.
    compileproject: fn(optimize, debug: int, source: array of byte, path: string, files: array of (string, array of byte)):
        (int, array of byte, array of byte, string, int, int, int, int, string, string);

    # EN: Exact AS3 output format (not an API compatibility profile).
    # RU: Точный формат результата AS3 (не профиль совместимости API).
    Fws: con 0;
    Cws: con 1;
    Zws: con 2;

    # EN: Test SWF9..17 FWS/CWS or optional SWF13..17 ZWS without I/O.
    # RU: Проверить FWS/CWS SWF9..17 или необязательный ZWS SWF13..17 без I/O.
    targetavailable: fn(swfversion, encoding: int): int;

    # EN: Same copied output and diagnostics as compileproject, but no version
    # promotion. Invalid or unavailable targets fail before namespace reads.
    # RU: Те же копии и диагностика compileproject, но без повышения версии.
    # Неверная или недоступная цель отвергается до чтения namespace.
    compileprojecttarget: fn(optimize, debug, swfversion, encoding: int, source: array of byte,
        path: string, files: array of (string, array of byte)):
        (int, array of byte, array of byte, string, int, int, int, int, string, string);

    MaxScenePlan: con 32*1024*1024; # Counted bytes of a prepared SWLP1 plan.
    SceneFws, SceneCws, SceneBounds, SceneDebug, SceneImage: con iota; # FWS, CWS, path bounds or FWS with optional SWD.

    # EN: Copy plan before linking a movie or reading control-point bounds.
    # SceneBounds accepts MLQCZ with a ';' terminator and returns four decimal
    # coordinates in pixels separated by spaces. Return nil and a diagnostic on
    # errors. No file I/O. Only the caller waits.
    # RU: Скопировать plan перед сборкой фильма или измерением рамки контура.
    # SceneBounds принимает MLQCZ с ';' и возвращает четыре координаты
    # в пикселях через пробел. При ошибке вернуть nil и текст. Ввода-вывода
    # нет, ждёт только вызывающий поток.
    # EN/RU: SceneImage returns format|width|height / тип и размеры из декодера.
    scene: fn(plan: array of byte, mode: int): (array of byte, string);
};
