# Copyright (c) 2026 bhgv
# EN: Named S-record port and byte inspection using the shared native codec.
# RU: Порт S-записей и просмотр байтов через общий нативный кодек.

Openrecord: con 11; # Unified enrollment; slot byte, then absolute path.
Recordinfo: con 22; # Five native UInt32 metadata fields, CRC width and CRC5.


# EN: Get the context-local pure framing operations.
# RU: Получить операции обрамления текущего контекста.
recordcodec(): Unibus
{
    codec := load Unibus Unibus->PATH;
    if (codec == nil) {
        raise "native S-record codec unavailable";
    }
    return codec;
}


# EN: Copy counted bytes before exposing them across the view boundary.
# RU: Скопировать байты перед выдачей через границу представления.
copybytes(bytes: array of byte): array of byte
{
    copy := array[len bytes] of byte;
    copy[0:] = bytes;
    return copy;
}


# EN: Read an unsigned UInt32 field emitted by the native inspector.
# RU: Прочитать беззнаковое поле UInt32 нативной проверки.
recorduint(info: array of byte, from: int): big
{
    value := big 0;
    for (i := from; i < from+4; ++i) {
        value = value << 8 | big int info[i];
    }
    return value;
}


# EN: Create a view from the native inspector's output for the borrowed wire at offset.
# RU: Создать представление по проверенным метаданным и wire с offset.
recordview(wire: array of byte, offset: int, info: array of byte): ref SRecord
{
    if (len info != Recordinfo) {
        raise "invalid S-record metadata";
    }
    size := int recorduint(info, 0);
    return ref SRecord(copybytes(wire[offset:offset+size]), int recorduint(info, 4),
        int info[21], recorduint(info, 16), int info[20], recorduint(info, 12),
        int recorduint(info, 8), nil);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
srecord(wire: array of byte): ref SRecord
{
    codec := recordcodec();
    info := codec->srecordinfo(wire, 0);
    if (int recorduint(info, 0) != len wire) {
        raise "trailing bytes after S-record";
    }
    return recordview(wire, 0, info);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
recorddata(bytes: array of byte): ref SRecordData
{
    return ref SRecordData(copybytes(bytes), nil);
}


# EN: Return the number of complete frame bytes.
# RU: Вернуть число байтов полного кадра.
SRecord.length(record: self ref SRecord): int
{
    return len record.wire;
}


# EN: Read one zero-based unsigned wire byte with native bounds checking.
# RU: Прочитать беззнаковый байт кадра по индексу с проверкой границ.
SRecord.at(record: self ref SRecord, index: int): int
{
    return int record.wire[index];
}


# EN: Return a caller-owned snapshot of the complete frame for indexing.
# RU: Вернуть собственный снимок кадра для индексации.
SRecord.bytes(record: self ref SRecord): array of byte
{
    return copybytes(record.wire);
}


# EN: Resolve the static named-port tag bindings.
# RU: Разрешить статические привязки тегов именованного порта.
SRecord.typeName(record: self ref SRecord): string
{
    names := array[] of {"", "Graph", "IntRef", "Number", "String", "Boolean",
        "null", "undefined", "CellRef", "ModuleRef", "Vector", "Structure", "SRecordData", "SRecordSequence", "Vector", "Structure", "Path", "CarrierTicket", "Int32", "Byte", "Int64"};
    if (record.tagId >= big len names) {
        return "";
    }
    return names[int record.tagId];
}


# EN: Copy the body and retain this record for metadata inspection.
# RU: Скопировать тело и сохранить запись для просмотра метаданных.
SRecord.data(record: self ref SRecord): ref SRecordData
{
    return ref SRecordData(copybytes(record.wire[len record.wire-record.bodySize:]), record);
}


# EN: Return direct sequence members in wire order; opaque schemas have no children.
# RU: Вернуть непосредственные элементы последовательности; непрозрачные схемы без детей.
SRecord.nested(record: self ref SRecord): list of ref SRecord
{
    if (record.tagId < big RecordSequence || record.tagId > big RecordStructure) {
        return nil;
    }
    codec := recordcodec();
    items: list of ref SRecord;
    for (at := len record.wire-record.bodySize; at < len record.wire;) {
        child := recordview(record.wire, at, codec->srecordinfo(record.wire, at));
        child.lease = record.lease;
        items = child :: items;
        at += child.length();
    }
    result: list of ref SRecord;
    for (; items != nil; items = tl items) {
        result = hd items :: result;
    }
    return result;
}


# EN: Return the number of opaque body bytes.
# RU: Вернуть число непрозрачных байтов тела.
SRecordData.length(data: self ref SRecordData): int
{
    return len data.body;
}


# EN: Read one zero-based unsigned body byte.
# RU: Прочитать беззнаковый байт тела по индексу.
SRecordData.at(data: self ref SRecordData, index: int): int
{
    return int data.body[index];
}


# EN: Return a caller-owned snapshot of the body for indexing.
# RU: Вернуть собственный снимок тела для индексации.
SRecordData.bytes(data: self ref SRecordData): array of byte
{
    return copybytes(data.body);
}


# EN: Report the producing record's schema, or the standalone byte schema.
# RU: Вернуть схему исходной записи либо тип самостоятельных байтов.
SRecordData.typeName(data: self ref SRecordData): string
{
    if (data.origin == nil) {
        return "SRecordData";
    }
    return data.origin.typeName();
}


# EN: Inspect declared children if this body came from a record.
# RU: Просмотреть объявленные вложения, если тело пришло из записи.
SRecordData.nested(data: self ref SRecordData): list of ref SRecord
{
    if (data.origin == nil) {
        return nil;
    }
    return data.origin.nested();
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
openrecord(target: string, slots, mode: int): ref RecordPort
{
    if (slots < 0 || mode < MixedRecords || mode > ByteRecords) {
        raise "invalid S-record channel options";
    }
    if (!len target || target[0] != '/') {
        return privateport(target, slots, mode);
    }
    if (slots > Maxslots) {
        raise "invalid named channel capacity";
    }
    name := array of byte target;
    body := array[1+len name] of byte;
    body[0] = byte slots;
    body[1:] = name;
    fd := control();
    submit(fd, Openrecord, body);
    return ref RecordPort(fd, mode, "");
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
open(target: string): ref RecordPort
{
    return openrecord(target, 0, MixedRecords);
}


# EN: Dispatch by the explicit Limbo union and send one complete S-record.
# RU: Выбрать путь по варианту сообщения Limbo и отправить одну полную S-запись.
RecordPort.send(port: self ref RecordPort, message: ref RecordMessage, mode: int)
{
    submit(port.fd, Write, sendframe(message, mode));
    if (response(port.fd, Maxframe)) {
        raise "nonempty named channel write reply";
    }
}


# EN: Validate mode before consuming one complete record and projecting its view.
# RU: Проверить mode до чтения одной полной записи и выбора её представления.
RecordPort.recv(port: self ref RecordPort, mode: int): ref RecordMessage
{
    if (mode == DefaultRecords) {
        mode = port.mode;
    }
    if (mode < MixedRecords || mode > ByteRecords) {
        raise "invalid S-record receive mode";
    }
    submit(port.fd, Read, nil);
    record := srecord(readreply(port.fd, Maxrecord, port.token == ""));
    holdview(record, mode);
    return projectrecord(record, mode, 1);
}


# EN: Pin references in views that may be reused after the caller drops their sender.
# RU: Удержать ссылки в представлениях, которые переживут исходного отправителя.
holdview(record: ref SRecord, mode: int)
{
    if ((mode != MixedRecords || record.tagId == big RecordSequence) &&
        (record.tagId == big Cellref ||
         (record.tagId >= big RecordSequence && record.tagId <= big RecordStructure)) &&
        (len record.wire > Carriermax || recordcodec()->srecordclass(record.wire) != 1)) {
        lease := control();
        submit(lease, Holdrecord, record.wire);
        record.lease = lease;
    }
}


# EN: Interpret explicit byte views before framing; implicit mode follows the value's type.
# RU: Учесть выбранный режим байтов, а без флага выбрать упаковку по типу значения.
sendframe(message: ref RecordMessage, mode: int): array of byte
{
    if (mode == DefaultRecords || mode == MixedRecords) {
        return recordframe(message);
    }
    if (message != nil) {
        pick value := message {
        Framed =>
            if (mode == RawRecords) {
                return recordframe(message);
            }
        Bytes =>
            if (mode == ByteRecords) {
                return recordframe(message);
            }
            if (mode == RawRecords && value.data != nil && value.data.origin == nil) {
                return srecord(value.data.body).wire;
            }
        }
    }
    raise "invalid S-record send mode for value";
}


# EN: Decode a whole checked record in mode and prefer standard picks when requested.
# RU: Декодировать целую запись в mode с приоритетом стандартных вариантов по запросу.
projectrecord(record: ref SRecord, mode, standard: int): ref RecordMessage
{
    if (mode == RawRecords) {
        return ref RecordMessage.Framed(record);
    }
    if (mode == ByteRecords || record.tagId == big ByteData) {
        return ref RecordMessage.Bytes(record.data());
    }
    if (standard) {
        value := standardrecord(record);
        if (value != nil) {
            return value;
        }
    }
    if (record.tagId == big RecordVector || record.tagId == big RecordStructure) {
        codec := recordcodec();
        return ref RecordMessage.Typed(decode_message(codec->srecordcontainer(record.wire, 0)));
    }
    if (record.tagId < big Snapshot || record.tagId > big Structured) {
        return ref RecordMessage.Framed(record);
    }
    frame := array[1+record.bodySize] of byte;
    frame[0] = byte int record.tagId;
    frame[1:] = record.wire[len record.wire-record.bodySize:];
    return ref RecordMessage.Typed(decode_message(frame));
}


# EN: Drop this owned enrollment; repeat close is harmless.
# RU: Освободить участие; повторное закрытие безопасно.
RecordPort.close(port: self ref RecordPort)
{
    fd := port.fd;
    port.fd = nil;
    if (fd != nil && port.token != "") {
        {
            submit(fd, Leaveprivate, nil);
        } exception {
            "*" =>
                # The file reference is already dropped, including on disconnect.
                # Ссылка на файл снята и при разрыве соединения.
                return;
        }
    }
}
