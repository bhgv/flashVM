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
    if (desktopWelcome && desktopFront) {
        var screen = desktopFront.createEmptyMovieClip("welcome", 28);
        var width = desktopFrontWidth;
        var height = desktopFrontHeight;
        var wide = Math.min(484, width - 18);
        var left = Math.round((width - wide) / 2);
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
        var head = 66;
        if (height < 300) {
            head = 29;
        }
        var footer = 0;
        if (saved.length) {
            footer = 20;
        }
        var rows = 3 + saved.length;
        var step = Math.min(31, Math.max(12, Math.floor((height - head - footer - 4) / rows)));
        var top = Math.max(2, Math.floor((height - head - footer - rows * step) / 2));
        var shade = _root.paintDesktopSVGRect(screen, 0, 0, width, height, 1647409);
        var brand = _root.paintDesktopWelcomeBrand(screen, left, top, wide, head);
        var list = screen.createEmptyMovieClip("commands", 4);
        var titles = ["Create AS1", "Create AS2", "Create AS3", "Create Limbo", "Create Graphics", "Open", "Help", "Tutorials"];
        if (wide < 288) {
            titles = ["AS1", "AS2", "AS3", "Limbo", "Graphics", "Open", "Help", "Tutorials"];
        }
        var column = Math.floor(wide / 3);
        var at = 0;
        while (at < titles.length) {
            var x = left + (at % 3) * column;
            var y = top + head + Math.floor(at / 3) * step;
            var button = _root.paintDesktopWelcomeButton(list, at + 1, titles[at],
                [x, y, column - 4, step - 3], true);
            at = at + 1;
        }
        if (saved.length) {
            var y = top + head + 2 + 3 * step;
            var heading = _root.desktopCodeText(screen, "saved", 5, left, y, wide, 17, 14345931);
            heading.text = "Recently saved";
            var at = 0;
            while (at < saved.length) {
                var button = _root.paintDesktopWelcomeButton(list, 8 + saved[at][0], saved[at][1],
                    [left, y + 18 + at * step, wide - 4, step - 3], false);
                at = at + 1;
            }
        }
    }
};


// EN: Stack the signature under the mark unless the opening window is short.
// RU: Ставить подпись под вензелем, а в низком окне располагать рядом.
paintDesktopWelcomeBrand = function(screen, left, top, wide, height) {
    var markWidth = wide;
    var markSize = 37;
    var signatureLeft = left;
    var signatureTop = top + 44;
    var signatureWidth = wide;
    var signatureAlign = "center";
    if (height < 60) {
        markWidth = Math.floor(wide / 2);
        markSize = 20;
        signatureLeft = left + markWidth;
        signatureTop = top + 4;
        signatureWidth = wide - markWidth;
        signatureAlign = "left";
    }
    var mark = _root.desktopCodeText(screen, "monogram", 2, left, top, markWidth, 44, 15787697);
    var format = mark.getNewTextFormat();
    format.size = markSize;
    format.align = "center";
    var styled = mark.setNewTextFormat(format);
    mark.text = "ƑVM";
    var signature = _root.desktopCodeText(screen, "signature", 3, signatureLeft, signatureTop, signatureWidth, 20, 14345931);
    var format = signature.getNewTextFormat();
    format.align = signatureAlign;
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
    var text = _root.desktopCodeText(button, "label", 1, 6, Math.max(0, Math.floor((box[3] - 17) / 2)),
        box[2] - 12, 17, 15989241);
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
                if (hit > 8) {
                    var queued = desktopChromeCommands.push([8, hit - 8, ""]);
                } else {
                    var actions = [29, 30, 31, 28, 17];
                    var queued = desktopChromeCommands.push([1, actions[hit - 1], ""]);
                }
            }
        }
        var presented = _root.presentDesktopEditor(false, true);
    }
    return hostInput.accept();
};
