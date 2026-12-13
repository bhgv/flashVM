// Copyright (c) 2026 bhgv
// EN: Route a floating scene palette's contacts without touching the stage.
// RU: Направлять события плавающей палитре без вмешательства в лист рисунка.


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
    var point = _root.desktopCodeLocal(palette._parent, x, y);
    var moved = _root.moveDesktopScenePalette(palette, point.x - contact.x, point.y - contact.y, width, height);
    editor.scenePalettePosition = [palette._x, palette._y];
    if (desktopScenePalettesDirty) {
        var shown = _root.presentDesktopEditor();
    }
};


// EN: Admit one title capture or a palette-local command after the initial press.
// RU: Захватить заголовок либо команду палитры после начального нажатия.
pressDesktopScenePalette = function(editor, kind, code, x, y) {
    var palette = editor.scenePalette;
    var contact = [editor, kind, code];
    var point = _root.desktopCodeLocal(palette, x, y);
    contact.x = point.x;
    contact.y = point.y;
    contact.drag = contact.y <= 24;
    var nativeDrag = false;
    if (contact.drag) {
        nativeDrag = _root.startDesktopFloatingDrag(palette, x, y, 0);
        if (nativeDrag) {
            desktopActiveDrag.scenePalette = editor;
        }
    }
    if (!nativeDrag) {
        var focus = _root.focusDesktopSVG(editor);
        if (!contact.drag * !!editor.frame * !editor.frameDraft) {
            contact.command = _root.desktopSVGSceneHit(editor, x, y);
            var scrubbed = _root.beginDesktopSVGTimelineScrub(editor, contact, x);
        }
        desktopScenePaletteContact = contact;
    }
    return nativeDrag;
};


// EN: Capture title, button and timeline gestures through their own release.
// A button requires a matching release in the owner palette.
// RU: Захватывать жесты заголовка, кнопок и таймлайна до их отпускания.
// Команде кнопки требуется совпадающее отпускание в своей палитре.
routeDesktopScenePalettePointer = function(kind, code, phase, x, y) {
    var held = desktopScenePaletteContact;
    var consumed = false;
    var nativeDrag = false;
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
        if (matching * available * !!held.keyFrame * !held.keyCancelled * !editor.frameDraft) {
            var retimed = _root.moveDesktopSVGKeyDrag(editor, held, x, y, release, overPalette);
        }
        if (cancelled + matching * release) {
            var cleared = _root.cancelDesktopSVGKeyDrag(editor, held);
            desktopScenePaletteContact = false;
            if (!cancelled * available * !!held.command * !editor.frameDraft * !editor.objectIdEdit.pending *
                overPalette) {
                if (!(held.command - _root.desktopSVGSceneHit(editor, x, y))) {
                    var closed = _root.closeDesktopSVGId(editor);
                    var pressed = _root.pressDesktopSVGScene(editor, held.command);
                    if (editor.sceneTab == 3 && held.command - desktopSVGSceneLibraryID == editor.librarySlot) {
                        var tapped = _root.tapDesktopLibraryClip(editor, x, y, hostInput.get("timeMs"));
                    }
                }
            }
        }
        consumed = !!(matching + cancelled);
    } else {
        var editor = desktopPointerPane._desktopSceneOwner;
        if (!!editor * !desktopEditorInputHeld * !desktopSVGContact * !desktopSVGRelease *
            !desktopSVGMoviePress * !desktopClipPointer * !desktopEditorPointer * !desktopChromeCapture) {
            var primary = !(kind - 2) * !(code - 1) * !(phase - 2) +
                !(kind - 8) * !(code - 2) * !(phase - 1);
            if (primary) {
                nativeDrag = _root.pressDesktopScenePalette(editor, kind, code, x, y);
            }
            if (kind == 3 && editor.frame && editor.sceneTab <= 3 && !editor.frameDraft &&
                !hostInput.get("control")) {
                var wheel = hostInput.get("wheel");
                if (wheel) {
                    var delta = 1;
                    if (wheel > 0) {
                        delta = 0 - 1;
                    }
                    var scrolled = false;
                    if (editor.sceneTab == 2 && editor.timelineGridMode) {
                        scrolled = _root.scrollDesktopSVGTimelineLayers(editor, delta);
                    } else {
                        scrolled = _root.scrollDesktopSVGSceneList(editor, delta);
                    }
                    if (scrolled) {
                        var painted = _root.paintDesktopSVGScenePanel(editor);
                        var shown = _root.presentDesktopEditor();
                    }
                }
            }
            consumed = true;
        }
    }
    if (consumed * !nativeDrag) {
        consumed = hostInput.accept();
    }
    return consumed + nativeDrag;
};
