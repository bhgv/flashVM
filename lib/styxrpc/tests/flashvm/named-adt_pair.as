// Copyright (c) 2026 bhgv
// EN: Load named Limbo metadata and run the ADT calls from the root MovieClip.
// RU: Загрузить имена Limbo и проверить вызовы ADT из корневого MovieClip.


// EN: A successful call and copy-back produce the exact values before signaling Limbo.
// RU: Перед сигналом Limbo сверить значения вызова и обратной записи.
function onEnterFrame() {
    if (!started) {
        started = true;
        var file = vfs.open("/named-adt-library.dis");
        var proxy = file.load();
        var source = file.moduleInfo();
        var held = vfs.moduleInfo(proxy);
        var fileClosed = file.close();
        var calls = _root.proveNamed(proxy);
        var graph = _root.proveNamedGraph(proxy);
        var types = _root.proveTypes(proxy);
        var moduleClosed = os.unload(proxy);
        if (fileClosed) {
            if (moduleClosed) {
                if (_root.proveDescription(source, held)) {
                    if (!calls.indexOf("-9223372036854775801|43|-9223372036854775801|true|-9223372036854775801|44|true|")) {
                        if (!graph.indexOf("1|22|103|23|77|19|5|83|83|untouched|")) {
                            if (types) {
                                var done = vfs.mkdir("/named-adt-done");
                            }
                        }
                    }
                }
            }
        }
    }
}
