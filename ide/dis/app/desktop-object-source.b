# Copyright (c) 2026 bhgv
# EN: Bind each dialect editor to a scene owner and its checked MovieClip source.
# RU: Привязывать редактор каждого диалекта к владельцу сцены и исходнику MovieClip.

ObjectDraft: adt {
    editor, parent: chan of Idedeskpane->Request; # Exact owners / точные владельцы.
    parentslot, epoch, clip, serial, profile: int; # Document and clip identity / документ и клип.
    base: string; # Last accepted hex or "~" / последние принятые байты или "~".
};

objectdraft(desktop: ref DesktopState, slot: int): ref ObjectDraft
{
    draft := desktop.objectdrafts[slot-1];
    if (draft != nil && desktop.windows[slot-1] == draft.editor) {
        return draft;
    }
    desktop.objectdrafts[slot-1] = nil;
    return nil;
}

# EN: Open the clicked placement against the revision visible to the pointer.
# RU: Открыть выбранный экземпляр по ревизии, видимой указателю.
openobjectscript(desktop: ref DesktopState, event: ref Uibridge->Message)
{
    profile := event.second;
    if (profile == 5 && event.text == "") {
        draft := objectdraft(desktop, desktop.active);
        if (draft != nil && desktop.windows[draft.parentslot-1] == draft.parent) {
            focusobjectdraft(desktop, draft.parentslot);
        } else {
            objectnote(desktop, frametext(desktop, "The original scene has been closed.", "Исходная сцена закрыта."), 0);
        }
        return;
    }
    if (profile < 1 || profile > 8 || profile == 5 || len event.text != 40) {
        return;
    }
    codec := desktop.codec;
    bytes := array of byte event.text;
    (valid, parent) := codec->parseword(bytes, 0);
    (generationok, generation) := codec->parseword(bytes, 8);
    (revisionok, revision) := codec->parseword(bytes, 16);
    (xok, x) := codec->parseword(bytes, 24);
    (yok, y) := codec->parseword(bytes, 32);
    if (!valid || !generationok || !revisionok || !xok || !yok || parent < 1 ||
        parent > len desktop.windows || desktop.textids[parent-1] != generation ||
        desktop.windows[parent-1] == nil || desktop.shown[parent-1].kind != Idedeskpane->Vector) {
        return;
    }
    scene := desktop.windows[parent-1];
    panes := desktop.panes;
    if (profile == 4) {
        converted := panecall(scene, panes->VectorControl, "", ref Uibridge->Message(Uibridge->Request, 0,
            panes->MakeObjectClip, revision, x, y, ""));
        if (converted.status != Idecore->Ok) {
            objectnote(desktop, frametext(desktop, "Click an unlocked contour to create a MovieClip.",
                "Щёлкните по незаблокированному контуру, чтобы создать MovieClip."), 0);
        } else {
            objectnote(desktop, frametext(desktop, "MovieClip created. Save the SVG to write it to disk.",
                "MovieClip создан. Сохраните SVG."), 1);
        }
        return;
    }
    nested := profile >= 6;
    if (nested) {
        profile -= 5;
    }
    info := panecall(scene, panes->VectorControl, "", ref Uibridge->Message(Uibridge->Request, nested,
        panes->ReadObjectScript, revision, x, y, string profile));
    if (info.status != Idecore->Ok) {
        message := frametext(desktop, "Click a MovieClip or an unlocked vector contour.",
            "Щёлкните по MovieClip или незаблокированному векторному контуру.");
        if (info.status == Idecore->Conflict) {
            message = frametext(desktop, "The scene changed. Open the object's menu again.",
                "Сцена изменилась. Откройте меню объекта заново.");
        } else if (nested) {
            message = frametext(desktop, "Click artwork inside a visible MovieClip.",
                "Щёлкните по рисунку внутри видимого MovieClip.");
        }
        objectnote(desktop, message, 0);
        return;
    }
    (slot, created) := registerscript(desktop, parent, profile, info.transfer);
    if (slot != 0 && desktop.snapshotmode == "paired-as3") {
        slots := 0;
        if (created) {
            slots = 1 << (slot-1);
        }
        if (info.revision != revision) {
            slots |= 1 << (parent-1);
        } else if (!created) {
            # EN/RU: Reuse the published floating pane and its source worker.
            # Использовать показанное плавающее окно и его поток исходника.
            items := desktop.view.items;
            for (i := 0; i < len items; i++) {
                if (items[i].id == slot && items[i].parent == 1 && items[i].x != 65536) {
                    prior := desktop.view;
                    desktop.request.operation = desktop.desk->Select;
                    desktop.request.window = slot;
                    selected := deskcall(desktop.layout, desktop.request);
                    if (selected.status == desktop.desk->Ok) {
                        desktop.view = selected;
                        if (selected.zoom == prior.zoom) {
                            desktop.focusbase = event.flags;
                            if (selected.scroll != prior.scroll || selected.pan != prior.pan) {
                                desktop.viewportbase = event.flags;
                            }
                        }
                    }
                    break;
                }
            }
        }
        if (slots) {
            refreshpanes(desktop, slots);
        }
        desktop.refresh = 0;
    }
}


