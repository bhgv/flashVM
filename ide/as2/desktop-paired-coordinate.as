// Copyright (c) 2026 bhgv
// EN: Decode signed positions from the desktop's hexadecimal records.
// RU: Прочитать знаковые координаты из шестнадцатеричных записей рабочего стола.


// EN: Read eight digits at offset in the current record. Decode two unsigned halves
// so AVM1 cannot sign-extend the full word before we apply the sign.
// RU: Прочитать восемь цифр со смещения offset текущей записи. Разбор по половинам
// исключает повторное знаковое расширение полного слова в AVM1.
function desktopCoordinate(offset) {
    var high = ("0x" + desktopWire.substr(offset, 4)) * 1;
    var low = ("0x" + desktopWire.substr(offset + 4, 4)) * 1;
    if (high >= 32768) {
        high = high - 65536;
    }
    return high * 65536 + low;
}
