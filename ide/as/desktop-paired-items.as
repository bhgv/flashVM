// Copyright (c) 2026 bhgv
// EN: Stage full-scene ItemView batches in their original paint order.
// RU: Добавить порцию ItemView в полный снимок в порядке отрисовки.


function stageDesktopItems(packet) {
    var itemBatchCount = ("0x" + packet.substr(45, 8)) * 1;
    var itemBatchRecords = packet.substr(53).split(desktopPaletteSeparator);
    if (itemBatchCount * !(itemBatchRecords.length - itemBatchCount) *
        !(Math.min(itemBatchCount, desktopExpected - desktopSeen) - itemBatchCount)) {
        var itemBatchIndex = 0;
        while (itemBatchCount - itemBatchIndex) {
            var itemRecord = itemBatchRecords[itemBatchIndex];
            var itemIdentity = itemRecord.substr(0, 8);
            desktopWire = packet.substr(0, 37) + itemIdentity + "00000000" + itemRecord.substr(8);
            desktopStagedOrder = desktopStagedOrder + itemIdentity;
            desktopSeen = desktopSeen + 1;
            var staged = _root.drawDesktopItem();
            itemBatchIndex = itemBatchIndex + 1;
        }
        desktopWire = packet;
    }
}
