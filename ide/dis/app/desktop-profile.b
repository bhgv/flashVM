# Copyright (c) 2026 bhgv
# EN: Request profiler snapshots off the desktop's layout owner.
# RU: Запрашивать снимки профиля в отдельном потоке от владельца компоновки.

ProfilePanel: con 3; # Dedicated slot in the app's debugger pane registry.


# EN: Enqueue the sole read on the debugger's buffered request channel.
# answers retains its response even if the desktop is closing.
# RU: Поставить единственное чтение в буферизованный канал отладчика.
# answers удерживает ответ даже при закрытии стола.
requestprofile(debugger: Idedebug, session: chan of Idedebug->Request, answers: chan of Idedebug->Reply, paired: int)
{
    Target: import debugger;
    target: ref Target;
    if (paired) {
        target = ref Target.Flash("/rpc/.state");
    }
    session <-= Idedebug->Request(1, 1, Idedebug->Profile, target, nil, answers);
}


# EN: Update the existing read-only pane or fill the first free desktop slot.
# Return its identity, or zero when no pane owner can be created.
# RU: Обновить прежнюю панель просмотра или занять первый свободный слот.
# Вернуть её ID или ноль, если владельца панели создать нельзя.
profilewindow(panes: Idedeskpane, windows: array of chan of Idedeskpane->Request, slot: int, body: string): int
{
    if (slot != 0 && windows[slot - 1] != nil) {
        panecall(windows[slot - 1], panes->SetText, body, nil);
        return slot;
    }
    for (index := 0; index < len windows; ++index) {
        if (windows[index] == nil) {
            owner := panes->start(panes->Debugger, "Debug: profile", body);
            if (owner != nil) {
                windows[index] = owner;
                return index + 1;
            }
            break;
        }
    }
    return 0;
}
