// Copyright (c) 2026 bhgv
// EN: Prove that equal wire shapes have distinct field names at their own sites.
// RU: Проверка разных имён полей при одинаковых типах в разных позициях.


// EN: Verify flat copy-back, a fresh nested ref and aliases through graph updates.
// RU: Проверить плоскую обратную запись, новую вложенную ссылку и алиасы графа.
function proveNamedGraph(proxy) {
    var item = _global.Object();
    item.value = 10;
    var width = _global.Object();
    width.width = 100;
    var touched = proxy.touch(item, width);
    var first = item.value;
    var second = width.width;

    var old = _global.Object();
    old.width = 19;
    var empty = "";
    var note = empty.split("");
    var slots = note.push(4, old);
    var entry = _global.Object();
    entry.note = note;
    entry.bounds = old;
    entry.extra = "untouched";
    entry.item = item;
    var received = proxy.revise(entry);
    var changedItem = item.value;
    var newBounds = entry.bounds;
    var newWidth = newBounds.width;
    var oldWidth = old.width;
    var changedTuple = entry.note;
    var number = changedTuple[0];
    var returnedBounds = received[1];
    returnedBounds.width = 83;
    var observed = newBounds.width;
    var tupleBounds = changedTuple[1];
    var sameWidth = tupleBounds.width;
    var extra = entry.extra;
    return touched + "|" + first + "|" + second + "|" + changedItem + "|" + newWidth + "|" + oldWidth +
        "|" + number + "|" + observed + "|" + sameWidth + "|" + extra + "|";
}
