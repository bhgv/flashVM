# Copyright (c) 2026 bhgv
# EN: Transfer one graph with an explicit table of independently leased slots.
# RU: Передать граф с явной таблицей независимо арендуемых слотов.

Structurehead: con 2; # Tag and attachment count.
Structureword: con 4; # Big-endian size before each complete record.


# EN: Extract one counted record with no copy. Return its span and next offset.
# RU: Извлечь запись с длиной без копии. Вернуть участок и следующее смещение.
record(frame: array of byte, offset: int): (array of byte, int)
{
    if (len frame-offset <= Structureword) {
        raise "short structured named record";
    }
    size := 0;
    for (i := 0; i < Structureword; ++i) {
        size = (size << 8) | int frame[offset++];
    }
    if (size < 1 || size > len frame-offset) {
        raise "invalid structured named extent";
    }
    return (frame[offset:offset+size], offset+size);
}


# EN: Validate a nonempty attachment selector and return its typed keys.
# RU: Проверить непустой путь ссылки и вернуть типизированные ключи.
structkeys(frame: array of byte): array of ref Tablekey
{
    if (len frame <= Token+1 || int frame[Token+1] != 0) {
        raise "structured selector must have typed keys";
    }
    for (i := 1; i < Token+1; ++i) {
        if (frame[i] != byte 0) {
            raise "structured selector must not carry a cell token";
        }
    }
    keys := refkeys(frame, 1);
    for (i = 0; i < len keys; ++i) {
        if (keys[i].kind != NumericKey && keys[i].kind != TextKey) {
            raise "invalid structured selector kind";
        }
    }
    return keys;
}


# EN: Decode the checked envelope and attach each live slot before the next recv.
# RU: Декодировать оболочку и привязать каждый живой слот до следующего recv.
decodestructure(frame: array of byte): ref Message
{
    if (len frame <= Structurehead || len frame > Maxtyped) {
        raise "short structured named frame";
    }
    count := int frame[1];
    if (count < 1 || count > Maxvector) {
        raise "invalid structured attachment count";
    }
    (bytes, offset) := record(frame, Structurehead);
    if (int bytes[0] != Snapshot) {
        raise "missing structured snapshot";
    }
    v := codec();
    snapshot := v->decode(bytes);
    items := array[count] of ref Attachment;
    paths := array[count] of array of ref Tablekey;
    refs := array[count] of array of byte;
    for (i := 0; i < count; ++i) {
        path: array of byte;
        (path, offset) = record(frame, offset);
        keys := structkeys(path);
        (bytes, offset) = record(frame, offset);
        if (int bytes[0] != Cellref && int bytes[0] != Moduleref) {
            raise "invalid structured reference kind";
        }
        paths[i] = keys;
        refs[i] = bytes;
    }
    if (offset != len frame) {
        raise "trailing structured data";
    }
    for (i = 0; i < count; ++i) {
        bytes = refs[i];
        if (int bytes[0] == Cellref) {
            items[i] = ref Attachment.Shared(paths[i], adopt(bytes));
        } else {
            modrefs := refcodec();
            items[i] = ref Attachment.Modref(paths[i], modrefs->adopt(bytes));
        }
    }
    return ref Message.Structure(snapshot, items);
}


# EN: Copy bytes after its UInt32BE length at offset. Return the next offset.
# RU: Скопировать bytes после её длины UInt32BE со смещения offset. Вернуть следующее смещение.
putrecord(frame: array of byte, offset: int, bytes: array of byte): int
{
    size := len bytes;
    for (i := Structureword; i > 0; --i) {
        frame[offset+i-1] = byte size;
        size >>= 8;
    }
    offset += Structureword;
    frame[offset:] = bytes;
    return offset+len bytes;
}


# EN: Encode a portable FVMG snapshot and exact references into one rendezvous.
# RU: Закодировать переносимый снимок FVMG и точные ссылки для одной встречи.
encodestructure(snapshot: ref Styxvalue->Value, items: array of ref Attachment): array of byte
{
    count := len items;
    if (count < 1 || count > Maxvector) {
        raise "invalid structured attachment count";
    }
    v := codec();
    graph := v->encode(snapshot);
    if (int graph[0] != Snapshot) {
        raise "structured message requires a graph snapshot";
    }
    base := array[Token+1] of {0 => byte Cellref, * => byte 0};
    paths := array[count] of array of byte;
    frames := array[count] of array of byte;
    total := Structurehead+Structureword+len graph;
    for (i := 0; i < count; ++i) {
        item := items[i];
        if (item == nil) {
            raise "missing structured attachment";
        }
        path := pathframe(base, item.keys);
        structkeys(path);
        frame: array of byte;
        pick slot := item {
        Shared =>
            if (slot.cell == nil) {
                raise "missing structured cell lease";
            }
            frame = slot.cell.payload();
        Modref =>
            if (slot.reference == nil) {
                raise "missing structured module reference";
            }
            modrefs := refcodec();
            Cell: import modrefs;
            frame = slot.reference.payload();
        }
        total += 2*Structureword+len path+len frame;
        if (total > Maxtyped) {
            raise "structured message exceeds frame limit";
        }
        paths[i] = path;
        frames[i] = frame;
    }
    result := array[total] of byte;
    result[0] = byte Structured;
    result[1] = byte count;
    offset := putrecord(result, Structurehead, graph);
    for (i = 0; i < count; ++i) {
        offset = putrecord(result, offset, paths[i]);
        offset = putrecord(result, offset, frames[i]);
    }
    return result;
}
