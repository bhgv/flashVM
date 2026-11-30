# Copyright (c) 2026 bhgv
# EN: Independent Python encoding and validation for UniBus examples and wire oracles.
# RU: Независимое кодирование и проверка UniBus для примеров и тестов формата.
from functools import lru_cache


# EN: Encode an exact signed magnitude using the final-byte marker.
# RU: Кодировать точную величину со знаком и признаком последнего байта.
def integer(value):
    magnitude = abs(value)
    groups = []
    while magnitude > 63:
        groups.append(magnitude % 128)
        magnitude //= 128
    groups.append(magnitude | (64 if value < 0 else 0))
    groups.reverse()
    groups[-1] |= 128
    return bytes(groups)


# EN: Read one canonical unsigned tag and the next offset from bounded data.
# RU: Прочитать канонический беззнаковый тег и следующее смещение.
def read_tag(data, at=0):
    start = at
    first = data[at]
    if first & 64:
        raise ValueError("negative S-record tag")
    value = first & 63
    while not data[at] & 128:
        at += 1
        value = value * 128 + (data[at] & 127)
        if value > 0xffffffff:
            raise ValueError("S-record tag exceeds UInt32")
    end = at + 1
    if data[start:end] != integer(value):
        raise ValueError("noncanonical S-record tag")
    return value, end


# EN: Build the CRC5 and unsigned big-endian L prefix for the caller's length.
# RU: Построить префикс с CRC5 и беззнаковой длиной L от старшего байта.
def prefix(length):
    body = length.to_bytes(max(1, (length.bit_length() + 7) // 8), "big")
    width = len(body) - 1
    crc = 31
    for bit in format(width, "03b") + "".join(format(byte, "08b") for byte in body):
        carry = ((crc >> 4) ^ int(bit)) & 1
        crc = ((crc * 2) % 32) ^ (5 * carry)
    return bytes([((crc ^ 31) << 3) | width]) + body


# EN: Recover L after checking the borrowed prefix and its exact minimal encoding.
# RU: Получить L после проверки префикса и его точного минимального представления.
def read_prefix(data, at=0):
    end = at + 2 + (data[at] & 7)
    if end > len(data):
        raise ValueError("truncated S-record length")
    length = int.from_bytes(data[at + 1:end], "big")
    if prefix(length) != data[at:end]:
        raise ValueError("invalid S-record length prefix")
    return length, end


# EN: Select the fixed CRC width from the encoded tag and payload size.
# RU: Выбрать фиксированную ширину CRC по размеру тега и тела.
def crc_width(size):
    return 1 if size <= 30 else 2 if size <= 4093 else 4


# EN: Independently generate the byte transition table for one polynomial.
# RU: Независимо построить таблицу переходов на байт для одного полинома.
@lru_cache(maxsize=3)
def crc_table(width):
    if width == 4:
        values = list(range(256))
        for _ in range(8):
            values = [(value >> 1) ^ (0x82f63b78 if value & 1 else 0) for value in values]
    else:
        shift = width * 8 - 8
        polynomial = 0x1d if width == 1 else 0x1021
        top = 1 << (shift + 7)
        mask = 2 * top - 1
        values = [byte << shift for byte in range(256)]
        for _ in range(8):
            values = [((2 * value) & mask) ^ (polynomial if value & top else 0)
                      for value in values]
    return values


# EN: Compute the full-width record CRC for the selected standardized variant.
# RU: Вычислить полную CRC записи выбранной стандартной разновидности.
def checksum(body, width):
    mask = (1 << (width * 8)) - 1
    crc = mask
    table = crc_table(width)
    if width == 4:
        for byte in body:
            crc = (crc >> 8) ^ table[(crc ^ byte) & 255]
    else:
        shift = width * 8 - 8
        for byte in body:
            crc = ((crc << 8) & mask) ^ table[(crc >> shift) ^ byte]
    return (crc ^ (0 if width == 2 else mask)).to_bytes(width, "big")


# EN: Frame encoded tag and payload. Also useful for deliberate bad-tag test fixtures.
# RU: Обрамить кодированный тег и тело, в том числе заведомо неверные теги тестов.
def encode_body(body):
    width = crc_width(len(body))
    return prefix(width + len(body)) + checksum(body, width) + body


# EN: Return one owned canonical frame for tag and payload.
# RU: Вернуть один собственный канонический кадр тега и тела.
def frame(tag, payload):
    return encode_body(integer(tag) + payload)


# EN: Validate and decode one frame, leaving trailing bytes for the caller.
# RU: Проверить и разобрать один кадр, оставив последующие байты вызывающему.
def read_frame(data, at=0):
    length, body = read_prefix(data, at)
    end = body + length
    width = 1 if length <= 31 else 2 if length <= 4095 else 4
    if end > len(data) or length <= width or crc_width(length - width) != width:
        raise ValueError("invalid S-record extent")
    if checksum(data[body + width:end], width) != data[body:body + width]:
        raise ValueError("invalid S-record CRC")
    tag, payload = read_tag(data[:end], body + width)
    return tag, data[payload:end], end
