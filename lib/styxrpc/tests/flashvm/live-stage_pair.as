// Copyright (c) 2026 bhgv
// EN: Check the whole bridge stage in one source-built movie and one paired session.
// RU: Проверить весь этап моста в одном фильме из исходника и в одной парной сессии.


// EN: Verify typed RPC while a native record and module metadata are hidden from VFS scripts.
// RU: Проверить типизированный RPC, когда нативная запись и метаданные скрыты от сценария.
function onEnterFrame() {
    if (!started) {
        started = true;
        var file = vfs.open("/stage-library.dis");
        var proxy = file.load();
        var sourceClosed = file.close();
        var sequences = _root.proveSequences(proxy);
        var fields = _root.proveChannelFields(proxy);
        var mixed = _root.proveMixed(proxy);
        var cell = vfs.stat("/live/.var/counter").join(",");
        var metadata = os.stat("/stage-library.dis/.module-info").join(",");
        var directory = os.opendir("/live");
        var entry = directory.next_file();
        var closed = directory.close();
        var hidden = !cell.indexOf("1,") * !metadata.indexOf("1,") * !entry * closed;
        if (!sequences.indexOf("end|9223372036854775806|☀|-9223372036854775807|null|12|☀|moved|false|end|")) {
            if (!mixed.indexOf("-9223372036854775801|9223372036854775807|-9223372036854775801|9223372036854775807|-9223372036854775808|true|")) {
                if (fields * hidden) {
                    var done = vfs.mkdir("/live-stage-done");
                }
            }
        }
    }
}
