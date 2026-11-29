// Copyright (c) 2026 bhgv
// EN: Select tuple layouts from live Limbo variants and locally inferred AS values.
// RU: Выбрать раскладки кортежей для живых вариантов Limbo и значений AS с выведенным типом.

Choice: adt {
    id: int;
    pick {
        Title => text: string; marks: array of int;
        Caption => text: string; marks: array of int;
        Count => amount: big;
        Empty =>
    }
};

function editChoices(rows) {
    // Indices zero and two refer to the same native object.
    rows[0].id = 19;
    rows[2].text = "flash";
    rows[2].marks[0] = 27;
    rows[1].amount = "9007199254740993";
    var countValues = Choice.toTuple(rows[1]);
    var emptyValues = Choice.toTuple(rows[4]);
    return rows.length + "," + rows[2].tag + "," + rows[2].id + "," + rows[0].text + "," +
        rows[0].marks[0] + "," +
        rows[1].tag + "," + countValues.length + "," + countValues[1] + "," +
        rows[1].text + "," + rows[3] + "," + rows[4].tag + "," + emptyValues.length + "," + emptyValues[0];
}
