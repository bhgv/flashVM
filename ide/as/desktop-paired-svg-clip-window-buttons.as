// Copyright (c) 2026 bhgv
// EN: Paint source window action buttons.
// RU: Рисовать кнопки окна исходника.


// EN: Paint actions for either normal editing or an explicit close decision.
// RU: Нарисовать команды редактирования либо явного решения о закрытии.
paintDesktopClipButtons = function(draft) {
    var pane = draft.pane;
    if (!!pane * (!draft.buttonsDrawn + !!(draft.buttonsConfirm - !!draft.confirmClose))) {
        var wide = pane._hitWidth;
        var tall = pane._hitHeight;
        var buttons = pane.createEmptyMovieClip("buttons", 5);
        if (draft.debugSource) {
            var row = _root.paintDesktopSVGSceneRow(buttons, tall - 21, wide, [3], ["Close"]);
        } else {
            if (draft.debugEdit) {
                var row = _root.paintDesktopSVGSceneRow(buttons, tall - 21, wide, [3, 1], ["Cancel", "Apply"]);
            }
            if (draft.confirmClose) {
                if (draft.detached) {
                    var row = _root.paintDesktopSVGSceneRow(buttons, tall - 21, wide,
                        [7], ["Cancel"]);
                } else {
                    var row = _root.paintDesktopSVGSceneRow(buttons, tall - 21, wide,
                        [6, 7], ["Accept", "Cancel"]);
                }
            } else {
                if (!draft.debugEdit) {
                    var row = _root.paintDesktopSVGSceneRow(buttons, tall - 21, wide, [1, 3], ["Accept", "Cancel"]);
                }
            }
        }
        var maximize = _root.paintDesktopSVGSceneButton(buttons, 9, "□", [wide - 54, 3, 24, 19], false);
        var close = _root.paintDesktopSVGSceneButton(buttons, 4, "×", [wide - 27, 3, 24, 19], false);
        draft.buttonsDrawn = true;
        draft.buttonsConfirm = !!draft.confirmClose;
    }
};
