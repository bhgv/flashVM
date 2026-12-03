// Copyright (c) 2026 bhgv
// EN: Keep tutorial navigation and language on the existing IDE Help window.
// RU: Хранить навигацию и язык уроков в существующем окне справки IDE.


// EN: Draw one tutorial control with the same button style as the tool shelf.
// RU: Нарисовать кнопку уроков в стиле команд полки инструментов.
desktopTutorialButton = function(view, depth, text, x, y, width, command, argument) {
    var button = _root.drawDesktopChromeItem(view, depth, depth, [x, y, width, 22], 1, text, false);
    button.tutorialCommand = [command, argument];
};


// EN: Compose one category page or one selected lesson into the borrowed Help pane.
// RU: Собрать страницу раздела либо выбранный урок в предоставленном окне справки.
paintDesktopTutorial = function(pane) {
    var old = pane.tutorial;
    if (old) {
        var removed = old.removeMovieClip();
    }
    var language = desktopTutorialLanguage;
    var title = "Tutorials";
    if (language) {
        title = "Уроки";
    }
    pane.caption.text = title;
    pane.body._visible = false;
    var view = pane.createEmptyMovieClip("tutorial", 10);
    var width = pane._hitWidth;
    var height = pane._hitHeight;
    var plate = _root.paintDesktopSVGRect(view, 2, 26, width - 4, height - 29, 16251647);
    var index = desktopTutorialCategory;
    var group = desktopTutorialCategories[index];
    var page = view.createEmptyMovieClip("page", 1);
    page._x = 12;
    page._y = 58;
    var room = Math.max(26, height - 87);
    var caption = group[language];
    var selected = desktopTutorialLesson;
    if (selected + 1) {
        var back = _root.desktopTutorialButton(view, 2, title, 8, 29, 85, "list", 0);
        desktopTutorialPageCount = _root.paintDesktopTutorialLesson(page, desktopTutorialPages[selected],
            width - 24, room, desktopTutorialPage, language);
    } else {
        var prev = _root.desktopTutorialButton(view, 3, "<", 8, 29, 24, "section", 0 - 1);
        var next = _root.desktopTutorialButton(view, 4, ">", width - 150, 29, 24, "section", 1);
        var label = _root.desktopTutorialText(view, 25, width - 184, caption, 12, 2243697);
        label._x = 39;
        label._y = 30;
        label._height = 23;
        var rows = Math.max(1, Math.floor(room / 24));
        desktopTutorialPageCount = Math.ceil(group[3] / rows);
        var first = rows * desktopTutorialPage;
        var row = 0;
        while (Math.max(0, rows - row) * Math.max(0, group[3] - first - row)) {
            var lesson = group[2] + first + row;
            var item = _root.desktopTutorialButton(view, 32 + row, desktopTutorialPages[lesson][language],
                12, 55 + row * 24, width - 24, "lesson", lesson);
            row = row + 1;
        }
    }
    var en = _root.desktopTutorialButton(view, 6, "EN", width - 116, 29, 32, "language", 0);
    var ru = _root.desktopTutorialButton(view, 7, "RU", width - 80, 29, 32, "language", 1);
    var close = _root.desktopTutorialButton(view, 8, "×", width - 42, 29, 32, "close", 0);
    var previous = _root.desktopTutorialButton(view, 9, "<", 12, height - 27, 38, "page", 0 - 1);
    var following = _root.desktopTutorialButton(view, 11, ">", width - 50, height - 27, 38, "page", 1);
    var counter = _root.desktopTutorialText(view, 24, 90,
        (desktopTutorialPage + 1) + " / " + Math.max(1, desktopTutorialPageCount), 11, 5143166);
    counter._x = Math.floor(width / 2) - 25;
    counter._y = height - 25;
    counter._height = 20;
};


// EN: Rebind to the ordinary Help pane after a desktop layout commit.
// RU: Перепривязаться к обычному окну справки после принятия раскладки IDE.
commitDesktopTutorial = function() {
    var pane = desktopStagedEditorClips[3];
    desktopTutorialPane = false;
    if (desktopTutorialMode * !!pane.body * pane._visible) {
        desktopTutorialPane = pane;
        var focused = desktopTutorialFocused + !(desktopStagedActive - 3);
        desktopTutorialFocused = !!focused;
        var shown = _root.paintDesktopTutorial(pane);
        if (Math.max(0, desktopTutorialPage - desktopTutorialPageCount + 1)) {
            desktopTutorialPage = 0;
            shown = _root.paintDesktopTutorial(pane);
        }
    }
};


// EN: Switch between tutorials and shortcuts locally when Help is already open.
// RU: Переключать уроки и шпаргалку локально, если окно справки открыто.
openDesktopHelpMode = function(tutorials) {
    desktopTutorialMode = tutorials;
    var pane = _root.desktopRootWindow(3);
    if (!!pane.body * pane._visible) {
        if (tutorials) {
            desktopTutorialPane = pane;
            desktopTutorialFocused = true;
            var shown = _root.paintDesktopTutorial(pane);
        } else {
            desktopTutorialPane = false;
            desktopTutorialFocused = false;
            var removed = pane.tutorial.removeMovieClip();
            pane.body._visible = true;
            pane.caption.text = "Help / Справка";
        }
        var raised = _root.raiseDesktopWindow(pane, false);
        var presented = _root.presentDesktopEditor();
    } else {
        var ticket = desktopChromeCommands.push([1, 6, ""]);
    }
};
