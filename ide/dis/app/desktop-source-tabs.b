# Copyright (c) 2026 bhgv
# EN: Group open editors by the actual scene or the compiler-selected project.
# RU: Группировать открытые редакторы по сцене или выбранному компилятором проекту.


# EN: Split at the first separator, retaining it in the suffix.
# RU: Разделить по первому разделителю, сохранив его в остатке.
tabsplit(text: string, separator: int): (string, string)
{
    for (at := 0; at < len text && text[at] != separator; at++) {
    }
    return (text[:at], text[at:]);
}


# EN: Walk a detached timeline back to its live scene, using checked pane owners.
# RU: Найти живую исходную сцену отдельного таймлайна по владельцам окон.
sourcemovieroot(desktop: ref DesktopState, slot: int): int
{
    for (depth := 0; depth < len desktop.windows; depth++) {
        draft := librarydraftstate(desktop, slot);
        if (draft == nil || desktop.windows[draft.parentslot-1] != draft.parent) {
            return slot;
        }
        slot = draft.parentslot;
    }
    return slot;
}


# EN: Find an existing group containing only these editors, or reserve an empty group.
# RU: Найти группу только с этими редакторами либо зарезервировать пустую.
sourcetabgroup(membership: Idemdi->Reply, members, family: int): int
{
    free := 0;
    for (group := 1; group <= len membership.tools; group++) {
        if (membership.tools[group-1] == 0) {
            if (!free) {
                free = group;
            }
        } else if (membership.tools[group-1] == family) {
            mask := 0;
            for (slot := 0; slot < len membership.containers; slot++) {
                if (membership.containers[slot] == group) {
                    mask |= 1 << slot;
                }
            }
            if (mask && (mask & members) == mask) {
                return group;
            }
        }
    }
    return free;
}


# EN: Move a registered editor in membership and layout without replacing its pane.
# RU: Переместить зарегистрированный редактор в группе и раскладке, сохранив окно.
movesourcetab(desktop: ref DesktopState, slot, group: int, name: string): Idemdi->Reply
{
    mdi := desktop.mdi;
    desk := desktop.desk;
    operation := mdi->Join;
    if (!group) {
        operation = mdi->Leave;
    }
    moved := mdigroupcall(desktop.membership, desktop.mdirevision, operation, slot, group, 0);
    if (moved.status != mdi->Ok) {
        raise "fail: movie source membership";
    }
    desktop.mdirevision = moved.revision;
    desktop.request.operation = desk->SetSourceContainer;
    desktop.request.window = slot;
    desktop.request.phase = group;
    desktop.request.x = desktop.families[slot-1];
    desktop.request.title = name;
    desktop.view = deskcall(desktop.layout, desktop.request);
    if (desktop.view.status != desk->Ok) {
        raise "fail: movie source tabs";
    }
    return moved;
}


# EN: Join existing editor owners without touching their buffers or undo histories.
# RU: Объединить существующих владельцев редакторов, сохранив тексты и историю правок.
groupeditors(desktop: ref DesktopState, members: int, name: string, family: int): int
{
    if (!members || !(members & (members - 1))) {
        return 0;
    }
    mdi := desktop.mdi;
    before := mdicall(desktop.membership, desktop.mdirevision, mdi->Snapshot, 0, 0);
    group := sourcetabgroup(before, members, family);
    if (!group) {
        return 0;
    }
    if (before.tools[group-1] == 0) {
        made := mdigroupcall(desktop.membership, desktop.mdirevision, mdi->Create, 0, group, family);
        if (made.status != mdi->Ok) {
            return 0;
        }
        desktop.mdirevision = made.revision;
    }
    for (slot := 0; slot < len desktop.windows; slot++) {
        if (!(members & (1 << slot)) || before.containers[slot] == group) {
            continue;
        }
        moved := movesourcetab(desktop, slot+1, group, name);
        old := before.containers[slot];
        if (old) {
            used := 0;
            for (i := 0; i < len moved.containers; i++) {
                used |= moved.containers[i] == old;
            }
            if (!used) {
                empty := mdigroupcall(desktop.membership, desktop.mdirevision, mdi->Dissolve, 0, old, 0);
                desktop.mdirevision = empty.revision;
            }
        }
    }
    return group;
}


