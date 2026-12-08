// Copyright (c) 2026 bhgv
// EN: Check copied MovieClip ancestry, pane pixels and paused focus commands in both engines.
// RU: Проверить снимок иерархии MovieClip, пиксели и переходы на остановке в обоих движках.

var movie = [SWF_HEX]; // EN/RU: Guest image chunks / части ролика гостя.
var swd = [SWD_HEX]; // EN/RU: Authored sprite source map / карта сценария авторского клипа.
var guest = HostInput.openMovieDebug(movie.join(""), 24, swd.join(""), false); // EN/RU: Guest handle / дескриптор.
var phase = 0; // EN/RU: Next acknowledgement to verify / ожидаемое подтверждение.
var nested = 0; // EN/RU: Stable ID of the created child / стабильный ID созданного дочернего клипа.
var pause = 0; // EN/RU: Stop token kept across browsing / номер остановки на время просмотра.


// EN: Find an exact instance name in copied rows, preserving the original field strings.
// RU: Найти точное имя экземпляра в снимке и сохранить строки полей.
function namedClip(rows, name) {
    var row = [];
    var at = 1;
    while (at < rows.length && !row.length) {
        var fields = rows[at].split("\t");
        if (fields[8] == name) {
            row = fields;
        }
        at = at + 1;
    }
    return row;
}


// EN: Verify all instance kinds and the source of the authored parent's current frame.
// RU: Проверить происхождение экземпляров и сценарий текущего кадра авторского родителя.
function validTree(rows) {
    var parent = namedClip(rows, "authored");
    var child = namedClip(rows, "nested");
    var copy = namedClip(rows, "copy");
    var linked = namedClip(rows, "linked");
    return parent[7] == "Authored" && parent[2] == "1" && parent[3] == "1" &&
        parent[5] == "1" && parent[6] == "1" && parent[9] == "authored.as" &&
        child[1] == parent[0] && child[7] == "Created" &&
        copy[1] == parent[0] && copy[7] == "Duplicated" && linked[7] == "Attached";
}


// EN: Select, pick and leave a clip while the same activation remains suspended.
// RU: Выделить, выбрать по пикселю и покинуть клип, сохранив ту же остановку.
function probeMovieTree() {
    var ready = guest.tick();
    if (ready && guest.debugScene && guest.image) {
        var rows = guest.debugScene.split("\n");
        var view = rows[0].split("\t");
        if (phase == 0 && guest.debugStop && guest.control(2, guest.debugStop)) {
            phase = 1;
        }
        if (phase == 1 && validTree(rows) && guest.image.getPixel(15, 15) == 16711680 &&
            guest.image.getPixel(70, 15) == 65280 && guest.control(1, 0)) {
            var row = namedClip(rows, "nested");
            nested = row[0] * 1;
            phase = 2;
        }
        if (phase == 2 && guest.debugStop && guest.scene(0, nested)) {
            pause = guest.debugStop;
            phase = 3;
        }
        if (phase == 3 && guest.debugSceneAck == 1 && view[0] == "0" && view[1] == nested &&
            view[2] == "10" && view[3] == "10" && view[4] == "10" && view[5] == "10" &&
            guest.scene(2, 15, 15)) {
            phase = 4;
        }
        if (phase == 4 && guest.debugSceneAck == 2 && view[0] == nested && guest.debugStop == pause &&
            guest.image.getPixel(50, 30) == 16711680 && guest.image.getPixel(70, 15) == 16777215 &&
            guest.scene(1, 0)) {
            phase = 5;
        }
        if (phase == 5 && guest.debugSceneAck == 3 && view[0] == "0" && guest.debugStop == pause &&
            guest.image.getPixel(15, 15) == 16711680 && guest.image.getPixel(70, 15) == 65280) {
            phase = 6;
            var closed = guest.close();
            loadMovieNum("local-debug-passed.swf", 0);
        }
    }
}

var timer = setInterval(probeMovieTree, 10); // EN/RU: Poll interval in ms / период опроса в мс.
this.stop();
