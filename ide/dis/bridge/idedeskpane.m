# One independently scheduled Limbo owner per desktop window.
Idedeskpane: module
{
    PATH: con "idedeskpane.dis"; # Matching portable window controller.
    Editor, Console, Help, Vector, Debugger, Terminal: con iota + 1; # Window kind, including the shell pane.
    Snapshot, Input, Open, Save, Build, Diagnostic, SetText, Place, CancelPointer, ExportSelection, CutSelection, PasteSelection, Shutdown: con iota; # FIFO operations.

    FindText, ReplaceText: con iota + 15; # Exact-revision literal search / one atomic ReplaceAll; event.text is replacement.
    VectorControl: con 14; # Revision-bound toolbar command; copied event code, no source coordinates.
    Draw: con 13; # Revision-bound logical canvas gesture; event code=phase, first/second=X/Y.
    DrawStroke: con 17; # Released Brush/Pen or two endpoints of a figure or editing gesture.
                         # Packed points, revision in event.flags, encoding in event.first.
    MarkDiagnostic: con 18; # Revision-bound compiler selection and display; nil event clears.
    FetchSource, SyncSource: con iota + 19; # Paired editor snapshots via a separate exchange.
    SubmitLine, TerminalDelta: con iota + 21; # Committed shell input and pending output only.
    CheckRevision: con 24; # Fetch the exact revision and verify the underlying VFS source.
    Relocate: con 23; # Adopt a chooser's renamed path or detach a removed file, without replacing the live buffer.

    AcceptBoundSource: con 25; # Mark the exact accepted draft revision saved / подтвердить запись ревизии.

    FillOpacityDown, FillOpacityUp, StrokeOpacityDown, StrokeOpacityUp: con iota + 33; # Selected shape.
    FillSwatch: con 37; # Six consecutive palette choices for fill.
    StrokeSwatch: con 43; # Six consecutive palette choices for stroke.
    GradientSwatch: con 49; # Six consecutive palette choices for the second stop.
    LastSwatch: con 54; # Last selectable color in the gradient group.
    ScenePrevious, SceneNext: con iota + 55; # Change the paired view's held exposure.
    SceneFirst, SceneLast: con iota + 57; # Jump to a scene boundary.
    ScenePlay: con 59; # Toggle playback of held root exposures.
    ReadAppearance, ApplyAppearance: con iota + 60; # Query or apply the selected shape style.
    SceneOnion: con 62; # Toggle adjacent held exposures in the scene preview.
    SceneLayerNext, SceneLayerVisibility: con iota + 63; # Select or toggle a scene layer.
    SceneKeyHold, SceneKeyBlank, SceneKeyRemove: con iota + 65; # Edit a root layer key.
    SceneLayerLock, SceneLayerAdd, SceneLayerUp, SceneLayerDown: con iota + 68; # Change layer structure.
    SceneKeyEarlier, SceneKeyLater: con iota + 72; # Move a key to an empty neighboring frame.
    SceneKeyCopyEarlier, SceneKeyCopyLater: con iota + 74; # Duplicate a key to an empty neighboring frame.
    ReadLayerName, ApplyLayerName: con iota + 76; # Read exact selection and rename its layer.
    SceneLayerDelete: con 78; # Remove one unlocked layer with Undo.
    SceneKeyMove, SceneKeyCopy, SceneSeek: con iota + 79; # Explicit source and destination frame.
    ReadSceneDestination, ReadScenePlan: con iota + 82; # Export prompt and revision-bound SWL plan.
    PreviewScene: con 84; # Link the selected frozen SVG through the guest movie owner.
    PreviewSceneAS3: con 85; # Build the selected frozen SVG as a SWF 9 project / собрать проект SWF 9.
    ExportSceneAS3: con 86;  # Open an export field for SWF 9 / открыть поле экспорта SWF 9.
    ReadObjectScript, ApplyObjectScript: con iota + 87; # Read a placement or update its bound dialect / код объекта.
    MakeObjectClip: con 90; # Wrap a standalone SVG path / превратить плоский SVG-контур в клип.
    ReadLibraryClip, ApplyLibraryClip, ReadKeyArt, ApplyKeyArt: con iota + 91;
    ReadStaticArtwork, ApplyStaticArtwork: con iota + 95; # Static clip graphic draft / графика статического клипа.
    ReadBounds, ReadUnion, ReadDifference, ReadIntersection: con iota + 97; # Selected path / выделенный контур.
    ApplyBounds, ApplyUnion, ApplyDifference, ApplyIntersection: con iota + 101; # One edit / одна правка.
    DeleteVectorSelection: con 106; # Remove selected vector parts / удалить выделенные части.
    SceneKeyMotion, SceneKeyStop, SceneKeyShape: con iota + 107; # Toggle flags on the selected key / переключить флаг выбранного ключа.
    ReadFrameLabel, ReadFrameRate, ReadFrameMinimum: con iota + 160; # Timeline prompts / поля таймлайна.
    ApplyFrameLabel, ApplyFrameRate, ApplyFrameMinimum: con iota + 163; # Bound edits / привязанные правки.
    ReadFrameSource, ImportFrameSource, ExportFrameSource: con iota + 166; # Frame AS2 / код кадра.
    ReadImageImport, ApplyImageImport: con iota + 172; # Root-scene import / импорт в сцену.
    ReadLibraryRemoval, ApplyLibraryRemoval: con iota + 174; # Review page and atomic delete / страница ссылок и удаление.
    ApplyLibraryUpdate: con 176; # Replace a MovieClip exposure / заменить экспозицию MovieClip.
    FrameSourceAS1: con 180; # Shelf edit, load, save, clear / команды полки в этом порядке.
    # Frame token with dialect in id, or clip exposure offset with clip serial in id.
    # Идентификатор кадра с диалектом в id либо смещение клипа с его серией в id.
    RevealBoundSource: con 188;
    ReadPlacedClip: con 189; # Revision, exposure in id, document coordinates / ревизия, кадр в id, координаты документа.
    SceneLayerMask: con 191; # Layer in first, mask in second, from 1. Zero mask clears. / Слой в first, маска в second, от 1. Ноль снимает маску.
    LibrarySelect: con 1<<8; # Start a canvas-opened library draft with the arrow / открыть черновик с холста со стрелкой.
    FrameSourceAS3: con 184; # Shelf edit, load, save, clear / команды полки в этом порядке.
    PlaceLibraryAsset: con 171; # Place a catalog entry / разместить запись библиотеки.
    # Apply uses a frame number for import (id=0) or a tab token (id=1).
    # Apply принимает номер кадра при импорте (id=0) или привязку вкладки (id=1).
    ClearFrameSource, ApplyFrameSource: con iota + 169;
    DrawFillColor, DrawStrokeColor, DrawBrushMode, DrawSwapColors, DrawDefaultColors, DrawBrushTip: con iota + 220; # RGB or brush setting in event.first.
    TransformSelection, TransformDuplicate: con iota + 226; # Mode in id, two biased hundredth values in first/second.
    CreateTimeline: con 105; # Promote editable SVG / создать сцену из рисунка.
    StrokeLocalOutline: con 9; # Five hex digits of brush origin, then an AS contour / начало мазка и контур AS.
    StrokeSavedOutline: con 13; # Origin and captured color before the contour / начало и цвет перед контуром.
    StrokeSceneBrush: con 15; # Captured exposure and RGB followed by AS outline / экспозиция и цвет перед контуром AS.
    StrokePencil: con 14; # Exposure, line or dot flag, path / экспозиция, признак линии или точки, контур.
    StrokeFigure: con 10; # Complete primitive contour with the figure's one-unit line / готовый примитив с линией в одну единицу.
    StrokeSelect: con 7; # Two AS3 arrow points / две точки стрелки AS3.
    StrokeWhole: con 8; # Double click on the same point / двойной щелчок в той же точке.
    StrokeBrush: con 6; # Packed Brush points, refine as curves / точки векторной кисти.
    StrokePath: con 5; # Completed cubic pen / готовый контур пера.
    StrokePivot: con 4; # Press, release and rotation origin / нажатие, отпускание и центр поворота.
    StrokePoints: con 0; # Five hex digits per logical point.
    StrokeTimed: con 1; # Appends six digits of elapsed time.
    StrokeOutline: con 2; # Canonical outline bytes.
    StrokeExtend: con 3; # Two node points with Ctrl held at the press.


    # First compiler error in a source snapshot. Первая ошибка в снимке исходника.
    Failure: adt
    {
        file: string; # Included file path, or empty for the built source.
        note: string; # Plain compiler text.
        line: int; # One-based physical source line.
        offset: int; # UTF-8 byte offset, or -1 for a line.
        length: int; # UTF-8 byte length, possibly zero.
        includesource: array of byte; # Exact compiled include buffer, nil when read through VFS.
    };


    # Borrowed label and half-open scalar span. Paired spans are absolute.
    # Native snapshots use body coordinates and -1/-1 outside the visible range.
    # Сообщение и полуинтервал в символах. В парном режиме координаты абсолютны.
    # В локальном снимке они относительны, -1/-1 означает позицию вне вида.
    Annotation: adt
    {
        note: string; # Compiler text, limited to 240 scalars for the desktop envelope.
        line: int; # One-based physical source line.
        first: int; # Inclusive scalar offset, or -1.
        last: int; # Exclusive scalar offset, or -1.
        serial: int; # Repeat navigation in the same revision without changing the source.
    };

    Request: adt
    {
        id: int; # Nonnegative correlation identity.
        operation: int; # Operation above.
        text: string; # Open/Save path or console replacement text.
        # Place: Request kind, code begin/move/end=1/2/3, flags exact source revision,
        # first absolute scalar offset, second Shift 0/1 (begin only). Nil rejects.
        # CutSelection/PasteSelection require Request kind, flags=source revision,
        # first/second=the exact ordered full selection captured from a fresh reply.
        # For Vector these are opaque figure ordinals [selected,selected+1),
        # or0/0 with no figure; transfer is bounded self-contained SVG.
        # Cut follows a successful session clipboard acknowledgement; Paste text is bounded.
        # CancelPointer drops the gesture without changing selection/modifiers.
        # Draw requires Request kind, code=phase1..3, flags=shown revision,
        # first/second=logical X/Y and empty text. VectorControl requires Request
        # kind, code1..32, flags=committed revision, zero coordinates/empty text
        # and an idle gesture. Both produce one ordinary pane acknowledgement.
        # MarkDiagnostic: text is the note. Request event code is physical line,
        # flags is revision, first/second are byte offset/length. Offset -1
        # selects that line. Event id 2 also verifies a borrowed source snapshot
        # in event.text before selecting an included file.
        # Event id 3 uses zero-based scalar columns on the same line and also
        # verifies event.text. A negative end column selects through line end.
        event: ref Uibridge->Message; # Input keyboard/text/focus, or a checked value proposal.
        includes: array of (string, array of byte); # Build-only copied source overlays.
        reply: chan of Reply; # Required unique acknowledgement.
    };

    Reply: adt
    {
        id: int; # Original request ID.
        status: int; # Idecore status or mapped Invalid/Conflict.
        kind: int; # Window kind above.
        path: string; # Actual editor destination; empty for untitled/non-editor.
        body: string; # At most 200 Unicode scalars around the current caret.
        revision: int; # Actual document revision, zero for non-editor windows.
        saved: int; # Saved revision, never changed by Build or Snapshot.
        first: int; # Original source offset of body.
        caret: int; # Body-relative bounded caret.
        anchor: int; # Body-relative clipped selection anchor; full endpoint stays private.
        rangefirst: int; # Full ordered source selection start, not a clipped viewport coordinate.
        rangelast: int; # Full ordered source end, excluded.
        transfer: string; # ExportSelection only: complete bounded selection; never native UI metadata.
        line: int; # One-based logical source line containing the viewport start.
        diagnostic: string; # Plain build/error metadata, bounded by the caller before UI publication.
        drawing: string; # Legacy synchronous vector snapshot; empty for notified/segmented owners.
        parts: array of string; # Immutable geometry segments for notified owners; caller never mutates.
        ink: int; # Cumulative preview token; sender fences the exact outgoing parts before delivery.
        colors: string; # Editor: palette classes. Paired Vector Snapshot: optional sixteen-byte paint records in path order.
        failure: ref Failure; # Build/Diagnostic only; first located compiler error.
        annotation: ref Annotation; # Body-relative error label for this revision, if any.
        artifact: array of byte; # Immutable compiled image for a test or debug run.
        symbols: array of byte; # Immutable source map for that exact debug image.
        launchsource: string; # Compiled text, or the VFS baseline for CheckRevision.
    };

    # Create an exclusive process and ordinary channel. Editor owns a real Idecore
    # and optional compiler panel; other kinds own separate text. Return nil on
    # invalid kind/missing dependencies. No UI/native heap pointer escapes.
    start: fn(kind: int, path, text: string): chan of Request;

    # Same owner, with best-effort ready notifications carrying the stable pane identity.
    # Buffered notices and positive identity enable lazy source analysis or deferred
    # vector geometry. Nil/zero uses start semantics (synchronous vector refinement);
    # missing optional scanners still keep plain text.
    # Notified vector replies expose immutable parts and ink fence instead of
    # copying the complete drawing string. No mutable document or native pointer
    # is sent through readiness notifications.
    startlibrary: fn(text: string, mode: int, notices: chan of int, identity: int): chan of Request;
    startlibraryat: fn(text: string, mode, frame, age: int, notices: chan of int, identity: int): chan of Request;
    startnotified: fn(kind: int, path, text: string, notices: chan of int,
                      identity: int): chan of Request;
};