# EN: Group authored or project ActionScript sources through the ordinary tab owner.
# RU: Собрать исходники сцены или проекта AS у обычного владельца вкладок.
groupmoviesources(desktop: ref DesktopState, members: int, name: string): int
{
    return groupeditors(desktop, members, name, Idemdi->ActionScript);
}


# EN: Group already-open Limbo sources listed by the current local debug image.
# RU: Собрать уже открытые исходники Limbo из каталога текущего образа отладки.
groupdissources(desktop: ref DesktopState, catalog: string)
{
    if (desktop.snapshotmode != "paired-as3" || desktop.localdebug == nil ||
        len catalog < 4 || catalog[:4] != "dis:") {
        return;
    }
    (count, rows) := desktop.sys->tokenize(catalog, "\n");
    if (count < 2) {
        return;
    }
    members := 0;
    for (slot := 0; slot < len desktop.windows; ++slot) {
        if (desktop.windows[slot] == nil || desktop.families[slot] != Idemdi->Source) {
            continue;
        }
        path := sourcetabpath(desktop, slot+1);
        if (desktop.windows[slot] == desktop.localeditor) {
            path = desktop.localpath;
        }
        key := runhex(array of byte path);
        for (paths := tl rows; paths != nil; paths = tl paths) {
            if (hd paths == key) {
                members |= 1 << slot;
                break;
            }
        }
    }
    groupeditors(desktop, members, desktop.localpath, Idemdi->Source);
}


# EN: Combine scene and detached clip scripts with the same original document.
# RU: Собрать код сцены и отдельных клипов того же исходного документа.
groupboundsources(desktop: ref DesktopState, draft: ref ObjectDraft)
{
    root := sourcemovieroot(desktop, draft.parentslot);
    members := 0;
    for (slot := 1; slot <= len desktop.windows; slot++) {
        peer := objectdraft(desktop, slot);
        if (peer != nil && desktop.windows[peer.parentslot-1] == peer.parent &&
            sourcemovieroot(desktop, peer.parentslot) == root &&
            (peer.parent != draft.parent || peer.epoch == draft.epoch)) {
            members |= 1 << (slot-1);
        }
    }
    groupmoviesources(desktop, members, caption(desktop.shown[root-1], root));
}


# EN: Copy the resolved frame number into this tab's caption.
# RU: Скопировать полученный номер кадра в заголовок вкладки.
nameboundframe(desktop: ref DesktopState, slot: int, draft: ref ObjectDraft, frame: int): int
{
    name := frametext(desktop, "Frame ", "Кадр ") + string frame + ".as" + string draft.profile;
    draft.frame = frame;
    changed := desktop.draftnames[slot-1] != name;
    desktop.draftnames[slot-1] = name;
    return changed;
}


# EN: Seek a tab's original pane and publish only that drawing when it follows.
# RU: Перемотать исходное окно вкладки и обновить только его рисунок.
followboundsource(desktop: ref DesktopState, slot: int): int
{
    draft := objectdraft(desktop, slot);
    if (!desktop.paired || draft == nil || desktop.windows[draft.parentslot-1] != draft.parent) {
        return 0;
    }
    serial := draft.profile;
    position := draft.serial;
    if (draft.clip) {
        serial = draft.serial;
        position = draft.frame;
        if (draft.location == "") {
            return 0;
        }
    }
    panes := desktop.panes;
    result := panecall(draft.parent, panes->VectorControl, "", ref Uibridge->Message(Uibridge->Request,
        serial, panes->RevealBoundSource, draft.epoch, position, draft.clip, draft.location));
    if (result.status != Idecore->Ok) {
        return 0;
    }
    slots := 1 << (draft.parentslot-1);
    if (!draft.clip && nameboundframe(desktop, slot, draft, result.rangefirst)) {
        slots |= 1 << (slot-1);
    }
    desktop.refresh = 1;
    refreshpanes(desktop, slots);
    return 1;
}


# EN: Keep the newest successful compiler selections by entry owner.
# RU: Хранить последние подтверждённые наборы компилятора по владельцам входа.
ProjectTabs: adt {
    owner: chan of Idedeskpane->Request; # Live entry pane / живое окно входа.
    entry: string;                      # Canonical build path / путь сборки.
    paths: list of string;              # Actual AS3 source closure / исходники сборки AS3.
    group: int;                        # Automatic container / автоматическая группа.
    stamp: int;                        # Order for shared dependencies / порядок общих зависимостей.
};


