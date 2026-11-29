# Copyright (c) 2026 bhgv
# EN: Validate exact access metadata against the own slots of a portable Table.
# RU: Проверить метаданные доступа относительно собственных слотов переносимого Table.


# EN: Compare counted key bytes before accepting a UTF-8 round trip.
# RU: Сравнить байты ключа с длиной после преобразования UTF-8 туда и обратно.
samebytes(left, right: array of byte): int
{
    if (len left != len right) {
        return 0;
    }
    for (i := 0; i < len left; ++i) {
        if (left[i] != right[i]) {
            return 0;
        }
    }
    return 1;
}


# EN: Require existing own keys and at most one attribute record per spelling.
# RU: Потребовать существующие собственные ключи и одну запись атрибута на имя.
checkaccess(node: ref Node)
{
    if (!len node.access) {
        return;
    }
    if (node.kind != Tablekind) {
        raise "Table access metadata on another container";
    }
    for (i := 0; i < len node.access; ++i) {
        entry := node.access[i];
        mask := entry.flags;
        if (!mask || (mask & ~Accessflags) || ((mask & Readonly) && len entry.name)) {
            raise "invalid Table access mask";
        }
        for (j := 0; j < i; ++j) {
            if (node.access[j].name == entry.name) {
                raise "duplicate Table access key";
            }
        }
        if (mask & Constname) {
            for (j = 0; j < len node.fields && node.fields[j].name != entry.name; ++j) {}
            if (j == len node.fields) {
                raise "constant Table name has no own slot";
            }
        }
        if (mask & Constindex) {
            key := big entry.name;
            if (!len entry.name || key < big 0 || key >= Uintword || string key != entry.name) {
                raise "invalid constant Table index";
            }
            for (j = 0; j < len node.slots && node.slots[j].key != key; ++j) {}
            if (j == len node.slots) {
                raise "constant Table index has no own slot";
            }
        }
    }
}
