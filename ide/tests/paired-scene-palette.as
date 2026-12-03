// Copyright (c) 2026 bhgv
// EN: Observe independent companion geometry and exact SVG editor retirement.
// RU: Проверить независимость геометрии палитры и закрытие её SVG-редактора.

scenePaletteTestTerminal = onTerminalEvent; // EN/RU: Stock dispatcher / штатный обработчик.
scenePaletteTestStep = 0;                    // EN/RU: Acknowledged step / подтверждённый шаг.
scenePaletteTestOther = 0;                   // EN/RU: Surviving SVG slot / оставшийся SVG-слот.


// EN: Verify that a pick on the stage resolves to its overlapping companion.
// RU: Проверить выбор палитры поверх области рисования её редактора.
function scenePaletteTestOverlap(editor) {
    desktopPointerX = 230;
    desktopPointerY = 215;
    var picked = _root.pickDesktopPane();
    var target = desktopPointerPane._desktopSceneOwner;
    return !!target * !(target.slot - editor.slot) * editor.pane.hitTest(230, 215, false);
}


// EN: Wait for the real SDL gestures, open a second SVG and close the first.
// RU: Дождаться настоящих жестов SDL, открыть второй SVG и закрыть первый.
onTerminalEvent = function() {
    var delay = _root.scenePaletteTestTerminal();
    var step = scenePaletteTestStep;
    var first = desktopSVG[1];
    var palette = first.scenePalette;
    if (desktopReady * !desktopOutgoing) {
        if (!step * !desktopDragQueue.length * !!palette * !(first.sceneTab - 2) *
            !(palette._x - 170) * !(palette._y - 180) * !(first.pane._x - 156) * !(first.pane._y - 106) *
            !!first.frame * !first.frame[6]) {
            if (_root.scenePaletteTestOverlap(first)) {
                var opened = desktopChromeCommands.push([1, 17, ""]);
                scenePaletteTestStep = 1;
                delay = 0;
            }
        }
        if (!(step - 1) * !(palette._x - 170) * !(palette._y - 180)) {
            var slot = desktopSVGActive;
            var other = desktopSVG[slot];
            if (!!other.frame * !!other.scenePalette._visible * !!(slot - 1) * !(other.sceneTab - 1)) {
                scenePaletteTestOther = slot;
                var close = desktopChromeCommands.push([2, 1, ""], [1, 8, ""]);
                scenePaletteTestStep = 2;
                delay = 0;
            }
        }
        if (!(step - 2) * !first * !!desktopSVG[scenePaletteTestOther].scenePalette._visible *
            !_root.desktopScenePaletteLayer().scene1) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
            scenePaletteTestStep = 3;
            delay = 0;
        }
    }
    return delay;
};
