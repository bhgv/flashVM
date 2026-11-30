# Copyright (c) 2026 bhgv
# EN: Independent integer/CRC oracle and bounded pipe peer for the gateway example, not a production transport.
# RU: Независимый integer/CRC oracle и ограниченный pipe peer примера шлюза, не production транспорт.
# standalone-reviewed: authored fixture contracts; Python AST unchanged.
import os
import select
import time
from unibus_srecord import frame as record, integer, read_frame, read_prefix


# EN: Return the demo version1 tag0 assignment for outer client tags7/8 carrying example.9p.v1. This
# is one explicit fixture contract, not a dynamic tag allocator or a universal Unibus schema.
# RU: Вернуть demo version1 tag0 assignment outer client tags7/8 с example.9p.v1. Это один fixture
# contract, не dynamic tag allocator и не универсальная Unibus schema.
def bindings():
    name = b"example.9p.v1"
    return integer(1) + integer(2) + b"".join(integer(tag) + integer(1) + integer(len(name)) + name for tag in (7, 8))


# EN/RU: Own no process; borrow its stdin/stdout until callers join it, enforce one finite receive budget.
# Не владеть процессом; заимствовать stdin/stdout до join вызывающим, задавать конечный бюджет получения.
class Peer:


    # EN: Borrow running gateway process and its binary pipes until caller joins it. Own only
    # deadline state, initialized when receive starts. The same serial test owner must perform all
    # Peer I/O.
    # RU: Заимствовать running gateway process и binary pipes до join caller. Владеть только
    # deadline state, задаваемым в receive. Все Peer I/O выполняет один serial test owner.
    def __init__(self, process):
        self.process = process
        self.deadline = 0


    # EN: Read size bytes from borrowed stdout under the active monotonic deadline. Return owned
    # bytes or raise on timeout/EOF; pipe fragments do not imply records. Caller must first
    # establish the receive budget.
    # RU: Прочитать size bytes из stdout с active monotonic deadline. Вернуть bytes либо exception
    # при timeout/EOF; pipe fragments не равны records. Caller сначала задаёт receive budget.
    def exact(self, size):
        result = b""
        while len(result) < size:
            remaining = self.deadline - time.monotonic()
            if remaining <= 0 or not select.select([self.process.stdout], [], [], remaining)[0]:
                raise RuntimeError("gateway response timeout")
            chunk = os.read(self.process.stdout.fileno(), size - len(result))
            if not chunk:
                raise RuntimeError("gateway response EOF")
            result += chunk
        return result


    # EN: Read one checked frame with a bounded body and deadline.
    # RU: Прочитать один проверенный кадр с лимитом тела и временем ожидания.
    def recv(self):
        self.deadline = time.monotonic() + 10
        first = self.exact(1)
        prefix = first + self.exact(1 + (first[0] & 7))
        length, size = read_prefix(prefix)
        if not 1 < length <= 16384 + 4:
            raise RuntimeError("outer size quota")
        tag, payload, _ = read_frame(prefix[:size] + self.exact(length))
        return tag, payload


    # EN: Write borrowed data and flush the gateway stdin without closing it. Return None; blocking
    # pipe writes/errors follow Python semantics. No record boundaries, queue admission or delivery
    # acknowledgements are inferred here.
    # RU: Записать data и flush gateway stdin без close. Вернуть None; blocking pipe writes/errors
    # следуют Python semantics. Здесь нет вывода о record boundaries, queue admission и delivery
    # acknowledgement.
    def send(self, data):
        self.process.stdin.write(data)
        self.process.stdin.flush()


# EN: Decode exactly one complete nested frame from borrowed bytes.
# RU: Разобрать ровно один полный вложенный кадр из заимствованных байтов.
def unpack(data):
    tag, payload, end = read_frame(data)
    if end != len(data):
        raise RuntimeError("trailing data after nested record")
    return tag, payload
