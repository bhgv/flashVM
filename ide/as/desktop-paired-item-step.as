// Copyright (c) 2026 bhgv
// EN: Commit one staged descriptor per turn of the MovieClip owner.
// RU: Применить один дескриптор за проход владельца MovieClip.


// EN: Extend the hidden tree; the raster thread takes it after EndView.
// RU: Дополнить скрытое дерево. После EndView его рисует поток растера.
function stepDesktopItemBatch() {
    var itemRecord = desktopItemBatch[desktopItemBatchAt];
    var itemIdentity = itemRecord.substr(0, 8);
    desktopWire = desktopItemBatchHead + itemIdentity + "00000000" + itemRecord.substr(8);
    desktopStagedOrder = desktopStagedOrder + itemIdentity;
    desktopSeen = desktopSeen + 1;
    var staged = _root.drawDesktopItem();
    desktopWire = desktopItemBatchPacket;
    desktopItemBatchAt = desktopItemBatchAt + 1;
    if (!(desktopItemBatchAt - desktopItemBatch.length)) {
        desktopItemBatch = false;
        desktopItemBatchHead = "";
        desktopItemBatchPacket = "";
        if (onDesktopRecord) {
            var observed = _root.onDesktopRecord();
        }
    }
}
