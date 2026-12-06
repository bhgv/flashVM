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


// EN: Project the stable transcript separately from the active prompt and input.
// Selection is relative to the input TextField and counts Unicode scalars.
// RU: Передать устойчивый журнал отдельно от приглашения и строки ввода.
// Выделение считается в символах относительно TextField ввода.
projectDesktopShell = function(line, sequence) {
    var past = line.transcript;
    var input = "";
    var caret = 0 - 1;
    var anchor = 0 - 1;
    if (line.running) {
        if (line.transcript.indexOf(line.projectedPast) + Math.abs(line.transcript.length - line.projectedPast.length)) {
            line.projectedPast = line.transcript;
            var split = line.transcript.lastIndexOf("\n") + 1;
            line.prompt = line.transcript.substr(split);
            line.promptScalars = line.scalars(line.prompt, 0, line.prompt.length);
            line.completed = line.transcript.substring(0, Math.max(0, split - 1));
        }
        past = line.completed;
        input = line.prompt + line.text;
        caret = line.promptScalars + line.scalars(line.text, 0, line.caret);
        anchor = caret;
        if (line.anchor - line.caret) {
            anchor = line.promptScalars + line.scalars(line.text, 0, line.anchor);
        }
    }
    return [sequence, past, anchor, caret, line.sent, line.eof, input];
};
