// Copyright (c) 2026 bhgv
// EN: Exercise the same row through two indices and preserve both Table key domains.
// RU: Обратиться к одной записи по двум индексам и сохранить оба вида ключей Table.
function exerciseRecordGrid(grid) {
    var rowBefore = grid[1].offset;
    grid[0].offset = 61;
    grid[1].values[0] = "112";
    grid[0][2] = 71;
    grid[1]["2"] = "named";
    var board = grid.length + "," + rowBefore + "," + grid[1].offset + "," +
        grid[0].values[0] + "," + grid[1][2] + "," + grid[0]["2"] + "," + grid[3].offset + "," + grid[2];
    return board;
}
