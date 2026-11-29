# Copyright (c) 2026 bhgv
# EN: Encode and decode named Cell paths across the Limbo and C wire boundary.
# RU: Кодировать и декодировать пути Cell на границе протокола Limbo и C.

Indexkey, Namekey, Legacykey: con iota; # STYXRPC_CELL_PATH_INDEX, NAME, LEGACY.
Pathkeys: con 32; # Maximum path depth, including the terminal key.
Keymax: con 65535; # Largest counted string key.


# EN: Validate frame. If decode is set, return the keys expressed as Limbo data.
# Otherwise return nil and keep names opaque so raw paths can be forwarded.
# RU: Проверить frame. При decode вернуть ключи в представлении Limbo.
# Без decode вернуть nil и оставить имена непрозрачными для пересылки.
refkeys(frame: array of byte, decode: int): array of ref Tablekey
{
    if (len frame < Token+1 || len frame > Maxframe || int frame[0] != Cellref) {
        raise "invalid named cell descriptor";
    }
    if (len frame == Token+1) {
        return nil;
    }
    offset := Token+1;
    count := int frame[offset++];
    typed := count == 0;
    if (typed && offset < len frame) {
        count = int frame[offset++];
    }
    if (!count || count > Pathkeys) {
        raise "invalid named reference path count";
    }
    keys: array of ref Tablekey;
    if (decode) {
        keys = array[count] of ref Tablekey;
    }
    for (i := 0; i < count; ++i) {
        if (offset >= len frame) {
            raise "short named reference key";
        }
        kind := Legacykey;
        if (typed) {
            kind = int frame[offset++];
        }
        if (kind == Indexkey) {
            if (len frame-offset < 4) {
                raise "short named reference index";
            }
            index := big 0;
            for (j := 0; j < 4; ++j) {
                index = (index << 8) | big int frame[offset++];
            }
            if (index > Maxindex) {
                raise "invalid named reference index";
            }
            if (decode) {
                keys[i] = ref Tablekey(kind, nil, index);
            }
        } else {
            if ((kind != Namekey && kind != Legacykey) || len frame-offset < 2) {
                raise "invalid named reference key";
            }
            length := (int frame[offset] << 8) | int frame[offset+1];
            offset += 2;
            if (length > len frame-offset) {
                raise "invalid named reference key extent";
            }
            if (decode) {
                keys[i] = ref Tablekey(kind, pathname(frame[offset:offset+length]), big -1);
            }
            offset += length;
        }
    }
    if (offset != len frame) {
        raise "trailing named reference data";
    }
    return keys;
}


# EN: Encode keys with the token from frame. Typed records carry explicit key domains.
# RU: Закодировать ключи с жетоном frame. Типизированные записи различают типы ключей.
pathframe(frame: array of byte, keys: array of ref Tablekey): array of byte
{
    count := len keys;
    if (!count) {
        return frame[0:Token+1];
    }
    if (count > Pathkeys) {
        raise "invalid named reference path count";
    }
    encoded := array[count] of array of byte;
    total := Token+2;
    typed := 0;
    for (i := 0; i < count; ++i) {
        key := keys[i];
        typed |= key.kind != Legacykey;
        if (key.kind == Indexkey) {
            if (key.index < big 0 || key.index > Maxindex) {
                raise "invalid named reference index";
            }
            total += 4;
        } else {
            if (key.kind != Namekey && key.kind != Legacykey) {
                raise "invalid named reference key";
            }
            encoded[i] = array of byte key.name;
            length := len encoded[i];
            if (length > Keymax) {
                raise "named reference key is too large";
            }
            total += 2 + length;
        }
    }
    if (typed) {
        total += 1 + count;
    }
    if (total > Maxframe) {
        raise "named reference path is too large";
    }
    result := array[total] of byte;
    result[0:] = frame[0:Token+1];
    offset := Token+1;
    if (typed) {
        result[offset++] = byte 0;
    }
    result[offset++] = byte count;
    for (i = 0; i < count; ++i) {
        key := keys[i];
        if (typed) {
            result[offset++] = byte key.kind;
        }
        if (key.kind == Indexkey) {
            for (shift := 24; shift >= 0; shift -= 8) {
                result[offset++] = byte int (key.index >> shift);
            }
        } else {
            length := len encoded[i];
            result[offset++] = byte (length >> 8);
            result[offset++] = byte length;
            result[offset:] = encoded[i];
            offset += length;
        }
    }
    return result;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Cell.at(cell: self ref Cell, keys: array of string): ref Cell
{
    frame := cell.payload();
    prior := refkeys(frame, 1);
    if (!len keys || len keys > Pathkeys-len prior) {
        raise "invalid named reference path count";
    }
    combined := array[len prior + len keys] of ref Tablekey;
    combined[0:] = prior;
    for (i := 0; i < len keys; ++i) {
        combined[len prior+i] = ref Tablekey(Legacykey, keys[i], big -1);
    }
    return adopt(pathframe(frame, combined));
}
