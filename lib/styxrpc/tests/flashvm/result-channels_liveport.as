// Copyright (c) 2026 bhgv
// EN: Publish the same AS original through either a seeded or owner-operated result.
// RU: Выдать один оригинал AS через начальное значение или конец владельца.
function liveport(seed) {
    liveBox = [seed];
    var value = liveBox;
    if (seed + 25) {
        liveResult = vfs.resultChannel("r[i]", 1);
        var accepted = liveResult.send(liveBox, channel.NOWAIT);
        if (accepted) {
            value = liveResult;
        }
    }
    return value;
}
