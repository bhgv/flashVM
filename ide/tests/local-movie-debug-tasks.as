// Copyright (c) 2026 bhgv
// EN: Verify independent worker snapshots in the debugger's local movie handle.
// RU: Проверить отдельные снимки потоков через локальный дескриптор ролика.

var movieBytes = [TASK_MOVIE_HEX];
var guest = HostInput.openMovieDebug(movieBytes.join(""), 24);
var phase = 0;
var taskA = 0;
var taskB = 0;
var stopA = 0;
var stopB = 0;
var valueA = "";


// EN: Select real workers, step only one, then verify the other worker stays stopped.
// RU: Выбрать реальные потоки, выполнить шаг в одном и проверить отсутствие шага в другом.
function startMovieWorkers(alive, tasks) {
    if (alive && phase == 0 && guest.debugStop && tasks[0] == "0") {
        if (guest.control(2, guest.debugStop)) {
            phase = 1;
        }
    }
    if (alive && phase == 1 && tasks.length > 3) {
        taskA = tasks[2].split(" ")[0] * 1;
        taskB = tasks[3].split(" ")[0] * 1;
        if (taskA && taskB && taskA != taskB && guest.selectTask(taskA) && guest.control(1, 0)) {
            phase = 2;
        }
    }
}


// EN: Pause the second worker, verify opposite labels and step only that activation.
// RU: Остановить второй поток, проверить разные метки и шагнуть только в нём.
function checkMovieWorkerLocals(alive, tasks) {
    if (alive && phase == 2 && tasks[0] == String(taskA) && guest.debugStop &&
        guest.debugText.indexOf("debug.frame.0=") >= 0 && guest.debugText.indexOf("debug.watch=") >= 0) {
        stopA = guest.debugStop;
        valueA = guest.debugText;
        if (guest.selectTask(taskB) && guest.control(1, 0)) {
            phase = 3;
        }
    }
    if (alive && phase == 3 && tasks[0] == String(taskB) && guest.debugStop && guest.debugStop != stopA &&
        guest.debugText.indexOf("debug.frame.0=") >= 0 && guest.debugText.indexOf("debug.watch=") >= 0 &&
        ((valueA.indexOf("776f726b65722d61") >= 0 && guest.debugText.indexOf("776f726b65722d62") >= 0) ||
         (valueA.indexOf("776f726b65722d62") >= 0 && guest.debugText.indexOf("776f726b65722d61") >= 0))) {
        stopB = guest.debugStop;
        if (!guest.control(3, stopA) && guest.control(3, stopB)) {
            phase = 4;
        }
    }
}


// EN: Poll the native handle and close it with both worker owners still stopped.
// RU: Опросить нативный дескриптор и закрыть его с двумя остановленными потоками.
function probeMovieWorkers() {
    var alive = guest.tick();
    var tasks = guest.debugTasks.split("\n");
    var started = startMovieWorkers(alive, tasks);
    var checked = checkMovieWorkerLocals(alive, tasks);
    if (alive && phase == 4 && guest.debugStop && guest.debugStop != stopB && guest.selectTask(taskA)) {
        phase = 5;
    }
    if (alive && phase == 5 && guest.debugStop == stopA && guest.debugText == valueA) {
        phase = 6;
        var closed = guest.close();
        loadMovieNum("local-debug-passed.swf", 0);
    }
}
var timer = setInterval(probeMovieWorkers, 8);
this.stop();
