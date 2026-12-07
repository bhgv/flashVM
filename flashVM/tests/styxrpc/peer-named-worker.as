// Copyright (c) 2026 bhgv
// EN: Exercise worker record values and live references on a paired player.
// RU: Проверить значения и живые ссылки записи потока в парном плеере.


// EN: Change the peer's cell, then return it and a worker-owned cell with the value snapshot.
// RU: Изменить ячейку партнёра, вернуть её и новую ячейку потока вместе со снимком данных.
function editPeerCell(values) {
    var before = values[0];
    values[0] = 98;
    var port = new Channel(values[2]);
    var sent = port.send(values[0]);
    var closed = port.close();
    var local = ["worker"];
    return [ref values[0], ref local[0], before, values[1]];
}
