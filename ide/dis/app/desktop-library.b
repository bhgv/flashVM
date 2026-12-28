# Copyright (c) 2026 bhgv
# EN: Own the binding between each vector draft and the scene or key it edits.
# RU: Владеть привязкой векторного черновика к редактируемой сцене или ключу.

LibraryDraft: adt {
    editor, parent: chan of Idedeskpane->Request; # Exact owners / точные владельцы.
    parentslot, revision: int; # Last accepted parent revision / последняя принятая ревизия владельца.
    mode, target, layer: int; # Timeline, artwork or preview and its slot/frame / режим, слот или кадр.
    context: chan of Idedeskpane->Request; # Previous editor for canvas navigation / предыдущее окно при входе с холста.
    contextslot: int;       # Exact previous slot / точный слот предыдущего окна.
    scope: ref ScopeContext; # Placed canvas pose and immutable exterior / положение и неизменяемое окружение.
};

# EN: Resolve a draft by its exact window owner, clearing a recycled slot.
# RU: Найти черновик по владельцу окна, сбросив повторно занятый слот.
librarydraftstate(desktop: ref DesktopState, slot: int): ref LibraryDraft
{
    draft := desktop.librarydrafts[slot-1];
    if (draft != nil && draft.editor != desktop.windows[slot-1]) {
        desktop.librarydrafts[slot-1] = nil;
        return nil;
    }
    return draft;
}

# EN: Encode the bound editor role for the paired view.
# RU: Закодировать роль привязанного редактора для парного представления.
bounddraftmode(desktop: ref DesktopState, slot: int): int
{
    draft := librarydraftstate(desktop, slot);
    if (draft != nil) {
        return draft.mode;
    }
    return objectdraft(desktop, slot) != nil;
}

# EN: Decode the action against the same owner generation as the catalog entry.
# RU: Декодировать действие по тому же поколению владельца, что и запись каталога.
openlibrary(desktop: ref DesktopState, event: ref Uibridge->Message)
{
    slot := desktop.active;
    codec := desktop.codec;
    bytes := array of byte event.text;
    action := event.second;
    if (action == 18 && len bytes == 24) {
        (valid, origin) := codec->parseword(bytes, 0);
        if (!valid) {
            return;
        }
        slot = origin;
    }
    if (slot < 1 || slot > len desktop.windows || desktop.windows[slot-1] == nil ||
        desktop.shown[slot-1].kind != Idedeskpane->Vector) {
        return;
    }
    draft := librarydraftstate(desktop, slot);
    if (action == 18 && len bytes == 0) {
        backlibrary(desktop, draft);
        return;
    }
    if (len bytes < 24) {
        return;
    }
    (slotok, origin) := codec->parseword(bytes, 0);
    (ownerok, generation) := codec->parseword(bytes, 8);
    (revisionok, revision) := codec->parseword(bytes, 16);
    if (!slotok || !ownerok || !revisionok || origin != slot || desktop.textids[slot-1] != generation) {
        return;
    }
    if (action == 18 && len bytes == 24) {
        backlibrary(desktop, draft);
        return;
    }
    panes := desktop.panes;
    scene := desktop.windows[slot-1];
    if (draft == nil && action > 96 && action <= 96 + 2 * Idevector->SceneSlots) {
        removelibrary(desktop, scene, action, revision, event.text);
        return;
    }
    if (draft == nil && action > 128 && action <= 128 + Idevector->SceneSlots) {
        updatelibrary(desktop, scene, revision, action - 128, event.text);
        return;
    }
    operation := panes->ReadLibraryClip;
    target := action;
    name := "";
    if (action > 64 && action <= 64 + Idevector->SceneSlots) {
        (valid, frame) := codec->parseword(bytes, 24);
        if (!valid || len bytes < 33 || len bytes > 32 + Idevector->MaxObjectId) {
            return;
        }
        result := panecall(scene, panes->VectorControl, "", ref Uibridge->Message(codec->Request, 0,
            panes->PlaceLibraryAsset, revision, action - 64, frame, event.text[32:]));
        if (result.status != Idecore->Ok) {
            objectnote(desktop, frametext(desktop, "Select a visible unlocked layer and pause playback.",
                "Выберите видимый незаблокированный слой и остановите просмотр."), 0);
        }
        return;
    }
    if (action == 17 && (draft == nil || draft.mode == 1)) {
        (valid, frame) := codec->parseword(bytes, 24);
        if (!valid || len bytes < 33 || len bytes > 32 + Idevector->MaxObjectId) {
            return;
        }
        target = frame;
        operation = panes->ReadKeyArt;
        name = event.text[32:];
    } else if (draft == nil && action > 32 && action <= 32 + Idevector->SceneSlots && len bytes == 24) {
        operation = panes->ReadStaticArtwork;
        target = action - 32;
    } else if (draft != nil || action < 1 || action > Idevector->SceneSlots || len bytes != 24) {
        return;
    }
    info := panecall(scene, panes->VectorControl, "", ref Uibridge->Message(codec->Request, 0,
        operation, revision, target, 0, name));
    if (info.status != Idecore->Ok) {
        message := "Cannot preview this definition at the displayed revision.";
        if (operation == panes->ReadKeyArt) {
            message = "Select an unlocked layer and an explicit key to edit its artwork.";
        }
        objectnote(desktop, message, 0);
        return;
    }
    end := 0;
    while (info.transfer[end] != '\n') {
        end++;
    }
    (unused, fields) := desktop.sys->tokenize(info.transfer[:end], "|");
    mode := int hd fields;
    layer := 0;
    title := hd tl fields;
    if (operation == panes->ReadKeyArt) {
        layer = mode;
        mode = 2;
        title += " / " + string target + " Artwork";
    } else if (mode == 1) {
        title += " Timeline";
    } else if (mode == 4) {
        title += " Artwork";
    } else {
        title += " Preview";
    }
    registerlibrary(desktop, LibraryDraft(nil, scene, slot, revision, mode, target, layer, nil, 0, nil), 1, 0,
        title, info.transfer[end+1:]);
}


