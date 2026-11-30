# Copyright (c) 2026 bhgv
# EN: Frame values and transfer named cell leases across typed byte channels.
# RU: Обрамить значения и передать аренды ячеек через типизированные байтовые каналы.

Ticketreserve: con 12; # Named control operation for a new transfer.
Tickettake: con 13; # Consume a ticket and own its leases on the fd.
Ticketdrop: con 14; # Retire a known unread ticket.
Carriertag: con 17; # One-shot token in a standard S-record.
Carriertoken: con 24; # Entropy plus serial in the issuer's namespace.
Carriermax: con 8192; # Maximum typed carrier frame bytes.


# EN: Encode one value or use its existing frame while preserving the schema.
# RU: Кодировать значение либо его готовый кадр с сохранением схемы.
carrierframe(message: ref RecordMessage): array of byte
{
    if (message == nil) {
        raise "missing carrier message";
    }
    codec := recordcodec();
    pick item := message {
    Framed =>
        return item.record.bytes();
    Bytes =>
        tag := big ByteData;
        if (item.data.origin != nil) {
            tag = item.data.origin.tagId;
        }
        return codec->srecordpack(tag, item.data.body);
    Typed =>
        legacy := packlegacy(item.message);
        if (legacy[0] == byte Vector || legacy[0] == byte Structured) {
            return codec->srecordcontainer(legacy, 1);
        }
        return codec->srecordpack(big int legacy[0], legacy[1:]);
    }
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
packrecord(message: ref RecordMessage): array of byte
{
    wire := carrierframe(message);
    if (len wire > Carriermax) {
        raise "carrier record exceeds limit";
    }
    codec := recordcodec();
    case codec->srecordclass(wire) {
    1 =>
        return wire;
    2 =>
        fd := control();
        submit(fd, Ticketreserve, wire);
        token := readframe(fd, Carriertoken);
        if (len token != Carriertoken) {
            raise "carrier token has invalid length";
        }
        return codec->srecordpack(big Carriertag, token);
    }
    raise "invalid carrier record";
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
unpackrecord(wire: array of byte): ref RecordMessage
{
    if (len wire > Carriermax) {
        raise "carrier record exceeds limit";
    }
    record := srecord(wire);
    if (record.tagId != big Carriertag) {
        codec := recordcodec();
        if (codec->srecordclass(wire) != 1) {
            raise "named carrier leases require a ticket";
        }
        return projectrecord(record, MixedRecords | Nestedslots);
    }
    token := record.data().bytes();
    if (len token != Carriertoken) {
        raise "carrier token has invalid length";
    }
    lease := control();
    submit(lease, Tickettake, token);
    result := projectrecord(srecord(readframe(lease, Carriermax)), MixedRecords | Nestedslots);
    lease = nil;
    return result;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
dropcarrier(wire: array of byte)
{
    record := srecord(wire);
    if (record.tagId == big Carriertag) {
        token := record.data().bytes();
        if (len token != Carriertoken) {
            raise "carrier token has invalid length";
        }
        submit(control(), Ticketdrop, token);
    }
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
pack(message: ref Message): array of byte
{
    return packrecord(ref RecordMessage.Typed(message));
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
unpack(frame: array of byte): ref Message
{
    pick value := unpackrecord(frame) {
    Typed =>
        return value.message;
    * =>
        raise "carrier record does not hold a Styxnamed message";
    }
}
