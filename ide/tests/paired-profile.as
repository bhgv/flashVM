// Copyright (c) 2026 bhgv
// EN: Open the real desktop profiler and wait for its asynchronous snapshot.
// RU: Открыть штатную панель профиля и дождаться асинхронного снимка.


// EN: Confirm the report's real body in a copied scene descriptor.
// RU: Сверить содержимое отчёта в скопированном дескрипторе сцены.
function observeDesktopReport(caption) {
    if (caption.indexOf("Debug: profile\nFlashVM ") == 0) {
        profilePaneSeen = caption.indexOf("Owner CPU ") >= 0 && caption.indexOf("Completed sites ") >= 0;
    }
    if (caption.indexOf("Debug: StyxRPC\nIDE link") == 0) {
        transportPaneSeen = caption.indexOf("Turns ") >= 0;
    }
}


// EN: Drive the normal desktop command lane and inspect both individual and batched view frames.
// RU: Передать команды штатным каналом и проверить отдельные и пакетные кадры представления.
function onDesktopRecord() {
    var code = desktopWire.substr(21, 8);
    var phase = profileTestPhase;
    if (code == "00010021") {
        profilePaneSeen = false;
        transportPaneSeen = false;
    }
    if (code == "00010022") {
        if (desktopWire.substr(37, 8) == "00000000") {
            var items = desktopWire.substr(53).split(String.fromCharCode(31));
            var index = 0;
            while (index < items.length) {
                _root.observeDesktopReport(items[index].substr(80));
                index = index + 1;
            }
        } else {
            _root.observeDesktopReport(desktopWire.substr(125));
        }
    }
    if (code == "00010023") {
        if (!phase) {
            profileTestPhase = 1;
            var profile = desktopChromeCommands.push([1, 46, ""]);
        }
        if (phase == 1 && profilePaneSeen) {
            profileTestPhase = 2;
            var transport = desktopChromeCommands.push([1, 51, ""]);
        }
        if (phase == 2 && transportPaneSeen && profilePaneSeen) {
            profileTestPhase = 3;
            trace("PASS paired AS2 read the native execution profile and StyxRPC counters");
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        }
    }
}
