// Copyright (c) 2026 bhgv
// EN: Install the local desktop controllers over the committed scene.
// RU: Подключить локальные контроллеры к показанной сцене.

function startDesktopChrome() {
    desktopChromeWorkers = [];
    desktopChromeCommands = [];
    desktopChromeArt = [];
    desktopMenuPending = 0;
    desktopCameraPending = 0;
    desktopChromeWorkers[2] = _root.createDesktopChromeWorker(2, false, false, false);
    desktopChromeWorkers[3] = _root.createDesktopChromeWorker(3, false, false, false);
    var files = "28|29|30|31|17|1|2|27|23|24|32|33|34|35|8|7";
    var debug = "5|37|38|39|40|41|42|43|44|45|46";
    var tools = [[], files.split("|"), [2], [3], [23, 24, 14, 15, 16], debug.split("|"), [6], [25, 26]];
    var direct = tools.push([25], [23], [24], [10, 11, 18, 19, 8]);
    desktopChromeWorkers[4] = _root.createDesktopMenuWorker(4, tools, false, false, false);
    desktopMenuIds = [0, 64, 42, 43, 65, 45, 46, 66];
    var ids = desktopMenuIds.push(69, 67, 68, 70);
    desktopMenuNames = ["", "Files", "Save", "Build", "Edit", "Debug", "Help", "Search"];
    var names = desktopMenuNames.push("Find", "Undo", "Redo", "View");
    var files = "Limbo|AS1|AS2|AS3|SVG|Open|Save|SaveAs|Undo|Redo|R1|R2|R3|R4|Close|Quit";
    var debug = "Panels|Flash|Dis|Pause|Run|Step|Next|Break|Clear|Detach|Profile";
    desktopMenuRows = [[], files.split("|"), [], [], ["Undo", "Redo", "Copy", "Cut", "Paste"],
        debug.split("|"), [], ["Find", "Repl."]];
    var rows = desktopMenuRows.push([], [], [], ["All", "Max/N", "MDI", "SDI", "Close"]);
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
