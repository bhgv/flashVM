# Copyright (c) 2026 bhgv
# EN: Map visible toolbar ordinals and popup rows to copied command values.
# RU: Преобразование позиций тулбара и строк меню в значения команд.
implement Idetools;
include "idetools.m";


# EN: Return the caption for one-based toolbar index, or empty outside bounds.
# RU: Вернуть подпись позиции index от единицы, пустую за пределами тулбара.
name(index: int): string
{
    names := array[] of {"Files", "Save", "Edit", "Build", "Debug", "Help", "Search", "Find", "Undo", "Redo", "View"};
    if (index < 1 || index > len names) {
        return "";
    }
    return names[index - 1];
}


# EN: Map one-based toolbar index to its application action, or zero.
# RU: Преобразовать позицию index от единицы в команду приложения либо ноль.
action(index: int): int
{
    actions := array[] of {Files, 2, Edit, Build, Debug, 6, Search, Find, Undo, Redo, Windows};
    if (index < 1 || index > len actions) {
        return 0;
    }
    return actions[index - 1];
}


# EN: Tell whether action value owns a popup.
# RU: Определить, открывает ли команда value меню.
palette(value: int): int
{
    return value == Build || value == Debug || value == Files || value == Edit || value == Search || value == Windows;
}


# EN: Return a fresh array of row labels for palette value, empty for direct actions.
# RU: Вернуть новый массив подписей меню value, пустой для прямых команд.
rows(value: int): array of string
{
    if (value == Build) {
        return array[] of {"Build", "Error", "Log", "Term", "Compile", "Test", "Use Limbo"};
    }
    if (value == Debug) {
        return array[] of {"Panels", "Flash", "Dis", "Pause", "Cont.", "Step", "Next", "Break", "Clear", "Detach",
            "Profile", "Watch", "StyxRPC", "Step out", "Dis op", "Dis over", "Debug", "SWF display"};
    }
    if (value == Files) {
        return array[] of {"Open", "Limbo", "AS1", "AS2", "AS3", "SVG", "Save", "SaveAs", "Undo", "Redo", "R1", "R2", "R3", "R4", "Close", "Quit"};
    }
    if (value == Edit) {
        return array[] of {"Undo", "Redo", "Copy", "Cut", "Paste"};
    }
    if (value == Search) {
        return array[] of {"Find", "Repl."};
    }
    if (value == Windows) {
        return array[] of {"All", "Max/N", "MDI", "SDI", "Close"};
    }
    return array[0] of string;
}


# EN: Resolve zero-based row of palette value to an app command. Return zero
# for an invalid row or palette. No command runs here.
# RU: Сопоставить строку row от нуля меню value с командой приложения.
# Для неверной строки или меню вернуть ноль. Команда здесь не исполняется.
command(value, row: int): int
{
    commands: array of int;
    if (value == Build) {
        commands = array[] of {Build, BuildDiagnostic, BuildLog, BuildTerminal, CompileBuffer, RunBuffer, UseLimbo};
    } else if (value == Debug) {
        commands = array[] of {Debug, DebugFlash, DebugDis, DebugPause, DebugContinue,
            DebugStep, DebugNext, DebugBreak, DebugClear, DebugDetach, DebugProfile, DebugWatch, DebugTransport,
            DebugFinish, DebugDisOpIn, DebugDisOpOver, DebugBuffer, DebugDisDisplay};
    } else if (value == Files) {
        commands = array[] of {1, NewLimbo, NewAS1, NewAS2, NewAS3, 17, 2, SaveAs, Undo, Redo, Recent, Recent + 1, Recent + 2, Recent + 3, 8, 7};
    } else if (value == Edit) {
        commands = array[] of {Undo, Redo, 14, 15, 16};
    } else if (value == Search) {
        commands = array[] of {Find, Replace};
    } else if (value == Windows) {
        commands = array[] of {10, 11, 18, 19, 8};
    }
    if (row < 0 || row >= len commands) {
        return 0;
    }
    return commands[row];
}


# EN: Find the stable MovieClip identity for toolbar index, or zero.
# RU: Найти стабильный ID MovieClip для позиции index либо вернуть ноль.
identity(index: int): int
{
    identities := array[] of {64, 42, 65, 43, 45, 46, 66, 69, 67, 68, 70};
    if (index < 1 || index > len identities) {
        return 0;
    }
    return identities[index - 1];
}


# EN: Find the one-based toolbar index for action value, or zero.
# RU: Найти позицию от единицы для команды value либо вернуть ноль.
index(value: int): int
{
    for (ordinal := 1; ordinal <= Count; ordinal++) {
        if (action(ordinal) == value) {
            return ordinal;
        }
    }
    return 0;
}
