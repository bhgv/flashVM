// Copyright (c) 2026 bhgv
// EN: Verify paged Array data at an exact local movie stop without StyxRPC.
// RU: Проверить страницы массива на точной остановке локального ролика без StyxRPC.

var movie = [SWF_HEX];
var symbols = [SWD_HEX];
var guest = HostInput.openMovieDebug(movie.join(""), 24, symbols.join(""), true);
var first = 0;
var previous = 0; // Stop invalidated by an accepted edit / остановка до принятой правки.
var passed = false;


// EN: Find the stop-local identity of samples in the copied frame.
// RU: Найти номер объекта samples данной остановки в скопированном кадре.
function watchArray(snapshot) {
    var lines = snapshot.split("\n");
    var id = "";
    var at = 0;
    while (at < lines.length) {
        var fields = lines[at].split(" ");
        if (fields[0].indexOf("debug.watch=") == 0 && fields[2] == "object" && fields[3] == "73616d706c6573") {
            id = fields[1].substr(1);
        }
        at = at + 1;
    }
    return id;
}


// EN: Follow the cursor until index 63 is copied and reject a stale stop token.
// RU: Пройти по позициям до элемента 63 и проверить отклонение устаревшей остановки.
function readWatchArray(stop, id, expected) {
    var prefix = "0 " + stop + " " + id + " ";
    var cursor = 0;
    var attempts = 0;
    var found = false;
    if (id && !guest.watchPage("0 " + first + " " + id + " 0")) {
        while (attempts < 16 && !found && cursor >= 0) {
            var reply = guest.watchPage(prefix + cursor);
            var tab = reply.indexOf("\t");
            var header = reply.substr(0, tab).split(" ");
            found = tab > 0 && reply.indexOf("number 5b36335d " + expected + ";") >= 0;
            cursor = header[4] * 1;
            if (!cursor) {
                cursor = 0 - 1;
            }
            attempts = attempts + 1;
        }
    }
    return found;
}


// EN: Step over the Array construction and query its uncopied tail before resuming.
// RU: Шагнуть через создание массива и прочитать его хвост перед продолжением.
function probeWatchArray() {
    var running = guest.tick();
    if (running && guest.debugStop && !passed) {
        if (!first && guest.debugLine == 1) {
            first = guest.debugStop;
            var stepped = guest.control(6, first);
        } else {
            var id = watchArray(guest.debugText);
            if (!previous && guest.debugStop > first && guest.debugLine == 2 &&
                guest.debugText.indexOf("5b36335d") < 0 && readWatchArray(guest.debugStop, id, "31303633")) {
                if (guest.setWatchValue(guest.debugStop, "o", id * 1, "[63]", "2063")) {
                    previous = guest.debugStop;
                }
            }
            if (previous && guest.debugStop > previous && guest.debugLine == 2 &&
                !guest.setWatchValue(previous, "o", id * 1, "[63]", "0") &&
                readWatchArray(guest.debugStop, id, "32303633")) {
                passed = true;
                var closed = guest.close();
                loadMovieNum("local-debug-passed.swf", 0);
            }
        }
    }
}
var timer = setInterval(probeWatchArray, 10);
this.stop();
