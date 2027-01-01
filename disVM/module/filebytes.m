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
    # EN: Validate a caller-owned UTF-8 snapshot without constructing a string.
    # Return 1 for valid UTF-8, 0 for malformed bytes and -1 on guard refusal.
    # RU: Проверить снимок без построения строки. Вернуть 1 для верного UTF-8,
    # 0 при ошибке кодировки, -1 при отказе доступа к памяти.
    utf8: fn(src: array of byte): int;

    Rows: con 256; # Byte-sized permutation / Индексы по одному байту.
    KeyBytes: con Rows*1024; # Sort scratch bound / Память ключей сортировки.

    # EN: Rank group byte + primary + TAB + secondary + LF records. Return
    # dst length or -1 without changes. Only the primary key can descend.
    # RU: Сортировать записи «байт группы, ключ, TAB, второй ключ, LF».
    # Вернуть длину dst либо -1 без изменений. Убывание только первого ключа.
    order: fn(src: array of byte, reverse: int, dst: array of byte): int;

    # EN: Match one expanded glob against a UTF-8 name; -1 selects the script fallback.
    # RU: Сопоставить одну раскрытую маску с UTF-8-именем; -1 — разбор в Limbo.
    matchName: fn(pattern, name: array of byte): int;
};
