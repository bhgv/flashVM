// Copyright (c) 2026 bhgv
// EN: Publish each pane's latest absolute placement to its background worker.
// RU: Передать последнее абсолютное положение каждой панели её фоновому потоку.


// EN: Replace any unsent state for the same key. The owner has already placed
// the MovieClip. Keep ordered versions for the optional document-side mirror.
// RU: Заменить неотправленное состояние того же ключа. Владелец уже разместил
// MovieClip. Версии упорядочены для копии на стороне документов.
function recordDesktopPlacement(place) {
    desktopDragSequence = desktopDragSequence + 1;
    place.sequence = desktopDragSequence;
    var at = 0;
    while (Math.max(0, desktopDragQueue.length - at)) {
        if (!(desktopDragQueue[at].key - place.key)) {
            var replaced = desktopDragQueue.splice(at, 1);
        } else {
            at = at + 1;
        }
    }
    var queued = desktopDragQueue.push(place);
    var worker = desktopPaneWorkers[place.key];
    if (worker) {
        var submitted = worker.submit(place);
    } else {
        place.reply = [];
        place.reply.status = 1;
    }
    var overview = _root.scheduleDesktopAtlas();
}
