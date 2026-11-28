// Copyright (c) 2026 bhgv
// EN: Check independently owned, named descriptions of a native Dis image.
// RU: Проверка независимых описаний образа Dis с поиском по именам.


// EN: Read snapshots of the opened image and of the unloaded generation.
// RU: Прочитать снимки открытого образа и уже освобождённого поколения.
function proveDescription(raw, held) {
    var wide = held.symbol("WideMin");
    var box = held.symbol("Box");
    var member = raw.symbol("Box.value");
    var method = raw.symbol("combine");
    var sun = raw.symbol("Sun");
    var missing = held.symbol("no-such-symbol");
    var source = raw.source;
    var expected = held.source;
    var results = raw.name + "|" + held.name + "|" + wide.kind + "|" + wide.encoding + "|" +
        wide.value + "|" + box.kind + "|" + member.kind + "|" + method.kind + "|" + sun.encoding + "|";
    var valid = 0;
    if (!results.indexOf("Library|Library|constant|b|-9223372036854775808|type|variable|function|s|")) {
        if (!source.indexOf(expected)) {
            if (!missing) {
                valid = 1;
            }
        }
    }
    return valid;
}
