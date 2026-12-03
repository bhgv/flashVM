// Copyright (c) 2026 bhgv
// EN: Keep the shell's editable line, transcript and command recall in its AS worker.
// RU: Хранить строку ввода shell, журнал и историю команд в потоке AS.


// EN: Attach terminal-only commands to a private line model. edit and move
// operate on that same model. Each Enter publishes exactly one complete line.
// RU: Подключить команды терминала к части строки. edit и move работают с той
// же моделью. Каждое Enter публикует ровно одну готовую строку.
makeDesktopShellInput = function(line, edit, move) {
    return function(key) {
        var code = key[1];
        var control = key[2];
        if (line.running) {
            if (!(code - 13)) {
                line.sent = line.text + "\n";
                if (line.text) {
                    var remembered = line.commands.push(line.text);
                    if (Math.max(0, line.commands.length - 32)) {
                        var removed = line.commands.shift();
                    }
                }
                line.transcript = (line.transcript + line.sent).substr(0 - 4096);
                line.transcriptDirty = true;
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
    };
};


// EN: Keep the complete retained transcript in the TextField's Unicode budget.
// The owner uses real wrapped rows for scrolling. Caret indices count scalars.
// RU: Уложить весь сохранённый журнал в лимит Unicode TextField. Владелец
// прокручивает реальные строки с переносами. Индексы каретки считаются в символах.
projectDesktopShell = function(line, sequence) {
    var past = line.transcript;
    var input = "";
    if (line.running) {
        input = line.text;
    }
    var start = Math.max(0, past.length + input.length - 4096);
    start = start + line.low(past.charCodeAt(start)) * Math.max(0, Math.min(1, past.length - start));
    var caret = 0 - 1;
    var anchor = 0 - 1;
    if (line.running) {
        // EN: Recount the transcript only after output or Enter. As typing
        // shifts the retained prefix, inspect only the characters it crosses.
        // RU: Пересчитать журнал только после вывода или Enter. При вводе
        // учитывать лишь символы, через которые сдвигается начало журнала.
        if (line.transcriptDirty) {
            line.transcriptScalars = line.scalars(past, 0, past.length);
            line.transcriptStart = 0;
            line.transcriptDirty = false;
        }
        if (start - line.transcriptStart) {
            var first = Math.min(start, line.transcriptStart);
            var last = Math.max(start, line.transcriptStart);
            var direction = 2 * !(start - first) - 1;
            line.transcriptScalars = line.transcriptScalars + direction * line.scalars(past, first, last);
            line.transcriptStart = start;
        }
        caret = line.transcriptScalars + line.scalars(input, 0, line.caret);
        anchor = caret;
        if (line.anchor - line.caret) {
            anchor = line.transcriptScalars + line.scalars(input, 0, line.anchor);
        }
    }
    return [sequence, past.substr(start) + input, anchor, caret, line.sent, line.eof];
};
