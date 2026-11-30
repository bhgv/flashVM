// Copyright (c) 2026 bhgv
// EN: Transfer a Table cycle by value through a typed byte-array export.
// RU: Передать цикл Table по значению через экспорт с массивом байтов.
function exerciseValueCall(module) {
    var body = vfs.pack("body", channel.SRECORD_DATA);
    var proof = body.length + "/" + body[0] + "/" + vfs.unpack(body);
    var variant = vfs.newTable();
    variant.tag = "Title";
    variant.label = "request";
    variant[2] = 19;
    variant["2"] = "intonation";
    variant.next = vfs.newTable();
    variant.next.tag = "Count";
    variant.next.count = 12;
    variant.next.next = variant;
    var converted = vfs.unpack(module.transform(vfs.pack(variant, channel.SRECORD).bytes()));
    converted.next.next.label = "local";
    var byValue = converted.tag + "/" + converted.next.tag + "/" + converted.next.count + "/" +
        converted.label + "/" + converted[2] + "/" + converted["2"] + "/" + variant.label;
    return byValue + "/" + proof;
}
