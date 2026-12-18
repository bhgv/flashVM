// Copyright (c) 2026 bhgv
// EN: Encode one copied native viewport resize outside the window owner.
// RU: Кодировать скопированные размеры области просмотра вне потока окна.


function startDesktopGesture(sample) {
    var prepare = asinc function(points) {
        var word = function(value) {
            var padded = "00000000" + value.toString(16);
            return padded.substr(0 - 8);
        };
        return word(points[0]) + word(points[1]);
    };
    var gesture = [];
    gesture.sample = sample;
    gesture.task = prepare(sample);
    var subscribed = _root.watchDesktopGestureResult(gesture);
    return gesture;
}
