# Copyright (c) 2026 bhgv
# EN: Bind library review and confirmation to the active scene owner and revision.
# RU: Привязывать просмотр и подтверждение к владельцу и ревизии активной сцены.


# EN: Page or apply the exact MovieClip review carried by an acknowledged desktop ticket.
# RU: Листать или применять просмотр клипа по подтверждённому билету рабочего стола.
removelibrary(desktop: ref DesktopState, scene: chan of Idedeskpane->Request,
    action, revision: int, payload: string)
{
    codec := desktop.codec;
    panes := desktop.panes;
    bytes := array of byte payload;
    (valid, page) := codec->parseword(bytes, 24);
    if (!valid || len bytes != 32 || page < 0) {
        return;
    }
    target := action - 96;
    operation := panes->ReadLibraryRemoval;
    if (target > Idevector->SceneSlots) {
        target -= Idevector->SceneSlots;
        operation = panes->ApplyLibraryRemoval;
    }
    for (i := 1; i <= len desktop.windows; i++) {
        draft := librarydraftstate(desktop, i);
        source := objectdraft(desktop, i);
        if ((draft != nil && draft.parent == scene && draft.mode != 2 && draft.target == target) ||
            (source != nil && source.parent == scene && source.clip == target)) {
            desktop.removalreview = "";
            objectnote(desktop, frametext(desktop, "Close this MovieClip's editors before deleting it.",
                "Закройте редакторы этого MovieClip перед удалением."), 0);
            return;
        }
    }
    result := panecall(scene, panes->VectorControl, "", ref Uibridge->Message(codec->Request, 0,
        operation, revision, target, page, ""));
    desktop.removalreview = "";
    if (result.status != Idecore->Ok) {
        objectnote(desktop, frametext(desktop, "The scene changed. Review the current instances before deleting.",
            "Сцена изменилась. Перед удалением проверьте текущие экземпляры."), 0);
    } else if (operation == panes->ReadLibraryRemoval) {
        desktop.removalreview = codec->hexword(target) + payload + result.transfer;
    }
}
