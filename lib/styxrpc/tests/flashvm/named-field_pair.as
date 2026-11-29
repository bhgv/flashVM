// Copyright (c) 2026 bhgv
// EN: Access two native fields through the common module-reference transport.
// RU: Обратиться к двум нативным полям через общий транспорт ссылок на экспорт.


// EN: Attach, write and forward the fields. Limbo owns their publication.
// RU: Подключить, изменить и переслать поля. Публикацией владеет Limbo.
function onEnterFrame() {
    if (!nativeFieldsDone) {
        var port = vfs.chan("/native-fields"); // Use the same mounted named service.
        var fields = []; // Keep each received reference as a writable member binding.
        fields.hits = port.recv();
        fields.misses = port.recv();
        var rootAlias = port.recv(); // Bind the same field to a local name.
        var initial = port.send(fields.hits + "," + fields.misses);
        var changed = port.recv(); // Limbo has assigned directly to both original fields.
        var observed = fields.hits + "," + fields.misses;
        fields.hits = 0 - 2147483647 - 1; // Write the exact signed Int32 minimum.
        var result = rootAlias; // Read the live value after the write through fields.hits.
        rootAlias = 99; // Changes a local variable only.
        var forwardedHits = port.send(ref fields.hits); // Keep the original field reference.
        var forwardedMisses = port.send(ref fields.misses);
        var proof = port.send(observed + "," + result + "," + rootAlias);
        var closed = port.delete(); // Retire only the channel participant.
        nativeFieldsDone = true;
    }
}
