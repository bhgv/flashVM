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

function inspectChoice(original) {
    original.tag = "Count";
    var deleted = delete original.tag;
    // The expression is evaluated once. The exact tag selects the named fields.
    var first = Choice.toTuple(original);
    var local = Choice.Title(41, "local", [3]);
    var localValues = Choice.toTuple(local);
    var unknown = vfs.newTable();
    unknown.tag = "caption"; // Unknown spelling yields undefined.
    var missingCase = Choice.toTuple(unknown);
    return deleted + "," + original.tag + "," + first[0] + "," + first[1] + "," + first[2][0] + "," +
        original.amount + "," + local.tag + "," + localValues[0] + "," + localValues[1] + "," +
        localValues[2][0] + "," + missingCase;
}
