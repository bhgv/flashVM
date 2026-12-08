// Copyright (c) 2026 bhgv
// EN: Check a conditional point and source stepping in an independent compiled AS worker.
// RU: Проверить условную точку и шаг по исходнику в отдельном скомпилированном потоке AS.
var movieParts = [TASK_MOVIE_HEX];
var symbolParts = [TASK_SWD_HEX];
var guest = HostInput.openMovieDebug(movieParts.join(""), 24, symbolParts.join(""), false);
var phase = 0;
var selected = 0;
var stop = 0;


// EN: Set the point on the movie before launching either worker.
// RU: Поставить точку в ролике до запуска обоих потоков.
function startWithCondition() {
    if (phase == 0 && guest.debugStop &&
        guest.point(TASK_UNIT, 9, 1, "workerLabel == 'worker-a' && count >= 4")) {
        phase = 1;
    }
    if (phase == 1 && guest.debugPointAck && guest.debugPointStatus == 0 &&
        guest.control(2, guest.debugStop)) {
        phase = 2;
    }
}


// EN: Find the stopped worker and require the second worker to keep running.
// RU: Найти остановленный поток и проверить, что второй продолжает исполняться.
function selectConditionStop(tasks) {
    if (phase == 2 && tasks.length == 4) {
        var first = tasks[2].split(" ");
        var second = tasks[3].split(" ");
        var hit = first[0];
        if (second[1] == "s" && first[1] == "r") {
            hit = second[0];
        }
        if (first[1] != second[1] && (first[1] == "s" || second[1] == "s") &&
            guest.selectTask(hit * 1)) {
            selected = hit;
            phase = 3;
        }
    }
}


// EN: Validate mapped line and copied local evidence before issuing one source step.
// RU: Проверить строку карты и копию переменной до одного шага по исходнику.
function probeWorkerSource() {
    var alive = guest.tick();
    var tasks = guest.debugTasks.split("\n");
    if (alive) {
        var started = startWithCondition();
        var chosen = selectConditionStop(tasks);
        if (phase == 3 && tasks[0] == selected && guest.debugStop && guest.debugUnit == TASK_UNIT &&
            guest.debugLine == 9 && guest.debugText.indexOf("776f726b65722d61") >= 0) {
            stop = guest.debugStop;
            if (guest.control(6, stop)) {
                phase = 4;
            }
        }
        if (phase == 4 && guest.debugStop > stop && guest.debugLine == 8) {
            phase = 5;
            var closed = guest.close();
            loadMovieNum("local-debug-passed.swf", 0);
        }
    }
}
var timer = setInterval(probeWorkerSource, 8);
this.stop();
