// Copyright (c) 2026 bhgv
// EN: Validate and change the persistent names of worker-owned SVG objects.
// RU: Проверять и менять постоянные имена объектов в потоке SVG.


// EN: Attach exact name lookup and transactional renaming to the borrowed model.
// RU: Подключить точный поиск имён и атомарное переименование к модели.
desktopSVGNames = function(model) {
    // EN: Check name in the current array, skipping the replacement index except.
    // RU: Проверить имя в текущем массиве, пропустив индекс заменяемой фигуры except.
    model.hasObjectId = function(name, except) {
        var index = 0;
        var exists = false;
        while (name.length * !exists * Math.max(0, model.shapes.length - index)) {
            var old = model.shapes[index][6];
            if (!!old * (index - except)) {
                exists = !(old.length - name.length) * !old.indexOf(name);
            }
            index = index + 1;
        }
        return exists;
    };

    // EN: Change the named object at render identity. Return an empty string on success.
    // RU: Сменить имя фигуры по ID отображения. При успехе вернуть пустую строку.
    model.nameObject = function(identity, name) {
        var index = 0;
        var shapes = model.shapes;
        while (Math.max(0, shapes.length - index) * (shapes[index][5] - identity)) {
            index = index + 1;
        }
        var letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_";
        var following = letters + "0123456789.-";
        var at = 0;
        var valid = !Math.max(0, name.length - 64);
        if (name.length) {
            valid = valid * !!(letters.indexOf(name.charAt(0)) + 1);
        }
        while (valid * Math.max(0, name.length - at)) {
            valid = !!(following.indexOf(name.charAt(at)) + 1);
            at = at + 1;
        }
        var error = "";
        if (!Math.max(0, shapes.length - index)) {
            error = "Object changed. Select it again.";
        } else {
            if (!valid) {
                error = "Start with a letter or _. Use A-Z, a-z, 0-9, _, - or .";
            } else {
                if (model.hasObjectId(name, index)) {
                    error = "This ID is already in use.";
                } else {
                    var shape = shapes[index];
                    var old = shape[6];
                    if (!old) {
                        old = "";
                    }
                    if (Math.abs(old.length - name.length) + !!old.indexOf(name)) {
                        var renamed = shape.slice();
                        renamed[6] = name;
                        var list = shapes.slice();
                        list[index] = renamed;
                        var saved = model.commit(list);
                        if (!saved) {
                            error = "Could not save this object ID.";
                        }
                    }
                }
            }
        }
        return error;
    };
};
