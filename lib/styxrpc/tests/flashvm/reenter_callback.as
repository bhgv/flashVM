// Copyright (c) 2026 bhgv
// EN: Complete reverse reads and writes through nested calls on the same module.
// RU: Завершить встречное чтение и запись через вложенные вызовы того же модуля.


// EN: The outer packet remains pending while the scalar and string replies arrive.
// RU: Внешний запрос остаётся ожидающим, пока приходят скалярный и строковый ответы.
function reenterFile(op, buf, count, offset) {
    var used = 0 - 1;
    var key = op + "|" + count + "|" + offset;
    if (!key.indexOf("r|2|0")) {
        reenterCount = 1;
        buf[0] = reenterModule.ask(41);  // The outer ask(5) can still be waiting.
        reenterWide = reenterModule.magnitude("9223372036854775806");
        reenterText = reenterModule.caption("probe");
        if (!reenterWide.indexOf("9223372036854775807")) {
            buf[1] = reenterText.length;
        }
        used = 2;
    }
    if (!key.indexOf("w|1|0")) {
        reenterWrite = reenterModule.ask(buf[0]);
        used = 1;
    }
    return used;
}
