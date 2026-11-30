# Copyright (c) 2026 bhgv
# EN: Universal host interface for Dis/SWF applications; IDE is one of its clients.
# RU: Универсальный host-интерфейс приложений Dis/SWF; IDE — один из его клиентов.
Unibus: module
{
    PATH: con "$Unibus"; # Builtin interface; operations require a launch binding or the local graphical runtime.
    Save: con 65537;      # Save current revision to the configured native file path.
    Reload: con 65538;    # Reload that path only when the current document is clean.
    Quit: con 65539;      # Stop after a clean-state check; flags=1 explicitly discards edits.

    Viewport: con 65540;  # View metadata: first/last source scalars; payload top/total/ticket hex words.
    Scroll: con 65541;    # Request logical-line delta in first; flags=revision, payload=ticket hex.
    Place: con 65542;     # Request source scalar in first, phase 1/2/3 in second; same revision/ticket.

    Panel: con 65543;     # View prompt mode 0..11 (9 browser, 10 directory path, 11 export path), select-all flag, counted UTF-8 text.
    Find: con 65544;      # Revision-bound literal FindNext request; text replaces the current query.
    SaveAs: con 65545;    # Revision-bound explicit destination; adopted only after a successful write.
    Open: con 65546;      # Revision-bound strict source load; dirty documents are never discarded.

    Zoom: con 65547;      # Ticket/revision-bound zoom proposal: first +/-1, second measured rows.
    Style: con 65548;     # View font size 6..48 and logical rows 1..128, both chosen/admitted by Dis.
    Pinch: con 65550;     # Raw input pointer-code extension: first is a normalized +/-1 pinch step.

    GoTo: con 65551;      # Revision-bound one-based line/column in first/second, empty text.

    Resize: con 65552;    # Request width/height in pixels; text is ticket+row-capacity hex, flags=revision.
    Canvas: con 65553;    # View admitted width 240..2048 and height 160..2048 before Style.

    ClipboardWrite: con 65554; # View authorized source selection; flags=revision, first/last, text=ticket.
    ClipboardRead: con 65556; # View request for a bounded native UTF-8 clipboard snapshot, text=ticket.
    ClipboardData: con 65557; # Request ordered paste fragment: offset/total bytes, text=ticket+body.
    ClipboardAck: con 65558; # Request write/read error acknowledgement: first=status, text=ticket.

    ClipboardContinue: con 65559; # View fragment credit: first=next offset, second=total, text=original ticket.

    PanelSelection: con 65560; # View field caret/anchor as Unicode scalars, flags=document revision.

    ClipboardFieldWrite: con 65561; # View copy of a completed modal field range, same revision/ticket binding.
    FieldPlace: con 65562; # Request field scalar/phase 1..3 from actual glyph geometry, revision/ticket bound.

    Gutter: con 65563; # View-only line-number visibility in first=0/1, flags=document revision.

    Browse: con 65564; # Request directory path in text; first=0, second=completed-view ticket, flags=revision.
    BrowseMove: con 65565; # Request selected-entry delta -1/+1; second=ticket, empty text, flags=revision.
    BrowseNext: con 65566; # Request the next native batch; first=0, second=ticket, empty text.
    BrowseChoose: con 65567; # Navigate/open selected entry under dirty-source admission; same ticket/revision.
    BrowseClose: con 65568; # Close the browser cursor; first=0, second=ticket, empty text.

    # Copy one frozen native stroke only from the geometry worker. Empty means
    # stale/live token; the preview stays native until matching vector publication.
    ink: fn(token: int): string;
    # Cancel a native capture immediately when the document refuses Begin.
    inkadmit: fn(token, accepted: int);
    # Acknowledge cumulative vector output without clearing any displayed pixels.
    inkdone: fn(token: int, drawing: string);

    # Read the initial --line-numbers 0/1 preference; subsequent visibility belongs to Dis.
    linenumbers: fn(): int;

    # Actual initial font geometry, returned as a bounded copied value without document access.
    rows: fn(): int;

    # Borrow ports while init's stack roots remain live; no cross-heap pointers escape.
    # Returns zero on registration, minus one for invalid/repeated registration.
    attach: fn(input: chan of array of byte, output: chan of array of byte): int;

    # Register a separate geometry-only broker for slot1..8. output is rooted
    # by its sender until drained; nil explicitly detaches that slot. No other
    # slot or ordinary UI queue is consumed by this broker. Return0/-1.
    attachbulk: fn(slot: int, output: chan of array of byte): int;

    # Stop native channel borrowing before the entry stack releases its roots.
    # The controller calls this only after all private services acknowledge shutdown.
    detach: fn();

    # Return one only for explicit --new PATH; the controller skips initial file reading.
    fresh: fn(): int;

    # Return a copied configured document path. Empty means no file was selected.
    # This is configuration only; all document I/O and save policy remain in Limbo.
    path: fn(): string;

    # EN: Address one mixed exchange on the paired session. Positive lease or -1.
    # RU: Открыть адрес обмена в парной сессии. Положительный жетон или -1.
    rpcopen: fn(address: string): int;

    # EN: Send one locally encoded kind and payload. 0 sent, 1 retry, -1 rejected.
    # RU: Отправить локально кодированный вид и данные. 0 отправлено, 1 повтор, -1 отказ.
    rpcsend: fn(port: int, frame: array of byte): int;

    # EN: Poll one record. Nil means pending. Errors raise in the caller.
    # RU: Опросить одну запись. Nil при ожидании. Ошибка выдаёт исключение.
    rpcrecv: fn(port: int): array of byte;

    # EN: Retire an exact port. 0 closed, -1 invalid.
    # RU: Закрыть конкретный порт. 0 закрыт, -1 неверный жетон.
    rpcclose: fn(port: int): int;
    # EN: Frame counted bytes using the shared UniBus codec. Raises on invalid input.
    # RU: Упаковать байты общим кодеком UniBus. Ошибка при неверном входе.
    srecordpack: fn(tag: big, body: array of byte): array of byte;

    # EN: Inspect a record prefix at offset. Returns counted native metadata.
    # RU: Проверить запись с offset и выдать нативные метаданные.
    srecordinfo: fn(wire: array of byte, offset: int): array of byte;

    # EN: Convert one counted VM container to the nested wire form or back.
    # RU: Преобразовать один контейнер VM во вложенный формат и обратно.
    srecordcontainer: fn(wire: array of byte, pack: int): array of byte;
    # EN: Determine whether one unified record needs a named carrier lease.
    # RU: Проверить, нужна ли S-записи аренда байтового носителя.
    srecordclass: fn(wire: array of byte): int;
};
