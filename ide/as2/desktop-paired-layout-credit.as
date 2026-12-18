// Copyright (c) 2026 bhgv
// EN: Keep implicit table presses behind input that may replace the hit tree.
// RU: Дождаться новой геометрии для нажатий по пустому столу после ввода в документ.

// EN: Track an admitted request before the terminal owner clears its wire record.
// RU: Учесть принятый запрос до очистки записи владельцем терминала.
function trackDesktopLayoutRequest() {
    var code = desktopOutgoing.substr(21, 8);
    var modifier = !desktopOutgoing.indexOf("fvd1:0000000400000000") *
        (!code.indexOf("00000010") + !code.indexOf("00000011"));
    var toolQuit = code == "0001002e" && desktopOutgoing.substr(37, 16) == "0000000100000007";
    if (code == "00010003" || toolQuit) {
        desktopQuitPending = true;
    }
    var mirror = !desktopOutgoing.indexOf("fvd1:00000001000000010001002c") + !(!desktopViewportFlight);
    desktopLayoutBusy = !(modifier + mirror);
}
