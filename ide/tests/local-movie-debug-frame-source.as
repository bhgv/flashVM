// Copyright (c) 2026 bhgv
// EN: Continue from the first of two identical frames to a point in the second.
// RU: Продолжить с первого из одинаковых кадров до точки во втором.
var movieParts = [SWF_HEX];
var symbolParts = [SWD_HEX];
var guest = HostInput.openMovieDebug(movieParts.join(""), 24, symbolParts.join(""), true);
var stage = 0;
var firstStop = 0;
var secondStop = 0;


// EN: Check both source units and step within the second frame.
// RU: Проверить модули исходников и сделать шаг во втором кадре.
function probeFrameSource() {
    if (guest.tick() && guest.debugStop) {
        if (stage == 0 && guest.debugUnit == 1 && guest.debugLine == 1 && guest.point(2, 1, 1, "")) {
            firstStop = guest.debugStop;
            stage = 1;
        }
        if (stage == 1 && guest.debugPointAck && guest.debugPointStatus == 0 && guest.control(2, firstStop)) {
            stage = 2;
        }
        if (stage == 2 && guest.debugStop > firstStop && guest.debugUnit == 2 && guest.debugLine == 1) {
            secondStop = guest.debugStop;
            if (guest.control(6, secondStop)) {
                stage = 3;
            }
        }
        if (stage == 3 && guest.debugStop > secondStop && guest.debugUnit == 2 && guest.debugLine == 2) {
            stage = 4;
            var closed = guest.close();
            loadMovieNum("local-debug-passed.swf", 0);
        }
    }
}
var timer = setInterval(probeFrameSource, 10);
this.stop();
