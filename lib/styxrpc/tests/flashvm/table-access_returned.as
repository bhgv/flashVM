// Copyright (c) 2026 bhgv
// EN: Check access metadata restored from the Limbo codec and independently defined in Limbo.
// RU: Проверить восстановленные кодеком Limbo и созданные в Limbo метаданные доступа.
function readTable(reply, native) {
    reply.draft["2"] = "denied again";
    reply.draft["3"] = "edit";
    reply.sealed.item = "denied again";
    var removed = delete reply.sealed.child;
    native.label = "denied";
    native.extra = "denied";
    var deleted = delete native.label;
    native.child[0] = 31;
    return reply.draft["2"] + "," + reply.draft[2] + "," + reply.draft[3] + "," + reply.draft["3"] + "," +
        reply.sealed.item + "," + reply.sealed.child[0] + "," + removed + "," +
        native.label + "," + native.extra + "," + deleted + "," + native.child[0];
}
