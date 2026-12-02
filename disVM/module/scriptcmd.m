# Copyright (c) 2026 bhgv
# EN: Private shell entry signature of a compiler-generated .bs module.
# RU: Внутренняя сигнатура точки входа скомпилированного модуля .bs.
Scriptcmd: module
{
    # EN: Run with the shell's descriptors. argv includes the command spelling
    # at index zero once copied to ARGS. Errors propagate as normal Limbo throws.
    # RU: Выполнить с дескрипторами shell. Имя команды становится ARGS[0].
    # Ошибки передаются штатным механизмом исключений Limbo.
    __limbo_script_entry: fn(argv: list of string);
};
