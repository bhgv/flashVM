// Copyright (c) 2026 bhgv
// EN: Present the paired IDE's cold-start choices and saved-file shortcuts.
// RU: Показывать стартовый экран парной IDE и ярлыки сохранённых файлов.

desktopWelcome = false;


// EN: Fit the monogram, launch commands and saved-file list to the stage.
// RU: Вписать в сцену вензель, команды запуска и список сохранённых файлов.
paintDesktopWelcome = function() {
    var old = desktopFront.welcome;
    if (old) {
        var removed = old.removeMovieClip();
    }
    if (desktopWelcome && desktopFront && (!desktopCrashReport || desktopCrashReport.closed)) {
        var screen = desktopFront.createEmptyMovieClip("welcome", 28);
        var width = desktopFrontWidth;
        var height = desktopFrontHeight;
        var wide = Math.max(306, Math.min(484, Math.floor(width / 3)));
        var left = 5;
        var labels = desktopRecentLabels.split("\n");
        var saved = [];
        var at = 0;
        while (at < 5 && at < labels.length) {
            var name = labels[at].substr(3);
            if (name && name != "(empty)") {
                var added = saved.push([at + 1, name]);
            }
            at = at + 1;
        }
        var head = 77;
        var footer = 0;
        if (saved.length) {
            footer = 19 + saved.length * 19;
        }
        var tall = head + 3 * 22 + footer + 4;
        var scale = Math.min(1, Math.min(width / (3 * wide), height / (3 * tall)));
        screen._x = Math.floor((width - wide * scale) / 2);
        screen._y = Math.floor((height - tall * scale) / 2);
        screen._xscale = scale * 100;
        screen._yscale = scale * 100;
        var border = _root.paintDesktopSVGRect(screen, 0, 0, wide, tall, 5399174);
        var fill = _root.paintDesktopSVGRect(screen, 1, 1, wide - 2, tall - 2, 1647409);
        var title = _root.paintDesktopSVGRect(screen, 1, 1, wide - 2, 19, 3688546);
        var brand = _root.paintDesktopWelcomeBrand(screen, left, 20, wide - 2 * left);
        var list = screen.createEmptyMovieClip("commands", 4);
        var close = _root.paintDesktopWelcomeButton(list, 14, "×", [wide - 21, 1, 20, 19], true);
        var titles = ["Create AS1", "Create AS2", "Create AS3", "Create Limbo", "Create Graphics", "Open", "Help", "Tutorials"];
        var column = Math.floor((wide - 2 * left) / 3);
        var at = 0;
        while (at < titles.length) {
            var x = left + (at % 3) * column;
            var y = head + Math.floor(at / 3) * 22;
            var button = _root.paintDesktopWelcomeButton(list, at + 1, titles[at],
                [x, y, column - 3, 19], true);
            at = at + 1;
        }
        if (saved.length) {
            var y = head + 3 * 22;
            var heading = _root.desktopCodeText(screen, "saved", 5, left, y, wide - 2 * left, 17, 14345931);
            heading.text = "Recently saved";
            var at = 0;
            while (at < saved.length) {
                var button = _root.paintDesktopWelcomeButton(list, 8 + saved[at][0], saved[at][1],
                    [left, y + 18 + at * 19, wide - 2 * left, 17], false);
                at = at + 1;
            }
        }
    }
};


// EN: Place the signature beside the monogram in the compact welcome window.
// RU: Разместить подпись рядом с вензелем в компактном приветственном окне.
paintDesktopWelcomeBrand = function(screen, left, top, wide) {
    var markWidth = Math.min(179, Math.floor(wide * 0.62));
    var mark = screen.createEmptyMovieClip("monogram", 2);
    mark._x = left + Math.floor((wide - markWidth - 44) / 2);
    mark._y = top;
    var painted = _root.drawWelcomeLogo(mark, markWidth, 56);
    var signature = _root.desktopCodeText(screen, "signature", 3, mark._x + markWidth + 4, top + 21, 44, 19, 14345931);
    var format = signature.getNewTextFormat();
    format.align = "left";
    var styled = signature.setNewTextFormat(format);
    signature.text = "bhgv";
};


// EN: Paint one welcome action and its complete hit area.
// RU: Нарисовать одну команду приветствия и её полную область нажатия.
paintDesktopWelcomeButton = function(list, id, label, box, launch) {
    var button = list.createEmptyMovieClip("choice" + id, id);
    button._x = box[0];
    button._y = box[1];
    button._hitWidth = box[2];
    button._hitHeight = box[3];
    var border = 3884637;
    var background = 2503743;
    if (launch) {
        border = 5399174;
        background = 3688546;
    }
    var filled = _root.paintDesktopSVGRect(button, 0, 0, box[2], box[3], border);
    var filled = _root.paintDesktopSVGRect(button, 1, 1, box[2] - 2, box[3] - 2, background);
    var pad = Math.min(6, Math.floor(box[2] / 8));
    var text = _root.desktopCodeText(button, "label", 1, pad, Math.max(0, Math.floor((box[3] - 17) / 2)),
        box[2] - 2 * pad, 17, 15989241);
    var format = text.getNewTextFormat();
    if (box[3] < 15) {
        format.size = 9;
    }
    if (launch) {
        format.align = "center";
    }
    var styled = text.setNewTextFormat(format);
    text.text = label;
};


// EN: Consume pointer input while the launch screen owns the stage.
// RU: Принимать указатель, пока сценой владеет стартовый экран.
routeDesktopWelcome = function(kind, code, phase, x, y) {
    var press = (kind == 2 && code == 1 && phase == 2) || (kind == 8 && code == 2 && phase == 1);
    var hit = 0;
    if (press) {
        hit = desktopFront.welcome.commands.getChildDepthAtPoint(x, y);
    }
    if (hit) {
        desktopWelcome = false;
        var drawn = _root.paintDesktopWelcome();
        if (hit == 6) {
            var opened = _root.openDesktopFileDialog("Open", "", false, "", function(path) {
                if (path) {
                    var sent = desktopChromeCommands.push([7, 0, path]);
                } else {
                    desktopWelcome = true;
                    var redrawn = _root.paintDesktopWelcome();
                }
            });
        } else {
            if (hit == 7 || hit == 8) {
                desktopTutorialMode = hit == 8;
                var queued = desktopChromeCommands.push([2, 3, ""]);
            } else {
                if (hit > 8 && hit < 14) {
                    var queued = desktopChromeCommands.push([8, hit - 8, ""]);
                } else {
                    if (hit <= 5) {
                        var actions = [29, 30, 31, 28, 17];
                        var queued = desktopChromeCommands.push([1, actions[hit - 1], ""]);
                    }
                }
            }
        }
        var presented = _root.presentDesktopEditor(false, true);
    }
    return hostInput.accept();
};


// EN: Close the welcome window without opening a document when Escape is pressed.
// RU: Закрыть приветственное окно по Escape без открытия документа.
dismissDesktopWelcome = function() {
    desktopWelcome = false;
    var drawn = _root.paintDesktopWelcome();
    var shown = _root.presentDesktopEditor(false, true);
};
