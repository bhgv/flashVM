# Copyright (c) 2026 bhgv
# EN: Typed commands and copied stopped state for an authorized debugger target.
# RU: Типизированные команды и копии остановленного состояния допущенной VM.
Idedebug: module
{
    PATH: con "idedebug.dis"; # Matched independently scheduled session owner.
    Snapshot, Attach, Pause, Continue, Step, Next, Shutdown: con iota; # Commands, exactly one reply.
    Break, Clear, Detach, Profile: con iota + Shutdown + 1; # Breakpoint, detach or read-only process snapshot.
    Poll: con Profile + 1; # Yield a new snapshot when the observed state changes.
    Transport: con Poll + 1; # Read transport and named registry counters through the selected capability.
    SelectTask, Finish, PauseAll, ContinueAll, Symbols: con iota + Transport + 1; # Task, execution and symbol controls.
    WatchPage: con Symbols + 1; # Page fields at the exact Flash or Dis stop.
    SelectFrame: con WatchPage + 1; # Select an exact frame at a retained Dis stop.
    WatchEdit: con SelectFrame + 1; # Compare and change a typed Dis Watch scalar.
    Ok, Invalid, Stale, Unsupported, Refused: con iota; # Refused signals a closed or rejected target operation.
    CanPause: con 1; # Cooperative stop.
    CanRun: con 2; # Resume.
    CanStep: con 4; # Step/next at an instruction boundary.
    CanBreak: con 8; # Set/clear an action or instruction coordinate.

    PrepareLocal, CommitLocal, AbortLocal: con iota; # Two-phase replacement at the console owner.


    # EN: Acknowledge the identity of a prepared or admitted replacement.
    # RU: Подтвердить идентификатор подготовленной или принятой задачи.
    LocalReply: adt
    {
        pid: int; # Candidate/committed PID or zero on rejection.
        key: string; # Private candidate/committed scope.
    };


    # EN: Request a replacement phase on the original console's private channel.
    # RU: Запросить фазу замены по закрытому каналу исходной консоли.
    LocalRequest: adt
    {
        operation: int; # Prepare, commit or abort the pending replacement.
        key: string; # Current console run key for Prepare, candidate key otherwise.
        image: array of byte; # Borrowed immutable image during Prepare.
        symbols: array of byte; # Borrowed matching map during Prepare.
        reply: chan of LocalReply; # One acknowledgement, including refusal.
    };

    # EN: Borrow an explicitly selected control file or pair of connected descriptors.
    # RU: Заимствовать явно выбранный файл управления или пару соединённых дескрипторов.
    Target: adt
    {
        pick {
        Flash =>
            state: string; # Exact .state path of the external paired player.
        Dis =>
            commands: ref Sys->FD; # Output to the native debugger.
            results: ref Sys->FD; # Input from the same debugger.
            pid: int; # Exact resident PID, or zero to select the first resident once.
            events: ref Sys->FD; # Required external change stream; nil only for in-process Dis.
            localkey: string; # Private in-VM session key when no descriptor pair is used.
            localrun: chan of LocalRequest; # Console owner, nil for an independent target.
        }
    };


    # EN: Copied watch rows for an acknowledged stop. The rows contain stop-local object IDs.
    # RU: Копии строк наблюдения подтверждённой остановки с номерами объектов этой остановки.
    Watch: adt
    {
        rows: string; # ASCII edges with an optional !hhhh mask. Bit n-1 means Flash object on was fully enumerated.
        partial: int; # The target omitted fields or parts of long previews.
        symbols: string; # Optional ASCII line, column, VFS path, function and named offsets.
        stop: string; # Exact observed stop used to preserve same-stop Watch history.
        page: string; # Query echo, cursor and copied rows for an explicit WatchPage reply.
        frames: string; # Dis selected frame index and comma-separated hex stack captions.
        writable: int; # Supervisor allows typed numeric edits at this stop.
        replay: string; # Dis array ranges copied with a new stop or an acknowledged edit.
    };


    # EN: Keep the old source for line relocation and the accepted local buffer for compilation.
    # RU: Хранить старый текст для переноса строк и принятый локальный буфер для сборки.
    Edit: adt
    {
        path: string; # Canonical workspace source.
        before: string; # Text in the image being debugged.
        after: string; # Accepted compiler input for the replacement.
        buffered: int; # An exact buffer is present, including an empty one.
    };


    # EN: Source error from a refused rebuild, separate from the retained stop.
    # RU: Ошибка исходника при отказе пересборки, отдельно от сохранённой остановки.
    BuildError: adt
    {
        path: string; # Logical path that the compiler reported.
        note: string; # Compiler message for the source editor.
        line: int; # One-based physical line.
        offset: int; # UTF-8 byte offset, or -1 for a line-only error.
        length: int; # Width in bytes.
        source: array of byte; # Immutable compiled buffer, nil for a VFS include.
    };

    # Copied session command. The unique reply must be consumed before reuse;
    # no mutable target object, stack address or interpreter register escapes.
    Request: adt
    {
        id: int; # Nonnegative correlation identity.
        epoch: int; # Exact positive session incarnation.
        operation: int; # Command above.
        target: ref Target; # Attach capability or read-only Flash fallback for Profile.
        point: string; # Breakpoint coordinate. "line N PATH" selects a Flash source in the IDE VFS.
                       # Dis Attach can supply a delegated playback .state path. Dis line points use a matching .sbl.
                       # "pc N HEXPATH" selects a Dis module, including a module entered later.
                       # "instruction" requests a raw Dis Step/Next even if source mapping is available.
                       # SelectTask uses a decimal ID. Empty selects the last observed breakpoint site.
                       # SelectFrame uses the Dis Watch stop key followed by a decimal frame index.
                       # WatchPage uses task, stop, object and cursor, plus the hex member path in Dis.
                       # WatchEdit uses stop, frame, hex path, previous hex and replacement hex.
        edits: list of ref Edit; # Applied source changes, consumed only on Continue or Step.
        reply: chan of Reply; # Required acknowledgement; nil requests ignored.
    };


    # Immutable presentation snapshot. Empty capabilities prohibit run controls;
    # unavailable data is explicit, never substituted with sample target frames.
    Reply: adt
    {
        id: int; # Original correlation identity.
        epoch: int; # Current incarnation, even for rejected stale requests.
        status: int; # Admission status; external controls complete on a subsequent event.
        attached: int; # One after validating the exact endpoint.
        capabilities: int; # Admitted controls.
        source: string; # Read-only source/location panel.
        stack: string; # Read-only target stack panel, unavailable while disconnected.
        data: string; # Read-only locals/module panel; no getter/expression evaluation.
        profile: string; # Read-only process statistics and ranked completed functions.
        watch: ref Watch; # Exact graph at the observed stop, or nil while running.
        changed: int; # Zero on a poll that observed the same state.
        points: string; # Confirmed ASCII source-point rows from the player, or empty.
        pointpartial: int; # The player's status budget omitted source points.
        taskid: string; # Selected task ID, zero for Flash timeline, nil without a selector.
        tasks: string; # Copied ASCII rows of task IDs and lifecycle states.
        taskflags: int; # Bit 0 marks a Dis registry. Bit 1 marks a truncated task list.
        reloaded: int; # Replacement admitted. Retain the UI session.
        diagnostic: string; # Build, admission or breakpoint diagnostic.
        catalog: string; # New SWD source generation and path/offset/size rows.
        events: ref Sys->FD; # Delegated remote change stream: read then request Poll.
        builderror: ref BuildError; # Located compile failure, independent of the target snapshot.
        eventkey: string; # Private in-process change scope; only the IDE reader uses it.
    };

    # Start a disconnected owner for this positive epoch. Shutdown acknowledges
    # then retires it. A non-nil target is acquired only through Attach.
    start: fn(epoch: int): chan of Request;
    # Return the direct child PID for cancellation and retirement on desktop exit.
    starttracked: fn(epoch: int): (chan of Request, int);
};
