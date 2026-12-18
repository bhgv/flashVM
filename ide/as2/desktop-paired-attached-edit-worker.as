// Copyright (c) 2026 bhgv
// EN: Keep the editable source baseline on the ordinary editor worker.
// RU: Хранить исходное состояние правки в штатном потоке редактора.


// EN: Retain the exact source and selection without copying it to the UI owner.
// RU: Сохранить исходник и выделение без пересылки текста владельцу интерфейса.
editDesktopAttachedSource = function(model, next, project, navigate) {
    var action = next[1];
    var position = [model.text, model.anchor, model.caret, model.line, model.change];
    var result = false;
    if (action == "openAttachedEdit") {
        model.attachedBaseline = position;
        result = navigate(model, [next[0], "centerLine", next[2]], project);
    }
    if (action == "freezeAttachedEdit") {
        model.attachedCandidate = position;
        model.frozen = model.text;
        result = [next[0], "frozen", model.frozen.length, model.scalars(model.frozen, 0, model.anchor),
            model.scalars(model.frozen, 0, model.caret), model.change];
    }
    if (action == "acceptAttachedEdit") {
        model.attachedBaseline = model.attachedCandidate;
        model.attachedCandidate = false;
        result = project(model, next[0]);
    }
    if (action == "cancelAttachedEdit") {
        var original = model.attachedBaseline;
        if (original) {
            if (model.text != original[0]) {
                var replaced = model.replace(0, model.text.length, original[0], false);
            }
            model.anchor = original[1];
            var moved = model.move(original[2], true);
            var restored = model.scrollTo(original[3]);
        }
        model.attachedBaseline = false;
        model.attachedCandidate = false;
        result = project(model, next[0]);
        result[8] = original[4];
    }
    return result;
};
