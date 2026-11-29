// Copyright (c) 2026 bhgv
// EN: Build two access policies and exercise both key domains before crossing Styx.
// RU: Создать две политики доступа и проверить оба пространства ключей до передачи по Styx.
function sourceTable() {
    var draft = table { const "2": null, 2: 8, const 3: 5, "3": "name", scratch: 11 };
    var sealed = readonly table { child: [7], item: "kept" };
    draft["2"] = "denied";
    draft[3] = 19;
    var removed = delete draft["2"];
    var removedIndex = delete draft[3];
    var cleaned = delete draft.scratch;
    sealed.extra = 17;
    var removedItem = delete sealed.item;
    sealed.child[0] = 9; // The referenced Array remains independently writable.
    var proof = removed + "," + removedIndex + "," + cleaned + "," + removedItem + "," + sealed.extra;
    return table { draft: draft, alias: draft, sealed: sealed, proof: proof };
}
