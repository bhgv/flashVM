# A typed Limbo owner for the MovieClip desktop, independent of rendering/OS pointers.
Idedesktop: module
{
    PATH: con "idedesktop.dis"; # Matched layout/gesture implementation.
    ScopeVectorVersion: con 5; # Projected exterior beneath a placed edit / окружение редактируемого экземпляра.
    OnionVectorVersion: con 4; # Three bounded view streams / три ограниченных потока представления.
    RasterVectorVersion: con 3; # Counted path stream with a bitmap suffix / контуры с добавлением растра.
    VectorVersion: con 2; # Explicit private UI stream revision; unrelated to Dis64 formats.
    VectorBegin: con 65576; # Staged vector pane/revision and full byte count. AS3 adds serial and optional retained block.
    VectorData: con 65577; # Ordered ASCII hex fragment, same view ticket and pane.
    InkStroke: con 65578; # One released portable stroke, fragment format in desktop-ink.b.
    PaletteView: con 65579; # View: base ticket, new ticket, ItemView count. Empty Request: resend a complete view.
    WindowPlaces: con 65580; # Request: base, count, zero and 56 ASCII bytes per placement. View: base, new ticket, ack.
    InputAck: con 65581; # View: current ticket for an input transition with no scene change.
    ChromeEvent: con 65582; # AS chrome action. Viewport reply carries scroll and signed pan in two payload words.
    AppearanceModal: con 65599 + 1; # Reserved desktop modal state for exact vector appearance.
    LayerNameModal: con 65601; # Reserved modal state for the selected scene layer.
    SceneKeyDrop: con 65602; # Request: layout, release point, slot/revision/source/target/mode.
    SceneExportModal: con 65603; # Reserved modal state for the SWF destination.
    ObjectNotice: con 65604; # Script receipt or diagnostic / подтверждение или диагностика скрипта.
    LibraryRemovalView: con 65606; # View ticket, language, review identity and one usage page.
    DesktopAppearanceView: con 65605; # Theme and editor size receipt / ответ о теме и кегле.
    BoundsModal, UnionModal, DifferenceModal, IntersectionModal: con iota + 65610; # Geometry / геометрия.
    LabelModal, RateModal, MinimumModal: con iota + 65614; # Timeline / таймлайн.
    FrameImportModal, FrameExportModal: con iota + 65617; # AS2 file / файл AS2.
    ImageImportModal: con 65619; # Workspace image path / путь к растру.
    VectorField: con 1<<24; # 1..4 geometry, 5..9 timeline / геометрия и таймлайн.
    SceneExportField: con 1<<23; # FieldValue first-word flag for a SWF destination.
    LayerNameField: con 1<<22; # FieldValue first-word flag for a layer name prompt.
    ChromeLabels: con 65583; # Flags=0 for publication or request ticket for preference receipt; first=start, second=language.
    LanguageStore: con "/.flashvm-as3-language"; # Workspace-owned ASCII preference: 0 English, 1 Russian.
    DiagnosticView: con 65584; # View: ticket, pane, physical line and two scalar words followed by the error note.
    SourceView: con 65585; # View: ticket, pane, revision, then instance/saved/focus words and language.
    SourceSearch: con 65586; # Confirmed search or replacement for the local AS buffer.
    TerminalView: con 65587; # Staged terminal slot, ownership generation and focus.
    TerminalOutput: con 65588; # Slot generation, slot, status and appended terminal text.
    VectorView: con 65589; # Staged SVG generation and revision; flags: bit 0 active, bit 1 reuse preceding AS3 geometry. Scene cursor and paint follow.
    # AS3 catalog fragments for this ticket, slot and revision start with m, ASCII offset and total.
    # Фрагменты каталога AS3 для того же билета, окна и ревизии начинаются с m, смещения и длины ASCII.
    VectorRetainGeometry: con 1<<1; # VectorView reuses the same owner's prior bytes / VectorView использует предыдущие байты того же владельца.
    FieldValue: con 65590; # View: layout ticket, packed caret/mode/slot, anchor and initial text. Request: field ticket, first=1 for document-owner search, final text.
    WorkspaceEdit: con 65591; # Request: chooser ID, operation, path scalars, path+name. Reply: chooser ID, status and diagnostic.
    FileFieldRefused: con 65592; # View: stable file ticket, status and diagnostic.
    WatchView: con 65593; # View: watch pane and flags, ASCII fragment offset and total.
    BreakpointView: con 65594; # View: breakpoint rows. Flags: partial; first: byte offset; second: total bytes.
    DebugSourceView: con 65596; # View: counted source index fragments.
    DebugTaskView: con 65595; # View: selected task ID and complete ASCII task rows.
    RunAsset: con 65597; # Mode, fragment offset, total ASCII size, immutable encoded launch data.
    SearchField: con 65598; # View ticket, mode 1/2/3 (find/needle/replacement); mode 0 reports result, second=1 keeps the prompt open for retry.
    DebugStatusView: con 65599; # Attached/local/stopped bits, command ID, Watch slot, separated source/locals summaries.
    ChromeTool, ChromeSelect, ChromeMaximize, ChromeViewport: con iota + 1;
    ChromeLanguage: con 9; # ChromeEvent: current view ticket, language ordinal, no text.
    ChromeRecent: con 8; # App-owned one-based saved-file slot.
    ChromeReorder: con 10; # Current ticket, source shelf slot and one payload word naming the destination slot.
    ChromeScene: con 11; # Current ticket, focused scene operation and one word with the target slot.
    ChromeWorkspace: con 12; # Current ticket, workspace action, optional four-word viewport rectangle.
    ChromeObject: con 13; # Dialect and pane identity, revision, point, optional brush token / диалект, окно, ревизия, точка, идентификатор мазка.
    ChromeLibrary: con 15; # Focused vector library and key commands / команды библиотеки векторного окна.
    # Action 20 addresses a canvas pick with slot, generation, revision, X, Y and exposure.
    # Действие 20 адресует щелчок по холсту слотом, поколением, ревизией, X, Y и кадром.
    ChromeAppearance: con 14; # Workspace appearance option / настройка внешнего вида.
    ChromeOpen: con 7; # Workspace path selected by the local file chooser.
    ChromeResize: con 6; # Root key and four hex words: signed left, top, width, height.
    ChromeFocus: con 5; # Local pane focus. Reply: base ticket, new ticket, focused slot.
    VectorEditor: con 17; # Create another independently owned vector document.
    BeginView: con 65569; # flags=last processed drop, width/height, ticket/count/scroll/scale/pan/reveal.
    ItemView: con 65570; # Stable MovieClip ID and copied descriptor. In PaletteView, ID 0 marks a batch.
    ColorsView: con 65575; # Same view ticket; pane/revision plus ASCII palette, no geometry/input ack.
    EndView: con 65571; # Commit scene; first=vector count1..8 permits private-stream join,0 is legacy.
    PalettePress: con 14; # Paired one-contact press over a palette toolbar button.
    PalettePhase: con 16; # Layout validates the shown toolbar cell before opening its palette.
    ContactCancel: con 11; # Native pointer subcode: added contacts cancel a provisional one-finger tap.
    PointerEvent: con 65572; # Pixel/phase proposal carrying the completed view ticket.
    ConfirmCard: con 151; # Fixed close confirmation panel.
    ConfirmDiscard: con 152; # Discard button.
    ConfirmCancel: con 153; # Cancel button.
    ConfirmInset: con 368; # Right-anchored compact close dialog, including the toolbar inset.
    ConfirmHeight: con 91; # Close confirmation panel height.
    ConfirmButtonY: con 67; # Absolute top of the close confirmation buttons.
    ConfirmButtonHeight: con 24; # Close confirmation button height.
    UnflushedClose: con 2; # Paired close request ID or Ctrl+W second argument: local edits could not be uploaded.
    AnimationClock: con 65574; # Bounded replay visual-clock acknowledgement; no layout/source mutation.
    ResizeEvent: con 65573; # Ticket-bound native canvas proposal.
    Docked: con 1; # Initial shelf card with no table window.
    Parked: con 2; # Initial utility pane: no window or shelf card until first reveal.
    RevealDocked: con 3; # Update: unfold a docked window without moving focus.
    SetSourceContainer: con 24; # Named movie source group / именная группа исходников.
    RecentLabels: con 15; # Application-owned sanitized labels; body has four LF-separated lines.
    RailScroll: con 14; # Ticket-bound wheel delta x, physical y, window2/3 selects the rail.
    SetContainer: con 13; # window=document, phase=container0..8, x=tool family1/2/3; zero detaches.
    GroupEditor, DetachEditor: con iota + 18; # MDI/SDI commands for the active document.
    MaxCaption: con 96; # Scalars; longer vector captions include tool/fill/width status.
    MaxPaneText: con 232; # Title+body scalar budget preserves bounded UTF-8 envelopes.
    CloseParent: con 13; # Base parent code for an SDI window's local close control.
    MaxWindows: con 8; # Bounded independent window processes in this first shell.
    View, Update, Pointer, Scroll, Tool, Resize, Select, Cancel, Remove, Activate, TextHit, Shutdown: con iota; # FIFO operations.
    PaneHit: con 16; # Ticket-bound frontmost pane hit including its header.
    PlaceWindows: con 17; # Mirror one ordered batch of FlashVM's window state.
    PlaceViewport, MaximizeWindow, ChromeAction: con iota + 18; # AS presentation and layout commands.
    SizeWindow: con 21; # Validated paired border drag; x/y=origin, caret/anchor=width/height.
    ReorderShelf: con 22; # Move window to the rank of the shelf slot in x; keep the document owners and focus.
    WorkspaceView: con 23; # Workspace action in window; box left/top/right/bottom in x/y/caret/anchor.
    RaisedBodyHit: con 25; # Validate a locally raised pane's body for an AS selection.
    PlaceScopedWindow: con 26; # Match an SDI draft to x=scene pane / совместить черновик с окном сцены.
    ResetScale, ResetPosition, DockAll, RestoreAll, ZoomFrame: con iota + 1; # Typed workspace view actions.
    ZoomOut, ZoomIn: con iota + 6; # Visible scale steps on the workspace shelf.
    StyleTableMax: con 268435456; # Root was maximized within the table stack.
    StyleManualSize: con 536870912; # Root has authored width and height in table pixels.
    MinWindowWidth: con 220; # Smallest usable horizontally resized pane.
    MinWindowHeight: con 140; # Smallest usable vertically resized pane.
    MaxWindowExtent: con 2048; # Upper bound for manual pane resizing in table pixels.
    MaxViewportExtent: con 4096; # Native desktop dimension and maximum maximized pane extent.
    MaxRootTop: con 7 * MaxViewportExtent; # Loose wire bound for seven pages; the layout clips to the current table.
    Ok, Invalid, Conflict: con iota; # Explicit layout/input admission.
    OpenFile, SaveFile, Compile, NewEditor, Debugger, Help, Quit, CloseEditor, ClipboardTool, ShowAll, MaxNorm, Focus, CancelClose, CopySelection, CutSelection, PasteSelection: con iota + 1; # Tool/activation actions.

    # Absolute state of one visible or docked table root. The pixel origin is the
    # unscaled table; the client supplies these values after applying its layout.
    # Положение корня окна в пикселях немасштабированного стола после локального
    # применения. Скрытое окно сохраняет нормальное положение.
    Placement: adt
    {
        key: int; # Document 1..8, container 13..19 or 28.
        x: int; # Left in table pixels, signed.
        y: int; # Top in table pixels.
        focus: int; # Focused document when known, or zero to use the root selection.
        hidden: int; # 1 docks the root, 0 displays it.
        zoom: int; # Zero preserves the existing extent, 50..180 applies a new window scale.
    };

    Request: adt
    {
        id: int; # Nonnegative correlation identity.
        operation: int; # Operation above.
        ticket: int; # Exact view for Pointer/Scroll/TextHit/PaneHit/RaisedBodyHit; zero for controller updates.
        window: int; # Update/Select/Activate/Remove/TextHit/PaneHit: 1..8 ID; Tool: action.
        x: int; # Pointer pixel X; Scroll delta in pixels; Resize width; Update placement neighbor.
        y: int; # Pointer pixel Y; Resize height; Update 1 enables adaptive placement.
        phase: int; # Pointer 1/2/3 mouse, 4/5 window/table zoom, 6 native double-click/tap, 9/10/11 two contacts, 13/14/15 three contacts, 16 palette press.
        title: string; # Update: at most 32 Unicode scalars.
        body: string; # Update: at most 200 Unicode scalars.
        caret: int; # Update: body-relative caret, -1 hides it.
        anchor: int; # Update: clipped body-relative anchor, -1 hides selection.
        line: int; # Update: one-based source line, zero for non-editor panes.
        reply: chan of Reply; # Required unique acknowledgement.
        placements: array of Placement; # Borrowed immutable batch for PlaceWindows.
    };

    Item: adt
    {
        id: int; # Stable local MovieClip slot, 1..95; never a native object address.
        parent: int; # 0 stage, 1 table, 2/3 rails, 4 overlay; 5..12 are MDI roots 1..8; 13..20 are SDI windows 1..8.
        mirror: int; # Zero, or the source window ID for a live scaled MovieClip view.
        x: int; # Signed parent-local pixels; negative windows can pass under the left rail.
        y: int; # Parent-local pixels, before table translation.
        width: int; # Positive local width.
        height: int; # Positive local height.
        style: int; # Low 3 bits: paper/active/dark/help/muted/transient; upper bits: source line.
        text: string; # Counted Unicode title/body, never script evaluated.
        caret: int; # Text-relative caret or -1; source ownership stays on Dis.
        anchor: int; # Text-relative clipped anchor or -1; no source authority.
    };

    Reply: adt
    {
        id: int; # Correlation identity.
        status: int; # Ok/Invalid/Conflict.
        ticket: int; # Monotonic layout epoch; stale gestures are cancelled.
        scroll: int; # Nonnegative table translation magnitude.
        focus: int; # Focused window ID.
        drawer: int; # Expanded tool or zero.
        action: int; # Tool/Focus/CloseEditor/CancelClose proposal; zero otherwise.
        zoom: int; # Uniform table MovieClip scale, 10..180 percent.
        pan: int; # Signed physical horizontal viewport translation, -4096..4096 pixels.
        reveal: int; # Explicit reveal epoch; visual interpolation never changes source geometry.
        items: array of ref Item; # Independent scene values for MovieClip presentation.
    };

    # Remove forgets presentation only after the application retires its source
    # owner. It rejects system slots 2/3 and cancels gestures; it never sends a
    # document Shutdown or discards source text. New Update begins at grid position.
    # Spawn a new layout/gesture owner; windows remain separately owned channels.
    # No native/AS objects are stored. Shutdown acknowledgement is terminal.
    start: fn(): chan of Request;
};