# EN: Return the workspace spelling used by the source compiler.
# RU: Вернуть представление пути, используемое компилятором.
sourcetabpath(desktop: ref DesktopState, slot: int): string
{
    path := desktop.shown[slot-1].path;
    if (path == "") {
        path = desktop.draftnames[slot-1];
    }
    if (path != "" && path[0] != '/') {
        path = "/" + path;
    }
    return path;
}


# EN: Find a live project for a source path, preferring the last successful build.
# RU: Найти живой проект исходника по последней успешной сборке.
sourcetabentry(desktop: ref DesktopState, slot: int): int
{
    path := sourcetabpath(desktop, slot);
    help := len path >= 13 && path[:13] == "/HelpExample-";
    if ((!help && (desktop.snapshotmode != "paired-as3" || desktop.families[slot-1] != Idemdi->ActionScript)) ||
        objectdraft(desktop, slot) != nil) {
        return slot;
    }
    owner := slot;
    latest := 0;
    for (i := 0; i < len desktop.projecttabs; i++) {
        group := desktop.projecttabs[i];
        if (group == nil || group.owner != desktop.windows[i] || group.stamp <= latest) {
            continue;
        }
        entrypath := sourcetabpath(desktop, i+1);
        if (group.entry != entrypath) {
            continue;
        }
        for (paths := group.paths; paths != nil; paths = tl paths) {
            if (hd paths == path) {
                owner = i+1;
                latest = group.stamp;
                break;
            }
        }
    }
    return owner;
}


# EN: Open a known dependency as a sibling tab, preserving the current file.
# RU: Открыть известную зависимость во вкладке, сохранив текущий исходник.
sourceopenpath(desktop: ref DesktopState, slot: int, path: string): string
{
    if (slot < 1 || slot > len desktop.windows || desktop.snapshotmode != "paired-as3" ||
        desktop.families[slot-1] != Idemdi->ActionScript || objectdraft(desktop, slot) != nil || path == "") {
        return "";
    }
    entry := sourcetabentry(desktop, slot);
    project := desktop.projecttabs[entry-1];
    if (project == nil || project.owner != desktop.windows[entry-1] ||
        project.entry != sourcetabpath(desktop, entry)) {
        return "";
    }
    if (path[0] != '/') {
        path = "/" + path;
    }
    for (paths := project.paths; paths != nil; paths = tl paths) {
        if (hd paths == path && path != sourcetabpath(desktop, slot)) {
            return path;
        }
    }
    return "";
}


# EN: Return only paths of the live compiler-selected project for this editor.
# RU: Вернуть только пути живого проекта, выбранного компилятором для этого редактора.
sourceprojectpaths(desktop: ref DesktopState, slot: int): Idedeskpane->Reply
{
    entry := sourcetabentry(desktop, slot);
    result: Idedeskpane->Reply;
    result.status = Idecore->NotFound;
    project := desktop.projecttabs[entry-1];
    if (project == nil || project.owner != desktop.windows[entry-1] || project.entry != sourcetabpath(desktop, entry)) {
        return result;
    }
    result.status = Idecore->Ok;
    for (paths := project.paths; paths != nil; paths = tl paths) {
        path := hd paths;
        if (len path > 0) {
            result.transfer += path + "\n";
        }
    }
    return result;
}


# EN: Group the currently opened source files that resolve to this SWF entry.
# RU: Собрать открытые исходники, относящиеся к этой точке входа SWF.
groupprojecttabs(desktop: ref DesktopState, entry: int)
{
    if (desktop.snapshotmode != "paired-as3" || desktop.families[entry-1] != Idemdi->ActionScript) {
        return;
    }
    members := 0;
    for (slot := 1; slot <= len desktop.windows; slot++) {
        if (desktop.windows[slot-1] != nil && sourcetabentry(desktop, slot) == entry) {
            members |= 1 << (slot-1);
        }
    }
    project := desktop.projecttabs[entry-1];
    if (project.group) {
        mdi := desktop.mdi;
        before := mdicall(desktop.membership, desktop.mdirevision, mdi->Snapshot, 0, 0);
        if (before.containers[entry-1] == project.group) {
            for (slot := 0; slot < len before.containers; slot++) {
                if (before.containers[slot] == project.group && !(members & (1 << slot))) {
                    movesourcetab(desktop, slot+1, 0, "");
                }
            }
        }
    }
    group := groupmoviesources(desktop, members, caption(desktop.shown[entry-1], entry));
    if (group) {
        project.group = group;
    }
}


