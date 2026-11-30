# Copyright (c) 2026 bhgv
# EN: Frame values and transfer named cell leases across typed byte channels.
# RU: Обрамить значения и передать аренды ячеек через типизированные байтовые каналы.

Ticketreserve: con 12; # Named control operation for a new transfer.
Tickettake: con 13; # Consume a ticket and own its leases on the fd.
Ticketdrop: con 14; # Retire a known unread ticket.
Carriertag: con 17; # One-shot token in a standard S-record.
Carriertoken: con 24; # Entropy plus serial in the issuer's namespace.
Carriermax: con 8192; # Maximum typed carrier frame bytes.


# EN: Publish a ticket only when the wire frame carries live references.
# RU: Выпустить жетон только для кадра с живыми ссылками.
carrierframe(wire: array of byte): array of byte
{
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


# EN: Decode one carrier frame, claiming a ticket and retaining its views.
# RU: Разобрать кадр носителя, погасить жетон и удержать представления.
readcarrier(wire: array of byte, mode: int): ref RecordMessage
{
    if (len wire > Carriermax) {
        raise "carrier record exceeds limit";
    }
    record := srecord(wire);
    if (record.tagId != big Carriertag) {
        if (recordcodec()->srecordclass(wire) != 1) {
            raise "named carrier leases require a ticket";
        }
        return projectrecord(record, mode, 1);
    }
    token := record.data().bytes();
    if (len token != Carriertoken) {
        raise "carrier token has invalid length";
    }
    lease := control();
    submit(lease, Tickettake, token);
    claimed := srecord(readframe(lease, Carriermax));
    claimed.lease = lease;
    return projectrecord(claimed, mode, 1);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
send(channel: chan of array of byte, message: ref RecordMessage, mode: int)
{
    wire := carrierframe(sendframe(message, mode));
    {
        channel <-= wire;
    } exception reason {
        "*" =>
            dropcarrier(wire);
            raise reason;
    }
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
recv(channel: chan of array of byte, mode: int): ref RecordMessage
{
    if (mode == DefaultRecords) {
        mode = MixedRecords;
    }
    if (mode < MixedRecords || mode > ByteRecords) {
        raise "invalid S-record receive mode";
    }
    return readcarrier(<-channel, mode);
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
pack(message: ref RecordMessage, mode: int): ref RecordMessage
{
    if (mode == DefaultRecords) {
        mode = RawRecords;
    }
    if (mode != RawRecords && mode != ByteRecords) {
        raise "invalid S-record pack mode";
    }
    record := srecord(recordframe(message));
    holdview(record, mode);
    return projectrecord(record, mode, 1);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
unpack(message: ref RecordMessage): ref RecordMessage
{
    if (message == nil) {
        raise "missing S-record to unpack";
    }
    pick value := message {
    Framed =>
        if (value.record.tagId == big Carriertag) {
            return readcarrier(value.record.wire, MixedRecords);
        }
        return projectrecord(value.record, MixedRecords, 1);
    Bytes =>
        if (value.data.origin == nil) {
            return readcarrier(value.data.body, MixedRecords);
        }
        return projectrecord(value.data.origin, MixedRecords, 1);
    }
    raise "unpack requires an S-record or its body";
}
