# Copyright (c) 2026 bhgv
# EN: Inspect complete records in acceptance checks with exact descriptor fixtures.
# RU: Просматривать полные записи в проверках с точными дескрипторами.

include "unibus.m";


# EN: Frame a known fixture tag and body for a byte-for-byte assertion.
# RU: Собрать тег и тело тестового значения для побайтовой проверки.
wire_message(tagged: array of byte): ref RecordMessage
{
    codec := load Unibus Unibus->PATH;
    record := named->srecord(codec->srecordpack(big int tagged[0], tagged[1:]));
    return ref RecordMessage.Framed(record);
}


# EN: Extract a checked record for tests that compare exact byte descriptors or snapshots.
# RU: Извлечь проверенную запись для сравнения точных байтов дескриптора или снимка.
wire_body(packet: ref RecordMessage): array of byte
{
    SRecord, SRecordData: import named;
    pick result := packet {
    Framed =>
        body := result.record.data().bytes();
        tagged := array[1+len body] of byte;
        tagged[0] = byte int result.record.tagId;
        tagged[1:] = body;
        return tagged;
    }
    raise "expected complete S-record";
}


# EN: Require a decoded graph or vector from the ordinary typed receive.
# RU: Проверить, что обычный типизированный приём выдал граф или вектор.
typed_message(packet: ref RecordMessage): ref Message
{
    pick result := packet {
    Typed =>
        return result.message;
    }
    raise "expected decoded graph or vector";
}
