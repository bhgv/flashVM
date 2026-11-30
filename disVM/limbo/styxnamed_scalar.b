# Copyright (c) 2026 bhgv
# EN: Encode and project standard scalar and reference variants on S-record ports.
# RU: Кодировать и выдавать стандартные скаляры и ссылки портов S-записей.


# EN: Write the low bytes of a signed integer in network order.
# RU: Записать младшие байты знакового целого в сетевом порядке.
integer_bytes(value: big, width: int): array of byte
{
    bytes := array[width] of byte;
    for (at := width; at > 0; --at) {
        bytes[at-1] = byte value;
        value >>= 8;
    }
    return bytes;
}


# EN: Read an already width-checked big-endian signed integer bit pattern.
# RU: Прочитать биты знакового целого проверенной ширины в сетевом порядке.
integer_value(bytes: array of byte): big
{
    value := big 0;
    for (i := 0; i < len bytes; ++i) {
        value = (value << 8) | big bytes[i];
    }
    return value;
}


# EN: Frame an empty null or undefined payload with its exact tag.
# RU: Обрамить пустое тело null или undefined с его точным тегом.
emptyrecord(framing: Unibus, tag, reserved: int): array of byte
{
    if (reserved != 0) {
        raise "invalid empty S-record";
    }
    return framing->srecordpack(big tag, array[0] of byte);
}


# EN: Serialize the original live slot descriptor without fetching its value.
# RU: Сериализовать исходный дескриптор живого слота без чтения значения.
referenceframe(target: ref Table): array of byte
{
    if (target == nil) {
        raise "missing reference target";
    }
    (selected, scalar) := projectionroute(target);
    if (scalar != nil) {
        return encodeone(ref Message.Modref(scalar));
    }
    if (selected.cell == nil) {
        raise "reference must select a live slot";
    }
    return pathframe(selected.cell.payload(), selected.keys);
}


# EN: Decode simple types without flattening their signed integer widths.
# RU: Декодировать простые типы с сохранением разрядности знаковых целых.
standardrecord(record: ref SRecord): ref RecordMessage
{
    tag := record.tagId;
    if (tag == big RecordByte || tag == big RecordInt || tag == big RecordBig) {
        body := record.data().body;
        if (tag == big RecordByte && len body == 1) {
            return ref RecordMessage.Byteval(body[0]);
        }
        if (tag == big RecordInt && len body == 4) {
            return ref RecordMessage.Intval(int integer_value(body));
        }
        if (tag == big RecordBig && len body == 8) {
            return ref RecordMessage.Bigval(integer_value(body));
        }
        raise "invalid integer S-record width";
    }
    if (tag <= big Intref || tag > big Moduleref) {
        return nil;
    }
    body := record.data().body;
    frame := array[1+len body] of byte;
    frame[0] = byte int tag;
    frame[1:] = body;
    if (tag == big Cellref) {
        cell := adopt(frame);
        view := cell.view();
        cell.close();
        return ref RecordMessage.Reference(view);
    }
    if (tag == big Moduleref) {
        return ref RecordMessage.Reference(project(decodeone(frame)));
    }
    v := codec();
    pick value := v->decode(frame) {
    Numeric =>
        return ref RecordMessage.Realval(value.value);
    Textual =>
        text := string value.bytes;
        if (stringbytes(value.bytes, array of byte text)) {
            return ref RecordMessage.Textval(text);
        }
        return ref RecordMessage.Typed(ref Message.Data(value));
    Logical =>
        return ref RecordMessage.Boolval(value.value);
    Nullval =>
        return ref RecordMessage.Nullval(0);
    Undefinedval =>
        return ref RecordMessage.Undefinedval(0);
    }
    raise "invalid scalar S-record";
}


# EN: Check that a native string round trip preserves the original counted bytes.
# RU: Проверить совпадение исходных байтов после преобразования в нативную строку.
stringbytes(left, right: array of byte): int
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

# EN: Encode one value or use its existing frame while preserving the schema.
# RU: Кодировать значение либо его готовый кадр с сохранением схемы.
recordframe(message: ref RecordMessage, profile: int): array of byte
{
    if (message == nil) {
        raise "missing carrier message";
    }
    framing := recordcodec();
    pick item := message {
    Framed =>
        return item.record.bytes();
    Bytes =>
        tag := big ByteData;
        if (item.data.origin != nil) {
            tag = item.data.origin.tagId;
        }
        return framing->srecordpack(tag, item.data.body);
    Reference =>
        frame := referenceframe(item.target);
        return framing->srecordpack(big int frame[0], frame[1:]);
    Byteval =>
        return framing->srecordpack(big RecordByte, array[] of {item.value});
    Intval =>
        return framing->srecordpack(big RecordInt, integer_bytes(big item.value, 4));
    Bigval =>
        return framing->srecordpack(big RecordBig, integer_bytes(item.value, 8));
    Realval =>
        v := codec();
        frame := v->encode(ref Value.Numeric(item.value));
        return framing->srecordpack(big Number, frame[1:]);
    Textval =>
        return framing->srecordpack(big Text, array of byte item.value);
    Boolval =>
        if (item.value != 0 && item.value != 1) {
            raise "invalid S-record Boolean";
        }
        return framing->srecordpack(big Boolean, array[] of {byte item.value});
    Nullval =>
        return emptyrecord(framing, Null, item.reserved);
    Undefinedval =>
        return emptyrecord(framing, Undefined, item.reserved);
    Typed =>
        legacy := packlegacy(item.message);
        if ((profile & Nestedslots) &&
            (legacy[0] == byte Vector || legacy[0] == byte Structured)) {
            return framing->srecordcontainer(legacy, 1);
        }
        return framing->srecordpack(big int legacy[0], legacy[1:]);
    }
}
