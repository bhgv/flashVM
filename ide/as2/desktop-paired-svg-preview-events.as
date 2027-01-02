// Copyright (c) 2027 bhgv
// EN: Dispatch local guest debugger publication events.
// RU: Принимать события публикации локальных гостевых отладчиков.

desktopMovieEvents = [];      // Active debug mailboxes / активные очереди отладки.

// EN: Register this live guest for native terminal wakes, not a local timer.
// RU: Зарегистрировать гостя для нативных пробуждений терминала, без таймера.
wakeDesktopSVGDebug = function(editor) {
    if (!editor.movieEventRegistered && editor.sceneDebug && editor.sceneMovie) {
        editor.movieEventRegistered = true;
        var added = desktopMovieEvents.push(editor);
    }
};


// EN: Forget a retired editor even if no more native messages arrive.
// RU: Отвязать закрытый редактор, даже если больше нет нативных сообщений.
forgetDesktopSVGDebug = function(editor) {
    if (editor.movieEventRegistered) {
        var index = 0;
        while (index < desktopMovieEvents.length && desktopMovieEvents[index] != editor) {
            index = index + 1;
        }
        if (index < desktopMovieEvents.length) {
            var removed = desktopMovieEvents.splice(index, 1);
        }
        editor.movieEventRegistered = false;
    }
};


// EN: Consume the copied mailboxes on real terminal/input activity. A guest
// can close in advance(), so keep the index if that entry was removed.
// RU: Принять копии при событии терминала/ввода. Гость может закрыться
// в advance(), поэтому сохранить индекс при удалении текущей записи.
pumpDesktopSVGDebugEvents = function() {
    var index = 0;
    while (index < desktopMovieEvents.length) {
        var editor = desktopMovieEvents[index];
        if (editor.closed || !editor.sceneDebug || !editor.sceneMovie) {
            var retired = _root.forgetDesktopSVGDebug(editor);
        } else {
            var shown = _root.advanceDesktopSVGDebug(editor);
            if (desktopMovieEvents[index] == editor) {
                index = index + 1;
            }
        }
    }
};
