// Copyright (c) 2026 bhgv
// EN: Complete reverse reads and writes through independent exports of the outer module.
// RU: Завершить встречное чтение и запись через независимые экспорты внешнего модуля.


// EN: The outer packet remains pending while the scalar and string replies arrive.
// RU: Внешний запрос остаётся ожидающим, пока приходят скалярный и строковый ответы.
function reenterFile(op, buf, count, offset) {
    var used = 0 - 1;
    var key = op + "|" + count + "|" + offset;
    if (!key.indexOf("r|2|0")) {
        reenterCount = 1;
        buf[0] = reenterModule.bump(41);
        reenterText = reenterModule.caption("probe");
        buf[1] = reenterText.length;
        used = 2;
    }
    if (!key.indexOf("w|1|0")) {
        reenterWrite = reenterModule.bump(buf[0]);
        used = 1;
    }
    return used;
}
