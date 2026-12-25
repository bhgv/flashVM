# Copyright (c) 2026 bhgv
# EN: Bind each dialect editor to a scene owner and its checked MovieClip source.
# RU: Привязывать редактор каждого диалекта к владельцу сцены и исходнику MovieClip.

ObjectDraft: adt {
    editor, parent: chan of Idedeskpane->Request; # Exact owners / точные владельцы.
    parentslot, epoch, clip, serial, profile: int; # Document and clip identity / документ и клип.
    frame: int;       # Frame caption or clip exposure offset / номер в заголовке или смещение клипа.
    location: string; # Exact instance chain / точная цепочка экземпляра.
    base: string; # Last accepted hex or "~" / последние принятые байты или "~".
    deferred, revision: int; # Apply mode and frozen source revision while fitting / режим и ревизия исходника при расчёте.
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
    waitingbrush := len event.text == 48 && desktop.snapshotmode == "paired-as3" && profile >= 1 && profile <= 3;
    if (profile < 1 || profile > 8 || profile == 5 || (len event.text != 40 && !waitingbrush)) {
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
    if (waitingbrush) {
        (valid, token) := codec->parseword(bytes, 40);
        if (valid && token > 0) {
            # EN/RU: Reserve a source editor without asking the scene to fit or hit-test.
            # Открыть редактор, не запрашивая расчёт и поиск фигуры у сцены.
            registerscript(desktop, parent, profile, 0, "0|-1|" + string token + "|" +
                frametext(desktop, "Brush", "Мазок") + "|~");
        }
        return;
    }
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
    (slot, created) := registerscript(desktop, parent, profile, 0, info.transfer);
    if (slot != 0 && desktop.snapshotmode == "paired-as3") {
        slots := 0;
        if (created) {
            slots = 1 << (slot-1);
        }
        if (info.revision != revision) {
            slots |= 1 << (parent-1);
        }
        if (slots) {
            refreshpanes(desktop, slots);
        }
        desktop.refresh = 0;
    }
}


# EN: Open a checked script descriptor for parent in the ordinary dialect editor.
# Return its slot and whether it is new, or zeros on refusal. Clip zero carries a stable frame token.
# RU: Открыть проверенный скрипт родителя в штатном редакторе диалекта.
# Вернуть слот и признак нового окна или нули при отказе. Для нулевого клипа serial хранит устойчивую привязку кадра.
registerscript(desktop: ref DesktopState, parent, profile, frame: int, descriptor: string): (int, int)
{
    scene := desktop.windows[parent-1];
    panes := desktop.panes;
    (line, tail) := tabsplit(descriptor, '\n');
    (unused, fields) := desktop.sys->tokenize(line, "|");
    epoch := int hd fields;
    fields = tl fields;
    clip := int hd fields;
    fields = tl fields;
    serial := int hd fields;
    name := hd tl fields;
    saved := hd tl tl fields;
    location := "";
    if (clip && tail != "") {
        (number, route) := tabsplit(tail[1:], '\n');
        frame = int number;
        if (route != "") {
            location = route[1:];
        }
    }
    if (!clip && desktop.lessonlanguage) {
        name = "Кадр " + string frame;
    }
    free := -1;
    for (i := 0; i < len desktop.windows; i++) {
        entry := objectdraft(desktop, i+1);
        if (entry != nil && entry.parent == scene && entry.epoch == epoch && entry.clip == clip &&
            entry.serial == serial && entry.profile == profile && entry.base == saved) {
            entry.frame = frame;
            entry.location = location;
            focusobjectdraft(desktop, i+1);
            followboundsource(desktop, i+1);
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
    draft := ref ObjectDraft(owner, scene, parent, epoch, clip, serial, profile, frame, location, saved, 0, 0);
    desktop.objectdrafts[free] = draft;
    focusobjectdraft(desktop, free+1);
    if (desktop.snapshotmode == "paired-as3") {
        desktop.refresh = 1;
        refreshpanes(desktop, 1 << free);
        groupboundsources(desktop, draft);
    }
    followboundsource(desktop, free+1);
    return (free+1, 1);
}

# EN: Resolve all dialect drafts of this exact stroke, leaving their editor owners and text intact.
# RU: Привязать редакторы всех диалектов точного мазка, сохранив владельцев и введённый текст.
bindbrushscript(desktop: ref DesktopState, parent, token: int, descriptor: string)
{
    (line, tail) := tabsplit(descriptor, '\n');
    (count, fields) := desktop.sys->tokenize(line, "|");
    if (count != 5) {
        return;
    }
    epoch := int hd fields;
    clip := int hd tl fields;
    serial := int hd tl tl fields;
    name := hd tl tl tl fields;
    frame := 0;
    location := "";
    if (tail != "") {
        (number, route) := tabsplit(tail[1:], '\n');
        frame = int number;
        if (route != "") {
            location = route[1:];
        }
    }
    for (slot := 1; slot <= len desktop.windows; slot++) {
        draft := objectdraft(desktop, slot);
        if (draft != nil && draft.clip == -1 && draft.parent == desktop.windows[parent-1] &&
            draft.serial == token) {
            draft.epoch = epoch;
            draft.clip = clip;
            draft.serial = serial;
            draft.frame = frame;
            draft.location = location;
            desktop.draftnames[slot-1] = name + " AS" + string draft.profile + ".as" + string draft.profile;
            if (draft.deferred) {
                mode := draft.deferred - 1;
                draft.deferred = 0;
                saveobjectscript(desktop, slot, draft.revision, mode);
            }
        }
    }
}


# EN: Apply changed MovieClip sources to their shared SVG before saving it.
# A pending or cancelled brush has no clip to update. Return zero if a checked
# draft was rejected, leaving the source available for correction in its editor.
# RU: Применить изменённые исходники MovieClip перед сохранением общего SVG.
# У рассчитываемого или отменённого мазка нет клипа для записи. При отказе
# вернуть ноль и оставить исходник для исправления в редакторе.
applyobjectdrafts(desktop: ref DesktopState, parent: int): int
{
    panes := desktop.panes;
    for (slot := 1; slot <= len desktop.windows; slot++) {
        draft := objectdraft(desktop, slot);
        if (draft != nil && draft.clip > 0 && draft.parent == desktop.windows[parent-1]) {
            current := panecall(draft.editor, panes->Snapshot, "", nil);
            if (current.revision != current.saved) {
                saveobjectscript(desktop, slot, current.revision, 0);
                accepted := panecall(draft.editor, panes->Snapshot, "", nil);
                if (accepted.saved != current.revision) {
                    return 0;
                }
            }
        }
    }
    return 1;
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
    if (draft.clip < 0 && test != 2) {
        draft.deferred = test + 1;
        draft.revision = revision;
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
        draft.clip == 0, operation, draft.epoch, first, draft.serial,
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
        nameboundframe(desktop, slot, draft, result.rangefirst);
        notice = framesaved(desktop, draft.parentslot, result.rangefirst);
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
