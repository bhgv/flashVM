// Copyright (c) 2026 bhgv
// EN: Update anchored arrays and validate the selected metadata after transport.
// RU: Записать в захваченные массивы и проверить точность метаданных после передачи.

Metric: adt { value: big; };
Choice: adt {
    id: int;
    pick {
        Caption => text: string;
        Count => metrics: array of ref Metric;
    }
};

function editBoard(board) {
    var rows = board.layout.rows;
    var before = rows[0].id;
    rows[0].tag = "Count";
    var removed = delete rows[0].tag;
    rows[1].id = 71;
    rows[0].text = "edited";
    var counted = Choice.toTuple(rows[2]); // The nested Array keeps its live members.
    counted[1][1].value = "9007199254740993";
    board.label = "changed";
    return rows.length + "," + before + "," + rows[0].tag + "," + removed + "," +
        rows[0].id + "," + rows[1].text + "," + rows[2].metrics[0].value + "," + rows[3] + "," +
        board.layout.empty.length + "," + board.footer.rows.length + "," + board.label + "," +
        board.featured.tag + "," + board.featured.text + "," + board.missing;
}
