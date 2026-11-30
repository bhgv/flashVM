// Copyright (c) 2026 bhgv
// EN: Start a detached worker for one copied drag or resize transaction.
// RU: Запустить отдельный поток для одного переноса или изменения размеров.


// EN: Prepare press metadata on the owner and start a worker with a copied
// sample binding for the release or resize. The owner adds the ticket on send.
// RU: Подготовить метаданные нажатия у владельца и запустить поток с копией
// привязки sample для отпускания или размера. Владелец добавит билет при отправке.
function startDesktopGesture(identity, sequence, startX, startY, mode, sample) {
    var prepare = asinc function() {
        var word = function(value) {
            var padded = "00000000" + value.toString(16);
            return padded.substr(0 - 8);
        };
        while (!sample) {
            var waited = Async.wait();
        }
        return word(sample[0]) + word(sample[1]);
    };
    var gesture = [];
    gesture.identity = identity;
    gesture.sequence = sequence;
    gesture.startX = startX;
    gesture.startY = startY;
    gesture.sample = sample;
    gesture.tail = "";
    if (identity) {
        desktopWord = sequence;
        var serial = _root.encodeDesktopWord();
        desktopWord = startX;
        var originX = _root.encodeDesktopWord();
        desktopWord = startY;
        var originY = _root.encodeDesktopWord();
        desktopWord = mode;
        var contact = _root.encodeDesktopWord();
        gesture.tail = "000000030000000d" + identity + serial + originX + originY + contact;
        gesture.release = function(points) {
            sample = points;
        };
    }
    gesture.task = prepare();
    var subscribed = _root.watchDesktopGestureResult(gesture);
    return gesture;
}