# EN: Open a checked script descriptor for parent in the ordinary dialect editor.
# Return its slot and whether it is new, or zeros on refusal. Clip zero binds serial to a frame.
# RU: Открыть проверенный скрипт родителя в штатном редакторе диалекта.
# Вернуть слот и признак нового окна или нули при отказе. Для нулевого клипа serial хранит кадр.
registerscript(desktop: ref DesktopState, parent, profile: int, descriptor: string): (int, int)
{
    scene := desktop.windows[parent-1];
    panes := desktop.panes;
    (unused, fields) := desktop.sys->tokenize(descriptor, "|");
    epoch := int hd fields;
    fields = tl fields;
    clip := int hd fields;
    fields = tl fields;
    serial := int hd fields;
    name := hd tl fields;
    saved := hd tl tl fields;
    if (!clip && desktop.lessonlanguage) {
        name = "Кадр " + string serial;
    }
    free := -1;
    for (i := 0; i < len desktop.windows; i++) {
        entry := objectdraft(desktop, i+1);
        if (entry != nil && entry.parent == scene && entry.epoch == epoch && entry.clip == clip &&
            entry.serial == serial && entry.profile == profile && entry.base == saved) {
            focusobjectdraft(desktop, i+1);
            return (i+1, 0);
        }
        if (free < 0 && desktop.windows[i] == nil) {
            free = i;
        }
    }
    if (free < 0) {
        objectnote(desktop, frametext(desktop, "Desktop window limit reached.", "Достигнут предел числа окон."), 0);
        return (0, 0);
    }
    initial := "";
    if (saved != "~") {
        initial = string as3unhex(saved);
        if (runhex(array of byte initial) != saved) {
            objectnote(desktop, frametext(desktop, "Invalid UTF-8 source.", "Неверная кодировка UTF-8."), 0);
            return (0, 0);
        }
    }
    owner := panes->startnotified(panes->Editor, "", initial, desktop.notices, free+1);
    if (owner == nil) {
        objectnote(desktop, frametext(desktop, "Cannot start the script editor.", "Не удалось открыть редактор кода."), 0);
        return (0, 0);
    }
    registered := mdicall(desktop.membership, desktop.mdirevision, Idemdi->Register, free+1, 3);
    if (registered.status != Idemdi->Ok) {
        panecall(owner, panes->Shutdown, "", nil);
        objectnote(desktop, frametext(desktop, "Cannot register the script editor.", "Не удалось зарегистрировать редактор кода."), 0);
        return (0, 0);
    }
    desktop.mdirevision = registered.revision;
    if (clip) {
        name += " AS" + string profile;
    }
    desktop.draftnames[free] = name + ".as" + string profile;
    desktop.families[free] = 3;
    desktop.windows[free] = owner;
    desktop.objectdrafts[free] = ref ObjectDraft(owner, scene, parent, epoch, clip, serial, profile, saved);
    focusobjectdraft(desktop, free+1);
    return (free+1, 1);
}

