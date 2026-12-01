// Copyright (c) 2026 bhgv
// EN: Stage descriptor batches and return to SDL between individual items.
// RU: Подготовить дескрипторы и возвращаться к SDL между отдельными элементами.


function stageDesktopItems(packet) {
    var itemBatchCount = ("0x" + packet.substr(45, 8)) * 1;
    var itemBatchRecords = packet.substr(53).split(desktopPaletteSeparator);
    if (itemBatchCount * !(itemBatchRecords.length - itemBatchCount) *
        !(Math.min(itemBatchCount, desktopExpected - desktopSeen) - itemBatchCount)) {
        desktopItemBatch = itemBatchRecords;
        desktopItemBatchAt = 0;
        desktopItemBatchPacket = packet;
        desktopItemBatchHead = packet.substr(0, 37);
    }
}
