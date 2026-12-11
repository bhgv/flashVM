// Copyright (c) 2026 bhgv
// EN: Paint one reusable desktop file browser over the workspace.
// RU: Рисовать общий файловый диалог поверх рабочего пространства.


// EN: Draw the folder, navigable entries and the filename field for saving.
// RU: Нарисовать каталог, доступные записи и поле имени при сохранении.
paintDesktopFileDialog = function() {
    var dialog = desktopFileDialog;
    if (!!dialog * !!desktopFront) {
        if (!dialog.width) {
            dialog.width = Math.min(534, desktopFrontWidth - 24);
            dialog.height = Math.min(354, desktopFrontHeight - 24);
        }
        var width = dialog.width;
        var height = dialog.height;
        var panel = desktopFront.createEmptyMovieClip("fileDialog", 20);
        panel._x = Math.max(4, Math.floor((desktopFrontWidth - width) / 2));
        panel._y = Math.max(4, Math.floor((desktopFrontHeight - height) / 2));
        panel.box = [width, height, Math.max(4, Math.floor((height - 149 - 22 * dialog.swf) / 9))];
        var skin = _root.drawDesktopChromeItem(panel, 0, 57, [0, 0, width, height], 4, "", true);
        var paper = panel.createEmptyMovieClip("paper", 1);
        var title = _root.desktopCodeText(panel, "caption", 9, 10, 3, width - 24, 20, 16185078);
        title.text = dialog.title;
        if (dialog.target) {
            title.text = dialog.title + " · " + dialog.target;
        }
        var home = _root.paintDesktopSVGSceneButton(panel, 20, "Workspace", [9, 35, 83, 21], false);
        var parent = _root.paintDesktopSVGSceneButton(panel, 21, "Parent", [93, 35, 63, 21], false);
        var folder = panel.createTextField("folder", 2, 158, 36, width - 166, 20);
        var shownPath = dialog.folder;
        var visible = Math.max(10, Math.floor((width - 171) / 7));
        if (Math.max(0, shownPath.length - visible)) {
            shownPath = "…" + shownPath.substr(shownPath.length - visible + 1);
        }
        folder.text = shownPath;
        var button = (width - 18) / 3;
        var selected = !!dialog.rows[dialog.selected];
        var create = _root.paintDesktopSVGSceneButton(panel, 26, "New Folder", [9, 60, button, 20], false);
        var rename = _root.paintDesktopSVGSceneButton(panel, 27, "Rename", [9 + button, 60, button, 20], selected);
        var remove = _root.paintDesktopSVGSceneButton(panel, 28, "Delete", [9 + 2 * button, 60, button, 20], selected);
        var list = _root.paintDesktopSVGRect(panel.paper, 9, 85, width - 18, 9 * panel.box[2], 16777215);
        var drawn = _root.paintDesktopFileRows(dialog, panel);
        var footer = _root.paintDesktopFileFooter(dialog, panel);
        var shown = _root.presentDesktopEditor();
    }
};


// EN: Paint pagination, status and the current operation's controls.
// RU: Нарисовать страницы, состояние и действия текущей операции.
paintDesktopFileFooter = function(dialog, panel) {
    var width = panel.box[0];
    var height = panel.box[1];
    var status = panel.createTextField("notice", 3, 10, height - 62 - 22 * dialog.swf, width - 20, 17);
    status.text = dialog.status;
    if (!dialog.status * !dialog.rows.length) {
        status.text = "Empty folder";
    }
    var previous = _root.paintDesktopSVGSceneButton(panel, 22, "Previous", [9, height - 31, 65, 20], !!dialog.offset);
    var next = _root.paintDesktopSVGSceneButton(panel, 23, "Next", [76, height - 31, 47, 20], !!dialog.more);
    var cancel = _root.paintDesktopSVGSceneButton(panel, 24, "Cancel", [width - 145, height - 31, 65, 20], false);
    var action = "Open";
    if (dialog.save + !!dialog.edit) {
        action = "Save";
        if (dialog.swf * !dialog.edit) {
            var choiceWidth = (width - 18) / 2;
            var packed = _root.paintDesktopSVGSceneButton(panel, 29, "CWS (zlib)",
                [9, height - 69, choiceWidth, 20], !dialog.uncompressed);
            var plain = _root.paintDesktopSVGSceneButton(panel, 30, "FWS (uncompressed)",
                [9 + choiceWidth, height - 69, choiceWidth, 20], dialog.uncompressed);
        }
        var fieldWidth = width - 26;
        var border = _root.paintDesktopSVGRect(panel.paper, 9, height - 46, width - 18, 17, 13431008);
        var name = panel.createTextField("filename", 4, 12, height - 47, fieldWidth, 20);
        name.text = dialog.filename + "|";
        if (dialog.edit) {
            name.text = dialog.edit[2] + "|";
            action = ["Create", "Rename", "Delete"][dialog.edit[0] - 1];
            if (!(dialog.edit[0] - 3)) {
                name.text = "";
            }
        }
    } else {
        var filter = panel.createTextField("filter", 4, 12, height - 47, width - 26, 20);
        filter.text = "Type to filter";
        if (dialog.filter) {
            filter.text = "Filter: " + dialog.filter;
        }
    }
    if (dialog.confirmName * !dialog.edit) {
        action = "Replace";
    }
    var confirm = _root.paintDesktopSVGSceneButton(panel, 25, action, [width - 77, height - 31, 68, 20], true);
};


// EN: Paint complete row hit areas, marking folders and the selected name visually.
// RU: Нарисовать области строк и отметить каталоги и выделенное имя.
paintDesktopFileRows = function(dialog, panel) {
    var at = 0;
    var rows = dialog.rows;
    var width = panel.box[0] - 18;
    var step = panel.box[2];
    while (Math.max(0, rows.length - at)) {
        var row = rows[at];
        var y = 85 + at * step;
        var shade = 16185078 - 526344 * (at - 2 * Math.floor(at / 2));
        if (!(at - dialog.selected)) {
            shade = 13033215;
        }
        var item = _root.paintDesktopSVGRect(panel.paper, 9, y, width, step, shade);
        var label = panel.createTextField("row" + at, 40 + at, 15, y - 1, width - 10, step + 1);
        var marker = "    ";
        if (row[1]) {
            marker = "▸  ";
        }
        label.text = marker + row[0];
        at = at + 1;
    }
};