# EN: Read paths from the compiler's compact project list or full debug index.
# RU: Прочитать пути из краткого списка проекта или полного индекса отладки.
rememberprojecttabs(desktop: ref DesktopState, entry: int, data: array of byte)
{
    if (desktop.snapshotmode != "paired-as3" || data == nil) {
        return;
    }
    (count, rows) := desktop.sys->tokenize(string data, "\n");
    if (count < 2 || (hd rows != "PATHS1" && hd rows != "ABC1")) {
        return;
    }
    paths: list of string;
    for (rows = tl rows; rows != nil; rows = tl rows) {
        (hex, nil) := tabsplit(hd rows, ' ');
        decoded := string as3unhex(hex);
        if (decoded != "") {
            paths = decoded :: paths;
        }
    }
    path := sourcetabpath(desktop, entry);
    previous := desktop.projecttabs[entry-1];
    group := 0;
    if (previous != nil && previous.owner == desktop.windows[entry-1] && previous.entry == path) {
        group = previous.group;
    }
    desktop.projecttabstamp++;
    desktop.projecttabs[entry-1] = ref ProjectTabs(desktop.windows[entry-1], path, paths, group, desktop.projecttabstamp);
    groupprojecttabs(desktop, entry);
}


# EN: A compact focus receipt can select a peer tab without replacing its container.
# RU: Короткое подтверждение выбирает соседнюю вкладку без перестройки контейнера.
sourcetabcontainer(items: array of ref Idedesktop->Item, slot: int): int
{
    for (i := 0; i < len items; i++) {
        item := items[i];
        if (item.id == 29 + slot && item.parent >= 5 && item.parent <= 12) {
            return item.parent;
        }
    }
    return 0;
}


# EN: Admit tab or shelf selection and follow its scene binding on that owner.
# RU: Принять выбор вкладки или ячейки полки и показать привязку на её сцене.
selectsourcewindow(desktop: ref DesktopState, event: ref Uibridge->Message): int
{
    desk := desktop.desk;
    if ((event.first != desk->ChromeSelect || event.text != "") &&
        (event.first != desk->ChromeMaximize || (event.text != "0" && event.text != "1"))) {
        return 0;
    }
    previous := desktop.active;
    before := desktop.view;
    group := 0;
    if (desktop.snapshotmode == "paired-as3" && event.first == desk->ChromeSelect &&
        event.second >= 1 && event.second <= len desktop.windows && event.second != previous &&
        desktop.shown[previous-1].kind == desktop.panes->Editor &&
        desktop.shown[event.second-1].kind == desktop.panes->Editor) {
        group = sourcetabcontainer(before.items, previous);
        if (group != sourcetabcontainer(before.items, event.second)) {
            group = 0;
        }
    }
    desktop.request.operation = desk->Select;
    if (event.first == desk->ChromeMaximize) {
        desktop.request.operation = desk->MaximizeWindow;
    }
    desktop.request.ticket = desktop.view.ticket;
    desktop.request.window = event.second;
    desktop.request.x = int event.text;
    desktop.view = deskcall(desktop.layout, desktop.request);
    if (desktop.view.status == desk->Ok) {
        focusobjectdraft(desktop, desktop.view.focus);
        if (event.first == desk->ChromeSelect) {
            view := desktop.view;
            retained := group != 0 && desktop.active == event.second && view.drawer == before.drawer &&
                view.scroll == before.scroll && view.pan == before.pan && view.zoom == before.zoom;
            if (retained) {
                # EN: Acknowledge the peer before projecting the instance that belongs to it.
                # RU: Подтвердить соседнюю вкладку до проекции привязанного экземпляра.
                desktop.focusbase = event.flags;
                desktop.refresh = 0;
                presentdesktop(desktop);
            }
            followed := followboundsource(desktop, desktop.active);
            if (retained && !followed) {
                desktop.pointercredit = 1;
            }
        }
    }
    desktop.refresh = 0;
    return 1;
}
