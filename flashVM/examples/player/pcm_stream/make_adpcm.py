#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Generate a whole-packet SWF ADPCM tutorial, using integer arithmetic only.
RU: Создать учебный SWF с целыми пакетами ADPCM только целочисленной арифметикой.

No executable encoder, SDK or checked-in SWF is needed.
Не нужны внешний кодировщик, SDK или сохранённый в Git SWF.
"""
import argparse
from pathlib import Path
import struct
from make_movie import tag

RATE = 22050  # EN: Source Hz; RU: исходная частота.
PACKET = 4096  # EN: Frames in a complete SWF ADPCM packet; RU: отсчёты целого пакета.
FRAMES = 8  # EN: Movie frames; RU: кадры фильма.
FPS = 5  # EN: Authored timeline rate; RU: частота таймлайна.
AMPLITUDE = 1800  # EN: Signed test-signal amplitude; RU: амплитуда тестового сигнала.
PERIOD = 50  # EN: Triangle-wave sample period; RU: период треугольного сигнала.
WIDTH_CODE = 2  # EN: Four-bit differential codes; RU: четырёхбитные коды разности.
INITIAL_INDEX = 32  # EN: Initial adaptive step index, fits six bits; RU: начальный индекс шага, шесть бит.
PACKET_BYTES = 2051  # EN: 2+16+6+4095*4 bits, byte padded; RU: длина пакета с дополнением.

# EN: Standard numerical IMA/SWF step magnitudes and four-bit index changes.
# RU: Стандартные численные шаги IMA/SWF и изменения индекса четырёхбитного кода.
STEPS = (
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28,
    31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
    130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494,
    544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
    2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630,
    9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
)
INDEX_CHANGE = (-1, -1, -1, -1, 2, 4, 6, 8)  # EN: Magnitude-index update; RU: изменение индекса.


def sample_at(index):
    """EN: Return the authored triangle sample at absolute index.
    RU: Вернуть исходный треугольный отсчёт по абсолютному индексу.
    """
    phase = index % PERIOD  # EN: Carry phase across packets; RU: фаза сквозь пакеты.
    return AMPLITUDE - 4 * AMPLITUDE * abs(phase - PERIOD // 2) // PERIOD


def quantize(sample, predictor, index):
    """EN: Quantize one S16 sample using the decoder's current state.
    Return the four-bit code, reconstructed predictor and next step index.
    RU: Квантовать S16 по текущему состоянию декодера.
    Вернуть четырёхбитный код, восстановленное значение и следующий индекс.
    """
    step = STEPS[index]  # EN: Current quantizer scale; RU: текущий масштаб.
    delta = sample - predictor  # EN: Signed difference; RU: знаковая разность.
    remaining = abs(delta)  # EN: Quantize magnitude; RU: квантовать модуль.
    magnitude = 0  # EN: Three magnitude bits; RU: три бита модуля.
    difference = step >> 3  # EN: Reconstructed minimum change; RU: минимальное изменение.
    for bit, shift in ((4, 0), (2, 1), (1, 2)):
        part = step >> shift  # EN: Match the wire decoder's integer shifts; RU: сдвиги декодера.
        if remaining >= part:
            magnitude |= bit
            remaining -= part
            difference += part
    code = magnitude | (8 if delta < 0 else 0)  # EN: Add sign bit; RU: записать бит знака.
    predictor += -difference if delta < 0 else difference
    predictor = max(-32768, min(32767, predictor))  # EN: S16 clamp; RU: границы S16.
    index = max(0, min(len(STEPS) - 1, index + INDEX_CHANGE[magnitude]))
    return code, predictor, index


def encode_packet(start):
    """EN: Encode exactly PACKET mono samples from absolute sample index start.
    Return an independent, byte-padded SWF ADPCM packet.
    RU: Кодировать ровно PACKET моноотсчётов начиная с абсолютного индекса start.
    Вернуть самостоятельный ADPCM-пакет SWF с дополнением до байта.
    """
    predictor = sample_at(start)  # EN: First sample is literal S16; RU: первый отсчёт S16.
    index = INITIAL_INDEX  # EN: Reset state for every block; RU: сброс состояния на пакет.
    fields = [format(WIDTH_CODE, "02b"), format(predictor & 65535, "016b"), format(index, "06b")]
    for sample_index in range(start + 1, start + PACKET):
        code, predictor, index = quantize(sample_at(sample_index), predictor, index)
        fields.append(format(code, "04b"))  # EN: Differential wire code; RU: код разности.
    bits = "".join(fields)
    bits += "0" * (-len(bits) % 8)  # EN: Zero padding is not a sample; RU: дополнение, не отсчёт.
    packet = bytes(int(bits[i:i + 8], 2) for i in range(0, len(bits), 8))
    if len(packet) != PACKET_BYTES:
        raise ValueError("internal ADPCM packet length mismatch")
    return packet


def encoded_blocks():
    """EN: Generate the eight packets without executing an external program.
    RU: Сформировать восемь пакетов без запуска внешней программы.
    """
    return [encode_packet(frame * PACKET) for frame in range(FRAMES)]


def movie():
    """EN: Return a root-only SWF8 with one complete packet per visible frame.
    RU: Вернуть корневой SWF8 с одним полным пакетом на видимый кадр.
    """
    bits = "10000" + "".join(format(value, "016b") for value in (0, 6400, 0, 4000))
    bits += "0" * (-len(bits) % 8)  # EN: Align RECT; RU: выровнять RECT.
    body = bytes(int(bits[i:i + 8], 2) for i in range(0, len(bits), 8))
    body += struct.pack("<HH", FPS * 256, FRAMES)  # EN: Fixed8 fps, frame count; RU: частота, кадры.
    body += tag(18, bytes([0x0A, 0x1A]) + struct.pack("<H", RATE // FPS))
    for index, block in enumerate(encoded_blocks()):
        body += tag(9, b"\x30\x50\x90" if index < FRAMES // 2 else b"\xc0\x70\x20")
        body += tag(19, block) + tag(1)  # EN: StreamSoundBlock, ShowFrame; RU: пакет, кадр.
    body += tag(0)  # EN: End tag; RU: конец фильма.
    return b"FWS\x08" + struct.pack("<I", len(body) + 8) + body


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    # EN: Keep old invocation accepted, but never execute its FFmpeg.
    # RU: Принять старый аргумент, но никогда не запускать FFmpeg.
    parser.add_argument("--ffmpeg", help="legacy compatibility option; ignored")
    parser.parse_args()
    Path(__file__).with_name("adpcm-stream.swf").write_bytes(movie())
