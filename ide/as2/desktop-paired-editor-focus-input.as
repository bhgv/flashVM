// Copyright (c) 2026 bhgv
// EN: Route keys between welcome, modal controls and the focused document.
// RU: Направлять клавиши к приветствию, модальным контролам и активному документу.


// EN/RU: Route one admitted key by local focus / Направить принятую клавишу по локальному фокусу.
dispatchDesktopFocusedKey = function(kind, code, phase, text, control) {
    if (kind == 1 && code == 16) {
        desktopEditorShift = !!phase;
    }
    var confirming = !!desktopFront.getInstanceAtDepth(desktopDialogLayerDepth).item151;
    var consumed = desktopWelcome || confirming;
    if (confirming && kind == 1 && code == 27 && phase) {
        var cancelled = _root.queueDesktopEditorKey(code, phase, false, false);
    }
    if (desktopWelcome && kind == 1 && code == 27 && phase) {
        var closed = _root.dismissDesktopWelcome();
    }
    var terminal = _root.activeDesktopShell();
    var svg = _root.activeDesktopSVG();
    consumed = consumed || (!desktopFileDialog && !desktopMenuOpen &&
        (_root.handleDesktopDebugConditionKey(kind, code, phase, text, control) ||
        _root.handleDesktopSymbolSearchKey(kind, code, phase, text, control)));
    if (!consumed) {
        consumed = _root.handleDesktopReferenceKey(kind, code, phase, text, control);
    }
    if (!consumed && desktopFileDialog) {
        consumed = _root.handleDesktopFileKey(kind, code, phase, text, control);
    }
    if (!consumed && !desktopFileDialog) {
        if (desktopLibraryRemoval) {
            consumed = _root.handleDesktopLibraryRemovalKey(kind, code, phase);
        } else {
            if (kind == 1 && code == 79 && phase && control && !desktopField && !desktopClipMenu) {
                var opened = _root.openDesktopWorkspaceFile();
                consumed = true;
            }
        }
        if (!consumed && !desktopLibraryRemoval) {
            consumed = _root.handleDesktopAttachedMovieKey(kind, code, phase, control);
        }
        if (!consumed && !desktopLibraryRemoval && !terminal && !desktopClipFocus.debugSource &&
            !desktopAttachedMovieKeyNote) {
            consumed = _root.handleDesktopMovieDebugKey(svg, kind, code, phase, control);
        }
        if (!consumed && !desktopLibraryRemoval) {
            consumed = _root.dispatchDesktopCodeToolKey(terminal, svg, kind, code, phase, control);
            if (!consumed) {
                consumed = _root.dispatchDesktopEditorFocus(terminal, svg, kind, code, phase, text, control);
            }
        }
    }
    return consumed;
};
