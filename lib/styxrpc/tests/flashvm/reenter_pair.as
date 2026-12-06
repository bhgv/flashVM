// Copyright (c) 2026 bhgv
// EN: Call a loaded Dis export that asks FlashVM for bytes during the same call.
// RU: Вызвать загруженный экспорт Dis, запрашивающий байты FlashVM во время вызова.


// EN: Keep the proxy available to the callback, then confirm only after the outer reply.
// RU: Оставить прокси доступным колбэку и подтвердить после внешнего ответа.
function onEnterFrame() {
    if (!reenterStarted) {
        reenterStarted = true;
        var source = vfs.open("/reenter-library.dis");
        reenterModule = source.load();
        var releasedSource = source.close();
        var published = vfs.newNode("/roundtrip/answer", "r", reenterFile, 2);
        var publishedReport = vfs.newNode("/roundtrip/report", "w", reenterFile, 1);
        reenterCount = 0;
        reenterWrite = 0;
        reenterText = "";
        var response = reenterModule.ask(5);
        var nested = reenterModule.caption("outer");
        var wide = reenterModule.magnitude("-9223372036854775808");
        var later = reenterModule.ask(100);  // Use the same export again after both nested calls.
        var retired = vfs.removeNode("/roundtrip/answer");
        var retiredReport = vfs.removeNode("/roundtrip/report");
        var unloaded = os.unload(reenterModule);
        var proof = response + "/" + later + "/" + reenterCount + "/" + reenterText + "/" + reenterWrite + "/" + nested + "/" + wide;
        if (!proof.indexOf("4216/101/1/inner:probe/34/round:4216/-9223372036854771597")) {
            var done = vfs.mkdir("/reenter-done");
        }
    }
}
