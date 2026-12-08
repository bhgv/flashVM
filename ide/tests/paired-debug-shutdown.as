// Copyright (c) 2026 bhgv
// EN: Request debugger attach and then quit through the production desktop channel.
// RU: Запросить подключение и выход через штатный канал рабочего стола.
debugShutdownStart = 0;


// EN: Leave a stalled attach pending while the desktop accepts its quit request.
// RU: Оставить зависшее подключение в работе, пока IDE принимает команду выхода.
pollDebugShutdown = function() {
    var quitting = false;
    if (desktopReady && !debugShutdownStart) {
        var attached = desktopChromeCommands.push([1, 38, ""]);
        debugShutdownStart = getTimer();
    }
    if (debugShutdownStart && getTimer() - debugShutdownStart >= 850) {
        trace("DEBUG SHUTDOWN requested");
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        quitting = true;
    }
    if (!quitting) {
        var next = setTimeout(_root.pollDebugShutdown, 30);
    }
};
debugShutdownTimer = setTimeout(_root.pollDebugShutdown, 30);
