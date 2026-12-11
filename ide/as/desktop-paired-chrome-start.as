// Copyright (c) 2026 bhgv
// EN: Install the local desktop controllers over the committed scene.
// RU: Подключить локальные контроллеры к показанной сцене.

// EN: Start the desktop, shelf and toolbar workers and install the copied menu
// layout. Ordinals and action IDs match Idetools for the Dis-rendered desktop.
// RU: Запустить потоки стола, полки и тулбара и установить раскладку меню.
// Номера позиций и команд совпадают с Idetools для раскладки Dis.
function startDesktopChrome() {
    desktopChromeWorkers = [];
    desktopChromeCommands = [];
    desktopMenuPending = 0;
    desktopCameraPending = 0;
    desktopChromeWorkers[2] = _root.createDesktopChromeWorker(2, false, false, false);
    desktopChromeWorkers[3] = _root.createDesktopChromeWorker(3, false, false, false);
    var fileActions = "1|28|29|30|31|17|2|27|23|24|32|33|34|35|8|7";
    var debugActions = [64, 72, 71];
    var tools = [[], fileActions.split("|"), [2], [23, 24, 14, 15, 16], [63, 3, 62, 47, 48, 49, 66],
        debugActions, [6, 50], [25, 26]];
    var direct = tools.push([25], [23], [24], [10, 11, 18, 19, 8, 75]);
    desktopChromeWorkers[4] = _root.createDesktopMenuLane(4, tools);
    desktopMenuIds = [0, 64, 42, 65, 43, 45, 46, 66];
    var ids = desktopMenuIds.push(69, 67, 68, 70);
    desktopMenuNames = ["", "Files", "Save", "Edit", "Build", "Debug", "Help", "Search"];
    var names = desktopMenuNames.push("Find", "Undo", "Redo", "View");
    var fileLabels = "Open|Limbo|AS1|AS2|AS3|SVG|Save|SaveAs|Undo|Redo|R1|R2|R3|R4|Close|Quit";
    var debugLabels = ["Start", "Stop", "Restart"];
    desktopMenuRows = [[], fileLabels.split("|"), [], ["Undo", "Redo", "Copy", "Cut", "Paste"],
        ["Compile", "Build", "Test", "Error", "Log", "Term", "Use Limbo"],
        debugLabels, ["Shortcuts", "Tutorials"], ["Find", "Repl."]];
    var rows = desktopMenuRows.push([], [], [], ["All", "Max/N", "MDI", "SDI", "Close", "Debug tools"]);
    desktopShelfOffset = 0;
    desktopMenuOffset = 0;
    desktopMenuOpen = 0;
    desktopMenuBody = [];
    desktopRecentLabels = "";
    desktopMaximizedWindows = [];
    desktopMaximizePending = [];
    desktopChromeTouchRegion = 0;
    desktopMenuRelease = false;
}
