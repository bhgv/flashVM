# Copyright (c) 2026 bhgv
# EN: Toolbar groups and their application commands for the Limbo desktop.
# RU: Группы тулбара и их прикладные команды для рабочего стола Limbo.
Idetools: module
{
    PATH: con "idetools.dis"; # Matching module resource.
    Count: con 11; # Palettes plus the explicit frequent-command exceptions.
    RightWidth: con 60; # Physical right shelf including its graduated inner edge.
    ButtonWidth: con 44; # Common button width.
    ButtonHeight: con 27; # Common button height.
    ButtonStep: con 32; # Vertical spacing including gaps.
    ButtonTop: con 8; # First button with the same padding as the left shelf.
    ShelfTop: con 8; # Content inset inside the left shelf.
    ButtonLeft: con 10; # Shelf-local left edge; six pixels remain to its right.
    Windows: con 36; # View/group commands, outside the four recent-path action slots.
    Build: con 3; # Compile a source revision, also owns the build palette.
    Debug: con 5; # Open debugger panels, also owns the debug palette.
    DebugFlash, DebugDis, DebugPause, DebugContinue, DebugStep, DebugNext, DebugBreak, DebugClear, DebugDetach, DebugProfile:
        con iota + 37; # Debug palette actions forwarded to the typed session.
    BuildDiagnostic: con 47; # Select the current source diagnostic.
    BuildLog: con 48; # Reveal the shared build console.
    RunBuffer: con 62; # Build and launch the current Limbo buffer.
    CompileBuffer: con 63; # Check the selected buffer through the FIR frontend.
    DebugBuffer: con 64; # Start a local debugger for the selected project.
    BuildTerminal: con 49; # Open or reveal the interactive shell window.
    DebugWatch: con 50; # Open or reveal the debugger's live Watch pane.
    DebugTransport: con 51; # Open or refresh diagnostics for both StyxRPC owners.
    DebugTaskSelect: con 52; # Select a task from the paired Watch task list.
    DebugSymbols: con 57; # Attach an additional pair of selected SWF/SWD files.
    DebugWatchPage: con 58; # Read the next fields of a stopped Flash object or Dis array.
    DebugDisOpIn, DebugDisOpOver: con iota + 59; # Step one Dis instruction or call, ignoring source line ranges.
    DebugWatchEdit: con 65; # Compare and edit one retained Dis scalar.
    DebugDisDisplay: con 67; # Choose a playback-only SWF for the current Dis session.
    UseLimbo: con 66; # Reclassify the active unsaved editor without changing its buffer.
    DebugFrameSelect: con 61; # Select an exact frame in a retained Dis stack.
    DebugPauseAll: con 55; # Pause the Flash timeline and current workers.
    DebugContinueAll: con 56; # Resume the Flash timeline and current workers.
    DebugFinish: con 54; # Leave the current call from Attached Movie.
    DebugRestart: con 71; # Restart the IDE-owned debug target.
    ApplyScriptTest: con 75; # Apply and preview a script / применить скрипт и показать ролик.
    DebugStop: con 72; # End an IDE-owned run or detach from an external target.
    NewLimboApplication, NewAS3Application: con iota + 73; # Open an editable, runnable application draft.
    OpenHelpExample: con 76; # Open an independent language-specific draft from installed help.
    identity: fn(index: int): int; # Stable MovieClip ID for one toolbar ordinal.
    index: fn(action: int): int; # Toolbar ordinal for a command, zero if palette-only.
    Files, Edit, Search, Undo, Redo, Find, Replace, SaveAs, NewLimbo, NewAS1, NewAS2, NewAS3, Recent: con iota + 20; # App actions; existing1..19 stay unchanged.
    name: fn(index: int): string; # One-based toolbar caption; empty outside bounds.
    action: fn(index: int): int; # One-based toolbar action; zero outside bounds.
    palette: fn(action: int): int; # Whether this action opens a command palette.
    rows: fn(action: int): array of string; # Copied row labels, including session recent entries.
    command: fn(action, row: int): int; # Row action; zero means invalid.
};