# EN: Return to the immediate editor if its owner still exists, otherwise to the save owner.
# RU: Вернуться в предыдущий редактор, пока он открыт, либо к владельцу сохранения.
backlibrary(desktop: ref DesktopState, draft: ref LibraryDraft)
{
    target := 0;
    if (draft != nil && draft.contextslot > 0 && desktop.windows[draft.contextslot-1] == draft.context) {
        target = draft.contextslot;
    } else if (draft != nil && desktop.windows[draft.parentslot-1] == draft.parent) {
        target = draft.parentslot;
    } else {
        objectnote(desktop, "The original scene or timeline has been closed.", 0);
        return;
    }
    focusobjectdraft(desktop, target);
    if (draft.scope != nil && draft.scope.positioned) {
        request := Idedesktop->Request(1, Idedesktop->Activate, 0, target, 0, 0, 0, "", "", 0, 0, 0, nil, nil);
        desktop.view = deskcall(desktop.layout, request);
    }
}

# EN: Reuse an existing editor for the same key or clip and keep its work.
# RU: Повторно открыть редактор того же ключа или клипа с сохранением его правок.
registerlibrary(desktop: ref DesktopState, binding: LibraryDraft, frame, age: int, title, source: string)
{
    free := -1;
    for (i := 0; i < len desktop.windows; i++) {
        entry := librarydraftstate(desktop, i+1);
        if (entry != nil && entry.parent == binding.parent && entry.mode == binding.mode &&
            entry.target == binding.target && entry.layer == binding.layer) {
            if (entry.mode == 3 && entry.revision != binding.revision) {
                panes := desktop.panes;
                current := panecall(entry.editor, panes->Snapshot, "", nil);
                refreshed := panecall(entry.editor, panes->SyncSource, source, ref Uibridge->Message(
                    Uibridge->Request, 0, 2, current.revision, 0, 0, ""));
                if (refreshed.status != Idecore->Ok) {
                    objectnote(desktop, "Cannot refresh the static clip preview.", 0);
                    return;
                }
                entry.revision = binding.revision;
            }
            if (binding.context != nil) {
                entry.context = binding.context;
                entry.contextslot = binding.contextslot;
            }
            entry.scope = binding.scope;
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
    panes := desktop.panes;
    flags := binding.mode;
    if (binding.context != nil) {
        flags |= panes->LibrarySelect;
    }
    owner := panes->startlibraryat(source, flags, frame, age, desktop.notices, free+1);
    if (owner == nil) {
        objectnote(desktop, "Cannot start the library editor.", 0);
        return;
    }
    family := Idemdi->Graphics;
    registered := mdicall(desktop.membership, desktop.mdirevision, Idemdi->Register, free+1, family);
    if (registered.status != Idemdi->Ok) {
        panecall(owner, panes->Shutdown, "", nil);
        objectnote(desktop, "Cannot register the library editor.", 0);
        return;
    }
    desktop.mdirevision = registered.revision;
    desktop.draftnames[free] = title;
    desktop.families[free] = family;
    desktop.windows[free] = owner;
    binding.editor = owner;
    desktop.librarydrafts[free] = ref binding;
    focusobjectdraft(desktop, free+1);
}


# EN: Resolve a native double-click against the originating exposure. Nested drafts keep
# the canonical scene as their save owner and the immediate editor as their Back target.
# RU: Разрешить двойной щелчок по исходному кадру. Вложенный черновик сохраняется
# через корневую сцену, а команда возврата ведёт в непосредственно предыдущий редактор.
openplacedlibrary(desktop: ref DesktopState, data: string): int
{
    codec := desktop.codec;
    bytes := array of byte data;
    if (len bytes != 48) {
        return 0;
    }
    (ok, origin) := codec->parseword(bytes, 0);
    (generationok, generation) := codec->parseword(bytes, 8);
    (revisionok, revision) := codec->parseword(bytes, 16);
    (xok, x) := codec->parseword(bytes, 24);
    (yok, y) := codec->parseword(bytes, 32);
    (frameok, frame) := codec->parseword(bytes, 40);
    windows := desktop.windows;
    panes := desktop.panes;
    if (!ok || !generationok || !revisionok || !xok || !yok || !frameok ||
        origin < 1 || origin > len windows || windows[origin-1] == nil ||
        desktop.textids[origin-1] != generation || desktop.shown[origin-1].kind != panes->Vector) {
        return 0;
    }
    editor := windows[origin-1];
    parent := origin;
    source := editor;
    binding := librarydraftstate(desktop, origin);
    if (binding != nil) {
        if (binding.mode != 1 || windows[binding.parentslot-1] != binding.parent ||
            desktop.shown[binding.parentslot-1].revision != binding.revision) {
            return 0;
        }
        parent = binding.parentslot;
        source = binding.parent;
    }
    point := panecall(editor, panes->VectorControl, desktop.snapshotmode,
        ref Uibridge->Message(codec->Request, frame, panes->ReadPlacedClip, revision, x, y, ""));
    if (point.status != Idecore->Ok || point.rangefirst < 1 || point.rangefirst > Idevector->SceneSlots) {
        return 0;
    }
    target := point.rangefirst;
    scope := placescope(desktop, origin, generation, binding, point);
    for (slot := 1; slot <= len windows; slot++) {
        entry := librarydraftstate(desktop, slot);
        if (entry != nil && entry.parent == source && entry.target == target && (entry.mode == 1 || entry.mode == 4)) {
            entry.context = editor;
            entry.contextslot = origin;
            entry.scope = scope;
            focusobjectdraft(desktop, slot);
            return 1;
        }
    }
    parentrevision := desktop.shown[parent-1].revision;
    result := panecall(source, panes->VectorControl, "",
        ref Uibridge->Message(codec->Request, 0, panes->ReadStaticArtwork, parentrevision, target, 0, ""));
    if (result.status != Idecore->Ok) {
        result = panecall(source, panes->VectorControl, "",
            ref Uibridge->Message(codec->Request, 0, panes->ReadLibraryClip, parentrevision, target, 0, ""));
    }
    if (result.status != Idecore->Ok) {
        return 0;
    }
    end := 0;
    while (end < len result.transfer && result.transfer[end] != '\n') {
        end++;
    }
    (count, fields) := desktop.sys->tokenize(result.transfer[:end], "|");
    if (count != 2 || end == len result.transfer) {
        return 0;
    }
    mode := int hd fields;
    title := hd tl fields;
    if (mode == 1) {
        title += " Timeline";
    } else if (mode == 4) {
        title += " Artwork";
    } else {
        return 0;
    }
    registerlibrary(desktop, LibraryDraft(nil, source, parent, parentrevision, mode, target, 0, editor, origin, scope),
        point.rangelast, point.first,
        title, result.transfer[end+1:]);
    return 1;
}

# EN: Acknowledge the draft only after the parent commits the checked replacement.
# RU: Подтвердить черновик только после принятия проверенной замены владельцем.
savelibrary(desktop: ref DesktopState, draft: ref LibraryDraft)
{
    if (draft.mode == 3) {
        return;
    }
    if (desktop.windows[draft.parentslot-1] != draft.parent) {
        objectnote(desktop, "The original scene or timeline has been closed.", 0);
        return;
    }
    panes := desktop.panes;
    source := panecall(draft.editor, panes->FetchSource, "", nil);
    if (source.status != Idecore->Ok || source.revision == source.saved) {
        return;
    }
    operation := panes->ApplyLibraryClip;
    if (draft.mode == 2) {
        operation = panes->ApplyKeyArt;
    } else if (draft.mode == 4) {
        operation = panes->ApplyStaticArtwork;
    }
    result := panecall(draft.parent, panes->VectorControl, source.transfer, ref Uibridge->Message(
        Uibridge->Request, 0, operation, draft.revision, draft.target, draft.layer, ""));
    if (result.status != Idecore->Ok) {
        objectnote(desktop, "Apply failed. The parent revision changed or the edit exceeds the scene limits.", 0);
        return;
    }
    draft.revision = result.revision;
    panecall(draft.editor, panes->AcceptBoundSource, "",
        ref Uibridge->Message(Uibridge->Request, 0, 0, source.revision, 0, 0, ""));
    message := "Timeline applied. Save the original SVG to write it to disk.";
    if (draft.mode == 2) {
        message = "Artwork applied. Apply the timeline to update the original scene.";
        if (librarydraftstate(desktop, draft.parentslot) == nil) {
            message = "Artwork applied. Save the original SVG to write it to disk.";
        }
    } else if (draft.mode == 4) {
        message = "Artwork applied. Save the original SVG to write it to disk.";
    }
    objectnote(desktop, message, 1);
}


# EN: Admit the copied source exposure and report why a replacement was refused.
# RU: Проверить скопированную экспозицию и сообщить причину отказа в замене.
updatelibrary(desktop: ref DesktopState, scene: chan of Idedeskpane->Request,
    revision, target: int, payload: string)
{
    codec := desktop.codec;
    panes := desktop.panes;
    bytes := array of byte payload;
    (valid, frame) := codec->parseword(bytes, 24);
    if (!valid || len bytes < 33 || len bytes > 32 + Idevector->MaxObjectId) {
        return;
    }
    result := panecall(scene, panes->VectorControl, "", ref Uibridge->Message(codec->Request, 0,
        panes->ApplyLibraryUpdate, revision, target, frame, payload[32:]));
    if (result.transfer == "cycle") {
        objectnote(desktop, frametext(desktop, "This artwork would create a circular MovieClip reference.",
            "Этот рисунок создаёт циклическую ссылку MovieClip."), 0);
    } else if (result.status != Idecore->Ok) {
        objectnote(desktop, frametext(desktop, "Select a visible unlocked layer with artwork and pause playback. The result must fit the scene limits.",
            "Выберите видимый незаблокированный слой с рисунком и остановите просмотр. Результат должен укладываться в лимиты сцены."), 0);
    } else {
        objectnote(desktop, frametext(desktop, "MovieClip updated.", "MovieClip обновлён."), 1);
    }
}
