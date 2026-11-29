# Copyright (c) 2026 bhgv
# EN: Whole-value codecs shared by paired reference clients and field owners.
# RU: Кодеки целых значений для клиентов парных ссылок и владельцев полей.

Bigbytes: con 8; # Width of the signed network-order integer.
Textheader: con 3; # Tag and UInt16BE payload length.
Textlimit: con 1024; # Maximum UTF-8 bytes in a native string field.
Textbytes: con Textheader+Textlimit; # Advertised file extent and read capacity.
Texttag: con 4; # Counted text.
Niltag: con 6; # Nil string.


# EN: Read a full signed Int64BE word from the borrowed buffer.
# RU: Прочитать целое знаковое слово Int64BE из заимствованного буфера.
bigword(bytes: array of byte): big
{
    value := big bytes[0];
    if (value >= big 128) {
        value -= big 256;
    }
    for (i := 1; i < Bigbytes; ++i) {
        value = (value << 8) | big bytes[i];
    }
    return value;
}


# EN: Store one signed Int64BE word into exactly eight writable bytes.
# RU: Записать знаковое слово Int64BE ровно в восемь доступных байтов.
putbig(bytes: array of byte, value: big)
{
    for (i := Bigbytes-1; i >= 0; --i) {
        bytes[i] = byte int value;
        value >>= 8;
    }
}


# EN: Decode a counted string only if the length and UTF-8 both round-trip.
# RU: Декодировать строку, только если длина и UTF-8 восстанавливаются без изменений.
textword(bytes: array of byte): (int, string)
{
    if (len bytes < Textheader || len bytes > Textbytes) {
        return (0, nil);
    }
    size := (int bytes[1] << 8) | int bytes[2];
    if (size != len bytes-Textheader) {
        return (0, nil);
    }
    if (int bytes[0] == Niltag && !size) {
        return (1, nil);
    }
    if (int bytes[0] != Texttag) {
        return (0, nil);
    }
    value := string bytes[Textheader:];
    back := array of byte value;
    if (len back != size) {
        return (0, nil);
    }
    for (i := 0; i < size; ++i) {
        if (back[i] != bytes[Textheader+i]) {
            return (0, nil);
        }
    }
    return (1, value);
}


# EN: Write a counted UTF-8 value into bytes. Zero refuses an oversized value.
# RU: Записать значение UTF-8 с длиной. Ноль означает отказ при превышении размера.
puttext(bytes: array of byte, value: string): int
{
    payload := array of byte value;
    if (len payload > Textlimit || len bytes < Textheader+len payload) {
        return 0;
    }
    tag := Texttag;
    if (value == nil) {
        tag = Niltag;
    }
    bytes[0] = byte tag;
    bytes[1] = byte (len payload >> 8);
    bytes[2] = byte len payload;
    bytes[Textheader:] = payload;
    return Textheader+len payload;
}
