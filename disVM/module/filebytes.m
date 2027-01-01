# Copyright (c) 2027 bhgv
# EN: Optional bounded byte operations on caller-owned snapshots. No file handles.
# RU: Операции над небольшими блоками байтов вызывающего кода без дескрипторов.
Filebytes: module
{
    PATH: con "$Filebytes"; # Native adapter / Нативный адаптер.
    Block: con 1536; # Input bytes, divisible by three / Байт на входе, кратно трём.

    # EN: Compare up to Block bytes. Return 1 for equality, 0 for mismatch, -1 on refusal.
    # RU: Сравнить до Block байт. Вернуть 1 при равенстве, 0 при различии и -1 при отказе.
    equal: fn(left, right: array of byte): int;

    # EN: Encode up to Block bytes into an exact caller slice. Return its length or -1 before writing.
    # RU: Кодировать до Block байт в срез точной длины. Вернуть его размер либо -1 до записи.
    encode64: fn(src, dst: array of byte): int;
    # EN: Match one expanded glob against a UTF-8 name; -1 selects the script fallback.
    # RU: Сопоставить одну раскрытую маску с UTF-8-именем; -1 — разбор в Limbo.
    matchName: fn(pattern, name: array of byte): int;
};
