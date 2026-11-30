# Copyright (c) 2026 bhgv
# EN: Frame values and transfer named cell leases across typed byte channels.
# RU: Обрамить значения и передать аренды ячеек через типизированные байтовые каналы.

Ticketreserve: con 12; # Named control operation for a new transfer.
Tickettake: con 13; # Consume a ticket and own its leases on the fd.
Ticketdrop: con 14; # Retire a known unread ticket.
Carriertag: con 17; # One-shot token in a standard S-record.
Carriertoken: con 24; # Entropy plus serial in the issuer's namespace.
Carriermax: con 8192; # Maximum typed carrier frame bytes.


# EN/RU: See styxnamed.m. / См. styxnamed.m.
packrecord(message: ref RecordMessage): array of byte
{
    wire := recordframe(message);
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
    return readcarrier(wire, 1);
}


# EN: Read a complete carrier record and select the caller's typed representation.
# RU: Прочитать полную запись носителя в типизированном представлении вызывающего.
readcarrier(wire: array of byte, standard: int): ref RecordMessage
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
        return projectrecord(record, MixedRecords, standard);
    }
    token := record.data().bytes();
    if (len token != Carriertoken) {
        raise "carrier token has invalid length";
    }
    lease := control();
    submit(lease, Tickettake, token);
    claimed := srecord(readframe(lease, Carriermax));
    result := projectrecord(claimed, MixedRecords, standard);
    if (claimed.tagId == big RecordSequence) {
        claimed.lease = lease;
    }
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
    pick value := readcarrier(frame, 0) {
    Typed =>
        return value.message;
    * =>
        raise "carrier record does not hold a Styxnamed message";
    }
}
