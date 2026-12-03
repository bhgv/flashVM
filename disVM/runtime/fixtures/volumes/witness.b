# Copyright (c) 2026 bhgv
# EN: Independent guest bytecode fixture stored inside mounted volumes.
# RU: Отдельный модуль для проверки загрузки из смонтированных томов.
implement Witness;
include "witness.m";


# EN: Return a constant without retaining any argument.
# RU: Вернуть константу без сохранения аргументов.
value(): int
{
    return 37;
}