focusobjectdraft(desktop: ref DesktopState, slot: int)
{
    if (slot != desktop.active) {
        panefocuslost(desktop.windows[desktop.active-1], desktop.panes, desktop.codec);
        desktop.active = slot;
        desktop.control = 0;
        desktop.shift = 0;
    }
}

# EN: Validate the flushed revision. test selects apply, run, compile only or debug.
# Return one if the editor acquired a source diagnostic and should be revealed.
# RU: Проверить опубликованную ревизию. test задаёт применение, запуск, проверку или отладку.
# Вернуть единицу, если в редакторе появилась отметка ошибки и его нужно показать.
saveobjectscript(desktop: ref DesktopState, slot, revision, test: int): int
{
    draft := objectdraft(desktop, slot);
    if (draft == nil || desktop.windows[draft.parentslot-1] != draft.parent) {
        objectnote(desktop, frametext(desktop, "The original scene has been closed.", "Исходная сцена закрыта."), 0);
        return 0;
    }
    if (test == 3 && draft.profile != 2 && desktop.snapshotmode != "paired-as3") {
        objectnote(desktop, frametext(desktop, "Open the AS3 desktop to debug this scene script.",
            "Откройте рабочий стол AS3 для отладки этого скрипта сцены."), 0);
        return 0;
    }
    panes := desktop.panes;
    source := panecall(draft.editor, panes->FetchSource, "", nil);
    if (source.status != Idecore->Ok || source.revision != revision) {
        return 0;
    }
    (encoded, line, offset, length, error) := checkscripttext(desktop, source.transfer, draft.profile);
    if (error != "") {
        panecall(draft.editor, panes->MarkDiagnostic, error, ref Uibridge->Message(Uibridge->Request,
            1, line, revision, offset, length, ""));
        panecall(desktop.windows[1], panes->SetText, error, nil);
        return 1;
    }
    panecall(draft.editor, panes->MarkDiagnostic, "", nil);
    if (test == 2) {
        objectnote(desktop, frametext(desktop, "Script compiled.", "Скрипт скомпилирован."), 1);
        return 0;
    }
    operation := panes->ApplyObjectScript;
    first := draft.clip;
    if (!draft.clip) {
        operation = panes->ApplyFrameSource;
        first = draft.profile;
    }
    result := panecall(draft.parent, panes->VectorControl, "", ref Uibridge->Message(Uibridge->Request,
        0, operation, draft.epoch, first, draft.serial,
        string draft.profile + "|" + draft.base + "|" + encoded));
    if (result.status != Idecore->Ok) {
        objectnote(desktop, frametext(desktop, "Scene or source changed. Reopen the script.",
            "Сцена или код изменились. Откройте скрипт заново."), 0);
        return 0;
    }
    draft.base = encoded;
    panecall(draft.editor, panes->AcceptBoundSource, "",
        ref Uibridge->Message(Uibridge->Request, 0, 0, revision, 0, 0, ""));
    notice := frametext(desktop, "AS" + string draft.profile + " applied. Save the SVG to write it to disk.",
        "Код AS" + string draft.profile + " применён. Сохраните SVG.");
    if (!draft.clip) {
        notice = framesaved(desktop, draft.parentslot, draft.serial);
    }
    if (test == 1 || test == 3) {
        queuevectorpreview(desktop, draft.parentslot, result.revision, draft.profile, test == 3, result.path);
        return 0;
    }
    objectnote(desktop, notice, 1);
    return 0;
}

objectnote(desktop: ref DesktopState, note: string, accepted: int)
{
    panecall(desktop.windows[1], Idedeskpane->SetText, note, nil);
    if (len note > 512) {
        note = note[:512];
    }
    desktop.objectmessage = note;
    desktop.objectaccepted = accepted;
}
