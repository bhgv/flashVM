// Copyright (c) 2026 bhgv
// EN: Route preview toolbar clicks through the attached debugger session.
// RU: Направлять кнопки предпросмотра в подключённую отладочную сессию.


// EN: Map a painted button depth to the corresponding existing Debug palette action.
// RU: Сопоставить глубину нарисованной кнопки с действующей командой палитры Debug.
controlDesktopAttachedMovie = function(hit) {
    var actions = [39, 40, 41, 42];
    var queued = desktopChromeCommands.push([1, actions[hit - 10], ""]);
};
