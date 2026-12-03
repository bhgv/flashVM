// Copyright (c) 2026 bhgv
// EN: Route a floating scene palette's contacts without touching the stage.
// RU: Направлять события плавающей палитре без вмешательства в лист рисунка.


// EN: Pick the frontmost companion after the menu and before document windows.
// RU: Найти переднюю палитру после меню и до окон документов.
pickDesktopScenePalette = function() {
    var dialog = !!desktopFront.getInstanceAtDepth(7).item57 + !!_root.desktopLayer(desktopFront, 5).item55;
    if (!desktopPointerPane * !desktopMenuOpen * !dialog) {
        var layer = _root.desktopScenePaletteLayer();
        var depth = layer.getChildDepthAtPoint(desktopPointerX, desktopPointerY);
        if (depth) {
            desktopPointerPane = layer.getInstanceAtDepth(depth);
        }
    }
};


// EN: Move the exact editor's palette by a captured offset in desktop pixels.
// RU: Переносить палитру конкретного редактора с захваченным смещением в пикселях.
dragDesktopScenePalette = function(editor, contact, x, y) {
    var palette = editor.scenePalette;
    var width = desktopFrontWidth;
    var height = desktopFrontHeight;
    if (desktopResizePending) {
        width = desktopResizeWidth;
        height = desktopResizeHeight;
    }
    var moved = _root.moveDesktopScenePalette(palette, x - contact.x, y - contact.y, width, height);
    editor.scenePalettePosition = [palette._x, palette._y];
    if (desktopScenePalettesDirty) {
        var shown = _root.presentDesktopEditor();
    }
};


// EN: Capture title, button and timeline gestures through their own release.
// A button requires a matching release in the owner palette.
// RU: Захватывать жесты заголовка, кнопок и таймлайна до их отпускания.
// Команде кнопки требуется совпадающее отпускание в своей палитре.
routeDesktopScenePalettePointer = function(kind, code, phase, x, y) {
    var held = desktopScenePaletteContact;
    var consumed = false;
    if (held) {
        var editor = held[0];
        var matching = !(kind - held[1]) * !(code - held[2]);
        var cancelled = !(kind - 8) * !(code - 6);
        var release = !(phase - 3);
        var available = !editor.closed * !!editor.scenePalette._visible;
        if (matching * available * held.drag) {
            var moved = _root.dragDesktopScenePalette(editor, held, x, y);
        }
        if (matching * available * !!held.scrub * !held.keyFrame * !editor.frameDraft) {
            var sought = _root.moveDesktopSVGTimelineScrub(editor, held, x);
        }
        var target = desktopPointerPane._desktopSceneOwner;
        var overPalette = !!target * !(target.slot - editor.slot);
        if (matching * available * !!held.keyFrame * !held.keyCancelled * !editor.frameDraft *
            !editor.sceneTesting) {
            var retimed = _root.moveDesktopSVGKeyDrag(editor, held, x, y, release, overPalette);
        }
        if (cancelled + matching * release) {
            var cleared = _root.cancelDesktopSVGKeyDrag(editor, held);
            desktopScenePaletteContact = false;
            if (!cancelled * available * !!held.command * !editor.frameDraft * !editor.objectIdEdit.pending *
                overPalette) {
                if (!(held.command - _root.desktopSVGSceneHit(editor, x, y))) {
                    var closed = _root.closeDesktopSVGId(editor);
                    if (!(held.command - 51)) {
                        var tapped = _root.tapDesktopLibraryClip(editor, x, y, hostInput.get("timeMs"));
                    } else {
                        var pressed = _root.pressDesktopSVGScene(editor, held.command);
                    }
                }
            }
        }
        consumed = !!(matching + cancelled);
    } else {
        var editor = desktopPointerPane._desktopSceneOwner;
        if (!!editor * !desktopEditorInputHeld * !desktopSVGContact * !desktopSVGRelease *
            !desktopSVGMoviePress * !desktopFrameDraftPointer * !desktopEditorPointer * !desktopChromeCapture) {
            var primary = !(kind - 2) * !(code - 1) * !(phase - 2) +
                !(kind - 8) * !(code - 2) * !(phase - 1);
            if (primary) {
                var focus = _root.focusDesktopSVG(editor);
                var palette = editor.scenePalette;
                var contact = [editor, kind, code];
                contact.x = x - palette._x;
                contact.y = y - palette._y;
                contact.drag = !Math.max(0, contact.y - 24);
                if (!contact.drag * !!editor.frame * !editor.frameDraft) {
                    contact.command = _root.desktopSVGSceneHit(editor, x, y);
                    var scrubbed = _root.beginDesktopSVGTimelineScrub(editor, contact, x);
                }
                desktopScenePaletteContact = contact;
            }
            if (!(kind - 3) * !!editor.frame * !(editor.sceneTab - 2) * !editor.frameDraft *
                !hostInput.get("control")) {
                var wheel = hostInput.get("wheel");
                if (wheel) {
                    var scrolled = _root.scrollDesktopSVGTimelineLayers(editor, 1 - 2 * !!Math.max(0, wheel));
                    if (scrolled) {
                        var painted = _root.paintDesktopSVGScenePanel(editor);
                        var shown = _root.presentDesktopEditor();
                    }
                }
            }
            consumed = true;
        }
    }
    if (consumed) {
        consumed = hostInput.accept();
    }
    return consumed;
};
