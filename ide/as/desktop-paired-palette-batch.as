// Copyright (c) 2026 bhgv
// EN: Read a bounded palette batch on the existing ItemView transport.
// RU: Прочитать ограниченную порцию палитры в транспорте ItemView.


// EN: Decode the batch from packet for update's exact ticket. Reuse the
// ordinary item parser with the same descriptor fields and optional text.
// RU: Разобрать packet для билета update. Передать обычному разборщику
// те же поля дескриптора и текст.
function stageDesktopPaletteBatch(packet, update) {
    var batchCount = ("0x" + packet.substr(45, 8)) * 1;
    if (update.valid * !packet.substr(29, 8).indexOf(update.ticket) *
        !packet.substr(37, 8).indexOf("00000000") * batchCount *
        !(Math.min(batchCount, update.count - update.seen) - batchCount)) {
        var paletteRecords = packet.substr(53).split(desktopPaletteSeparator);
        if (!(paletteRecords.length - batchCount)) {
            var paletteRecordIndex = 0;
            while (batchCount - paletteRecordIndex) {
                var record = paletteRecords[paletteRecordIndex];
                desktopWire = packet.substr(0, 37) + record.substr(0, 8) + "00000000" + record.substr(8);
                var staged = _root.stageDesktopPaletteItem(update);
                paletteRecordIndex = paletteRecordIndex + 1;
            }
            desktopWire = packet;
        } else {
            update.valid = false;
        }
        paletteRecords = false;
    } else {
        update.valid = false;
    }
}
