// Copyright (c) 2026 bhgv
// EN: Install the event-driven desktop after the owner loads the SWF.
// RU: Установить обработку событий desktop после загрузки SWF владельцем.
desktopFrontDepth = 10;
desktopSign = "89abcdef";
desktopPaletteLayerDepth = 6;
desktopDialogLayerDepth = 7;
desktopPaletteButtons = "|64|65|43|45|66|70|";
desktopPaletteSeparator = String.fromCharCode(31);
desktopPresentation = 0;
desktopDragSequence = 0;
desktopDragQueue = [];
desktopPaneWorkers = [];
desktopEditors = [];
desktopEditorExchanges = [];
desktopEditorActive = 0;
desktopCodeCatalogs = [];    // EN/RU: Per-language cached builtin rows / кэш встроенных объявлений по языкам.
desktopCodeScroll = false;  // EN/RU: Captured completion scrollbar / захват полосы подсказок.
desktopCodeHold = false;    // EN/RU: Pending library long tap / ожидание долгого тапа на полке.
desktopFileSerial = 0;
desktopFileDialog = false;
desktopFileFolder = "/";
desktopFileEditOutgoing = ""; // EN/RU: Queued VFS edit / команда файлового диалога в очереди.
desktopTerminals = [];
desktopShellScrollCapture = false;
desktopSVGScrollCapture = false;
desktopContentPan = false;    // EN/RU: Captured content gesture / захват прокрутки содержимого.
desktopShellActive = 0;
desktopSVG = [];
desktopSVGActive = 0;
desktopClipWindowSerial = 0; // EN/RU: Window identity counter / счётчик окон кода.
desktopClipFocus = false;    // EN/RU: Focused draft or false / активный черновик.
desktopClipPointer = false;  // EN/RU: Floating window capture / захват окна.
desktopCrashReport = false; // EN/RU: Open report window / открытое окно отчёта.
desktopCrashReportRevision = 0 - 2; // EN/RU: Last report publication / последняя публикация отчёта.
desktopNotes = [];           // EN/RU: Live text windows / открытые текстовые окна.
desktopNotePointer = false;  // EN/RU: Note drag fallback / запасной захват окна текста.
desktopClipMenuTicket = 0;   // EN/RU: Current context request / текущий запрос меню.
desktopClipMenu = false;     // EN/RU: Live context menu / открытое меню.
desktopClipHold = false;     // EN/RU: Pending single-finger hold / ожидаемое удержание.
desktopClipRetirement = false; // EN/RU: Deferred owner close / отложенное закрытие владельца.
desktopClipRetireWire = "";    // EN/RU: Approved close request / подтверждённое закрытие.
desktopLibraryRemoval = false; // EN/RU: Active usage review / открытый список ссылок.
desktopChromeArt = [];
desktopScenePaletteContact = false;
desktopScenePalettesDirty = false;
desktopEditorShift = false;
desktopTutorialMode = 0;
desktopTutorialLanguage = 0;
desktopTutorialCategory = 0;
desktopTutorialLesson = 0 - 1;
desktopTutorialPage = 0;
desktopTutorialFocused = false;
desktopEditorResume = "";
desktopFrontWidth = 0;
desktopFrontHeight = 0;
desktopResizeWidth = 0;
desktopResizeHeight = 0;
ideDraw = [];
desktopArt = [];
desktopOutgoing = "";
desktopVectorJobs = [];
desktopVectorCache = [];
desktopNotifications = styxTerminal.enableNotifications();
if (hostInput) {
    hostInput.desktopIdeWindow = true;
    desktopInputEnabled = hostInput.enable();
    desktopResizeEnabled = hostInput.enableResize(240, 160, 2048, 2048);
    if (desktopResizeEnabled) {
        // EN: Report the live SDL client area through the classic Stage API.
        // RU: Сообщать текущий размер клиентской области SDL через классический Stage.
        Stage.scaleMode = "noScale";
        Stage.align = "TL";
    }
    desktopLocalChrome = !(!hostInput.get("accept"));
    if (desktopLocalChrome) {
        desktopChromeStarted = _root.startDesktopChrome();
    }
}
