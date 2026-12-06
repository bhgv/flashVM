// Copyright (c) 2026 bhgv
// EN: Check both shell output streams, input to cat and EOF.
// RU: Проверить оба потока вывода shell, ввод программы cat и EOF.


// EN: Use the observed scene phase and reply kind to send the next key or line.
// RU: По этапу сцены и типу ответа передать очередную клавишу или строку.
function testShellToolbar(phase, committed, kind) {
    var keyboard = "fvd1:0000000400000000000000";
    var text = "fvd1:000000050000000000000000000000000000000000000000";
    // EN: Send typing after the published terminal has both focus and a prompt.
    // RU: Начать ввод, когда показанный терминал получил фокус и приглашение.
    if (committed * !(phase - 8) * toolbarTerminalFocused * (toolbarTerminal.indexOf("; ") + 1)) {
        toolbarPhase = 9;
        desktopOutgoing = text + "mkdir /test; mkdir -p /test/nested/deep; echo 'Привет' | cat; cat missing; cat > received.txt";
    }
    if (committed * !(phase - 9) * (toolbarTerminal.indexOf("cat > received.txt") + 1)) {
        toolbarPhase = 10;
        desktopOutgoing = keyboard + "0d000000010000000000000000";
    }
    if (committed * !(phase - 10) * (toolbarTerminal.indexOf("\nПривет\n") + 1)
        * (toolbarTerminal.indexOf("cat: ") + 1)) {
        toolbarPhase = 11;
        var input = "проверка";
        if (!toolbarScrollbarResult[0] + !toolbarScrollbarResult[1]) {
            input = input + " scrollbar failure " + toolbarScrollbarResult.join(",");
        }
        desktopOutgoing = text + input;
    }
    if (committed * !(phase - 11) * (toolbarTerminal.indexOf("проверка") + 1)) {
        toolbarPhase = 12;
        desktopOutgoing = keyboard + "0d000000010000000000000000";
    }
    if (committed * !(phase - 12) * (toolbarTerminal.indexOf("проверка\n") + 1)) {
        toolbarPhase = 13;
        desktopOutgoing = keyboard + "11000000010000000000000000";
    }
    if (!(phase - 13) * !kind.indexOf("0001002d")) {
        toolbarPhase = 14;
        desktopOutgoing = keyboard + "44000000010000000000000000";
    }
}
