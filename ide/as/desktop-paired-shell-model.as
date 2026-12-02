// Copyright (c) 2026 bhgv
// EN: Keep the shell's editable line, scrollback and command history in its AS worker.
// RU: Хранить строку ввода shell, журнал и историю команд в потоке AS.


// EN: Attach terminal-only commands to a private line model. edit and move are
// its ordinary editor handlers. Return one input and output reducer.
// RU: Подключить команды терминала к частной строке. edit и move работают с ней.
// Вернуть обработчик ввода и вывода.
makeDesktopShellInput = function(line, edit, move) {
    return function(key) {
        var code = key[1];
        var control = key[2];
        if (!(code - 33) + !(code - 34)) {
            line.scroll = Math.max(0, Math.min(line.transcript.length, line.scroll + (1 - 2 * !(code - 34)) * 320));
        } else {
            if (line.running) {
                line.scroll = 0;
                if (!(code - 13)) {
                    line.sent = line.text + "\n";
                    if (line.text) {
                        var remembered = line.commands.push(line.text);
                        if (Math.max(0, line.commands.length - 32)) {
                            var removed = line.commands.shift();
                        }
                    }
                    line.transcript = (line.transcript + line.sent).substr(0 - 4096);
                    line.recalled = 0;
                    line.text = "";
                    line.limit = 0;
                    var cleared = line.move(0, false);
                } else {
                    if (control * !(code - 68) * !line.text.length) {
                        line.sent = "";
                        line.eof = true;
                        line.running = false;
                    } else {
                        if (!(code - 38) + !(code - 40)) {
                            if (!line.recalled) {
                                line.draft = line.text;
                            }
                            line.recalled = Math.max(0, Math.min(line.commands.length, line.recalled + 1 - 2 * !(code - 40)));
                            line.text = line.draft;
                            if (line.recalled) {
                                line.text = line.commands[line.commands.length - line.recalled];
                            }
                            line.limit = line.scalars(line.text, 0, line.text.length);
                            var recalled = line.move(line.text.length, false);
                        } else {
                            var insertion = key[4];
                            if (code + !Math.max(0, line.text.length + insertion.length - Math.abs(line.anchor - line.caret) - 512)) {
                                edit(code, control, key[3], insertion);
                                move(code, control, key[3]);
                            }
                        }
                    }
                }
            }
        }
    };
};


// EN: Project a bounded region of the transcript and active line for one TextField.
// RU: Вычислить ограниченную область журнала и строки ввода для одного TextField.
projectDesktopShell = function(line, sequence) {
    var past = line.transcript.substr(0, line.transcript.length - line.scroll);
    var visible = past;
    var active = line.running * !line.scroll;
    if (active) {
        visible = visible + line.text;
    }
    var first = visible.length;
    var row = Math.max(1, line.rows);
    while (row * first) {
        first = visible.lastIndexOf("\n", first - 1) + 1;
        if (first) {
            first = first - 1;
        }
        row = row - 1;
    }
    var prefix = Math.max(0, Math.min(past.length, first + !!first));
    var caret = 0 - 1;
    var anchor = 0 - 1;
    if (active) {
        var start = line.scalars(past, prefix, past.length);
        caret = start + line.scalars(line.text, 0, line.caret);
        anchor = start + line.scalars(line.text, 0, line.anchor);
    }
    return [sequence, visible.substr(prefix), anchor, caret, line.sent, line.eof];
};
