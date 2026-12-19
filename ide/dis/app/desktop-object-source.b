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
            objectnote(desktop, "The original scene has been closed.", 0);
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
            objectnote(desktop, "Select an unlocked vector contour to make a MovieClip.", 0);
        } else {
            objectnote(desktop, "MovieClip created. Save the SVG to write it to disk.", 1);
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
        message := "Select a visible MovieClip in the current scene and try again.";
        if (nested) {
            message = "Click artwork in a visible nested MovieClip and try again.";
        }
        objectnote(desktop, message, 0);
        return;
    }
    (unused, fields) := desktop.sys->tokenize(info.transfer, "|");
    epoch := int hd fields;
    fields = tl fields;
    clip := int hd fields;
    fields = tl fields;
    serial := int hd fields;
    name := hd tl fields;
    saved := hd tl tl fields;
    free := -1;
    for (i := 0; i < len desktop.windows; i++) {
        entry := objectdraft(desktop, i+1);
        if (entry != nil && entry.parent == scene && entry.epoch == epoch && entry.clip == clip &&
            entry.serial == serial && entry.profile == profile) {
            focusobjectdraft(desktop, i+1);
            return;
        }
        if (free < 0 && desktop.windows[i] == nil) {
            free = i;
        }
    }
    if (free < 0) {
        objectnote(desktop, "Desktop window limit reached.", 0);
        return;
    }
    initial := "";
    if (saved != "~") {
        initial = string as3unhex(saved);
    }
    owner := panes->startnotified(panes->Editor, "", initial, desktop.notices, free+1);
    if (owner == nil) {
        objectnote(desktop, "Cannot start the MovieClip script editor.", 0);
        return;
    }
    registered := mdicall(desktop.membership, desktop.mdirevision, Idemdi->Register, free+1, 3);
    if (registered.status != Idemdi->Ok) {
        panecall(owner, panes->Shutdown, "", nil);
        objectnote(desktop, "Cannot register the MovieClip script editor.", 0);
        return;
    }
    desktop.mdirevision = registered.revision;
    desktop.draftnames[free] = name + " AS" + string profile + ".as" + string profile;
    desktop.families[free] = 3;
    desktop.windows[free] = owner;
    desktop.objectdrafts[free] = ref ObjectDraft(owner, scene, parent, epoch, clip, serial, profile, saved);
    focusobjectdraft(desktop, free+1);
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

# EN: Validate the flushed editor buffer before changing the scene and marking the draft saved.
# RU: Проверить опубликованный буфер до правки сцены и подтверждения записи редактору.
saveobjectscript(desktop: ref DesktopState, slot, revision: int)
{
    draft := objectdraft(desktop, slot);
    if (draft == nil || desktop.windows[draft.parentslot-1] != draft.parent) {
        objectnote(desktop, "The original scene has been closed.", 0);
        return;
    }
    panes := desktop.panes;
    source := panecall(draft.editor, panes->FetchSource, "", nil);
    if (source.status != Idecore->Ok || source.revision != revision) {
        return;
    }
    bytes := array of byte source.transfer;
    if (len bytes > FrameSourceLimit) {
        objectnote(desktop, "MovieClip source exceeds 8192 UTF-8 bytes.", 0);
        return;
    }
    encoded := "~";
    if (len bytes > 0) {
        encoded = runhex(bytes);
        mode := FrameCompileHex;
        if (draft.profile == 1) {
            mode = FrameCompileAS1;
        } else if (draft.profile == 3) {
            mode = FrameCheckAS3;
        }
        native := load Fircompiler Fircompiler->PATH;
        request := array of byte (" " + encoded + "\n");
        request[0] = byte mode;
        (result, unused) := compileframe(native, request, array[1] of FrameCompile, 0);
        if (result[0] != byte 0) {
            error := string result[3:];
            line := (int result[1] << 8) | int result[2];
            if (line > 0) {
                panecall(draft.editor, panes->MarkDiagnostic, "", ref Uibridge->Message(Uibridge->Request,
                    0, line, revision, -1, 0, error));
            }
            objectnote(desktop, error, 0);
            return;
        }
    }
    result := panecall(draft.parent, panes->VectorControl, "", ref Uibridge->Message(Uibridge->Request,
        0, panes->ApplyObjectScript, draft.epoch, draft.clip, draft.serial,
        string draft.profile + "|" + draft.base + "|" + encoded));
    if (result.status != Idecore->Ok) {
        objectnote(desktop, "The scene or script has changed. Reopen the object's editor.", 0);
        return;
    }
    draft.base = encoded;
    panecall(draft.editor, panes->AcceptBoundSource, "",
        ref Uibridge->Message(Uibridge->Request, 0, 0, revision, 0, 0, ""));
    objectnote(desktop, "AS" + string draft.profile + " applied. Save the SVG to write it to disk.", 1);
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
