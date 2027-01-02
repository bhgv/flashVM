# Copyright (c) 2026 bhgv
# EN: Keep desktop session state and the pending input command.
# RU: Хранить состояние рабочего стола и команду текущего события.


# EN: The desktop event loop owns this state. Workers receive channels and snapshots.
# RU: Состоянием владеет цикл событий рабочего стола. Рабочим потокам передаются каналы и снимки.
# EN: One copied command waiting behind a pending debugger request.
# RU: Копия одной команды, ожидающей завершения запроса отладки.
DeferredDebug: adt
{
    action: int; # Exact palette/browser action / команда панели или исходника.
    point: string; # Exact optional coordinate / необязательная координата.
    origin: chan of Idedeskpane->Request; # Pane that owned focus / исходное окно.
};

# EN: Exact immutable vector body last delivered to one AS3 pane owner.
# RU: Последнее неизменяемое тело геометрии, переданное владельцу окна AS3.
PublishedVector: adt
{
    owner: chan of Idedeskpane->Request; # Pane generation / поколение окна.
    serial: int;                        # Identity of the bytes / номер набора байтов.
    parts: array of string;             # Ordered immutable ASCII / неизменяемые части ASCII по порядку.
};


DesktopState: adt
{
    paired: int;                             # Paired geometry and text mode / Парный режим геометрии и текста.
    sys: Sys;                                # Namespace, files and diagnostics / Пространство имён, файлы и диагностика.
    startpage: int;                          # Cold launch / запуск без исходника.
    recents: Iderecent;                      # Recent path policy / Правила списка недавних файлов.
    codec: Uibridge;                         # Presentation message codec / Кодек сообщений представления.
    host: Unibus;                            # Desktop host attachment / Подключение рабочего стола к хосту.
    panes: Idedeskpane;                      # Pane owner service / Служба владельцев окон.
    desk: Idedesktop;                        # Layout owner service / Служба владельца раскладки.
    picking: Idepick;                        # Pointer hit testing / Определение цели указателя.
    fields: Idefield;                        # Dialog input service / Служба ввода в диалогах.
    policy: Ideinput;                        # Editing input policy / Правила ввода при редактировании.
    clips: Idedeskclip;                      # Session clipboard service / Служба буфера обмена сеанса.
    files: Idefileops;                       # Checked file operations / Файловые операции с проверками.
    tools: Idetools;                         # Desktop tool definitions / Определения инструментов рабочего стола.
    bulk: Idebulk;                           # Geometry sender service / Служба передачи геометрии.
    scriptcontrol: Processctl;               # Worker process control / Управление рабочими процессами.
    scriptreader: int;                       # Script diagnostic reader PID / PID чтения диагностики скриптов.
    scriptnotices: chan of ref Scriptfault;  # Completed script diagnostics / Диагностика от скриптов.
    parkedfaults: chan of ref Scriptfault;   # Idle source during gestures and dialogs / Канал без отправителя во время жестов и диалогов.
    scriptfault: ref Scriptfault;            # Pending editor diagnostic / Диагностика для показа в редакторе.

    notices: chan of int;                            # Pane identities with updates / Номера окон с обновлениями.
    parkednotices: chan of int;                      # Idle notice source during stroke assembly / Канал без отправителя при сборке штриха.
    inktransfer: ref PairedInk;                     # Incomplete document write / Незавершённая передача контура.
    terminalnotices: chan of int;                    # Terminal output notices / Уведомления о выводе терминала.
    previewanswers: chan of ref VectorPreview;       # Completed preview builds / Готовые сборки запуска сцены.
    previewcache: ref VectorPreview;                 # Last AVM1 Test Movie / последний тестовый ролик AVM1.
    as3previewcache: ref VectorPreview;              # Last AS3 Test Movie / последний тестовый ролик AS3.
    debugpreviewcache: ref VectorPreview;            # Last Debug Movie snapshot / последний снимок отладочного ролика.
    previewbusy: int;                                # One build in flight / Одна активная сборка.
    terminaldirty: int;                              # Repaint deferred during a gesture / Перерисовка, отложенная на время жеста.
    windows: array of chan of Idedeskpane->Request;  # Pane owners by slot / Владельцы окон по номерам.
    shown: array of Idedeskpane->Reply;              # Last copied pane snapshots / Последние снимки окон.
    publishedtitles: array of string;                # Captions accepted by layout / Заголовки, принятые раскладкой.
    active: int;                                     # Focused one-based window slot / Номер активного окна с единицы.
    drawing: int;                                    # Vector gesture owner slot or zero / Номер окна рисования или ноль.
    pointing: int;                                   # Text selection owner slot or zero / Номер окна выделения текста или ноль.
    drawx: int;                                      # Last logical stroke X / Последний X штриха в логических координатах.
    drawy: int;                                      # Last logical stroke Y / Последний Y штриха в логических координатах.
    control: int;                                    # Current Ctrl state / Текущее состояние Ctrl.
    shift: int;                                      # Current Shift state / Текущее состояние Shift.
    width: int;                                      # Admitted desktop width in pixels / Принятая ширина стола в пикселях.
    height: int;                                     # Admitted desktop height in pixels / Принятая высота стола в пикселях.
    refresh: int;                                    # Request fresh pane snapshots / Запрос свежих снимков окон.
    finished: int;                                   # Stop after the current update / Завершение после текущего обновления.

    mdi: Idemdi;                              # Document grouping service / Служба группировки документов.
    membership: chan of Idemdi->Request;      # MDI registry owner / Владелец реестра MDI.
    mdirevision: int;                         # Last confirmed MDI revision / Подтверждённая ревизия MDI.
    families: array of int;                   # Source family by slot / Семейство исходника по номеру окна.
    clipboard: chan of Idedeskclip->Request;  # Session clipboard owner / Владелец буфера обмена.
    layout: chan of Idedesktop->Request;      # Layout owner / Владелец раскладки.
    request: Idedesktop->Request;             # Reusable layout request / Запрос к раскладке для повторного использования.
    view: Idedesktop->Reply;                  # Latest confirmed layout / Последняя подтверждённая раскладка.
    input: chan of array of byte;             # Host events / События от хоста.
    output: chan of array of byte;            # Presentation messages / Сообщения представлению.

    debugger: Idedebug;                           # Debugger session service / Служба сеанса отладки.
    debugpid: int;                              # Dis debugger session owner PID / PID владельца отладки.
    session: chan of Idedebug->Request;           # Debugger session owner / Владелец сеанса отладки.
    debugpanes: array of int;                     # Debug panel slots by kind / Номера панелей отладки по видам.
    debuganswers: chan of Idedebug->Reply;        # Worker read or command replies / Ответы рабочих потоков отладки.
    debuganswer: ref Idedebug->Reply;             # Deferred debugging reply / Отложенный ответ отладчика.
    as3movie: ref As3MovieProject;                # Frozen project of the latest local SWF 9 debugger.
    as3movieid: int;                              # Build generation used to reject requests for old movies.
    debugedits: list of ref Idedebug->Edit; # Applied source revisions awaiting a reload.
    attachedsources: list of ref Idedebug->Edit; # Source snapshots of the current attached image.
    attachedpublish: int; # Attached sources await the next paired publication.
    localdebug: ref Idedebug->Target; # Pending/admitted in-VM console capability.
    localincludes: array of (string, array of byte); # Include snapshots of the executing local image.
    localrevisions: list of ref Idedebug->Edit; # Exact proposed snapshots until its rebuild is acknowledged.
    localpublish: int; # Pending source snapshots for the same view cycle as the task and Watch state.
    localconsole: chan of Idedeskpane->Request; # Exact local run console owner.
    localconsoleview: int; # Initial layout transition for the local debug console.
    localeditor: chan of Idedeskpane->Request; # Exact editor of the local entry buffer.
    localpath: string; # Compiler path of the entry, including virtual draft names.
    localsource: string; # Entry text of the admitted image.
    debugrebuilding: int; # The worker is compiling a frozen set of applied revisions.
    debugcatalog: string; # Source catalog awaiting the paired view.
    watchwriteack: int; # Pending Watch edit reply, 1 applied or 2 refused.
    watchreloaded: int; # Refresh existing source tabs after replacing the image.
    debugbusy: int;                               # Worker operation in progress / Выполняется операция отладки.
    debugattached: int;                           # Follow polling enabled / Разрешён автоматический опрос отладчика.
    debugqueued: int;                             # Pending debugger command or zero / Отложенная команда отладки или ноль.
    debugqueuedpoint: string;                     # Captured path and line for the command / Путь и строка для отложенной команды.
    debugqueuedorigin: chan of Idedeskpane->Request; # Pane awaiting admission / окно ожидающей команды.
    debugpending: array of DeferredDebug;        # FIFO beyond the admitted command / очередь после принятой команды.
    debughead: int;                               # Next waiting slot / следующая ячейка.
    debugcount: int;                              # Pending slot count / число ожидающих команд.
    debugstride: int;                            # Extra ticks skipped while stopped and idle.
    debugskip: int;                              # Pending skips before the next status read.
    debugtick: chan of int;                       # Temporary ticks for current Flash/local Dis only.
    debugevents: chan of int;                     # External Dis notification stream, nil when not attached.
    debugeventpid: int;                           # Owned cancellable reader for the attached target.
    debugclockstop: chan of int;                  # Timer shutdown signal / Сигнал остановки таймера.
    quietticks: chan of int;                      # Idle tick source while detached / Канал без отправителя вне сеанса отладки.
    debugorigin: chan of Idedeskpane->Request;    # Pane focused when the command began / Окно в фокусе при запуске команды.
    debugpoints: string;                          # Latest copied source points / Последний снимок точек останова.
    debugpointpartial: int;                       # Partial point snapshot indicator / Признак неполного списка точек.
    debugpointdirty: int;                         # Point snapshot queued for publication / Список точек ждёт отправки.
    debugtaskid: string;                          # Latest selected task identifier / Последний идентификатор выбранной задачи.
    debugtasks: string;                           # Latest copied task rows / Последний снимок списка задач.
    debugtaskdirty: int;                          # Task list queued for publication / Список задач ждёт отправки.
    debugtaskflags: int;                          # Registry kind and coverage / Тип и полнота списка задач.
    debugstatusout: ref Idedebug->Reply;          # Status to send after EndView / Состояние для отправки после EndView.
    watchout: ref Idedebug->Watch;                # Watch data queued after the scene / Данные Watch для отправки после сцены.
    watchslotout: int;                            # Pending Watch slot or zero / Номер окна с отложенным Watch или ноль.
    watchreset: int;                              # Reset Watch expansion and pins / Сброс раскрытия и закреплений Watch.
    profileanswers: chan of Idedebug->Reply;      # Profile and transport replies / Ответы по профилю и транспорту.
    profileanswer: ref Idedebug->Reply;           # Deferred profile or transport snapshot / Отложенный снимок профиля или транспорта.
    profilepending: int;                          # Outstanding profiling request / Запрос профилирования в работе.
    profileorigin: chan of Idedeskpane->Request;  # Pane focused at profiling request / Окно в фокусе при запросе профиля.

    buildsource: int;              # Last admitted build source slot / Номер последнего исходника для сборки.
    buildinclude: string;          # Include shown while keeping the parent build target / Показанный include при сохранении цели сборки.
    recentpaths: array of string;  # Recent file paths for this session / Пути недавних файлов сеанса.
    lessonlanguage: int;          # Persisted tutorial language / сохранённый язык уроков.
    recentlabels: string;          # Last delivered recent labels / Последние отправленные подписи недавних файлов.
    appearance: ref DesktopAppearance; # Workspace presentation preferences / оформление рабочей области.
    removalreview: string;                  # One completed usage page / готовая страница использования.
    objectmessage: string; # Receipt after the current view / ответ после текущего снимка.
    objectaccepted: int; # Accepted operation / принятое действие.
    librarydrafts: array of ref LibraryDraft; # Bound vector editors / привязанные векторные редакторы.
    projecttabs: array of ref ProjectTabs; # Compiler-selected paths by entry / пути сборки по входам.
    projecttabstamp: int;                  # Last confirmed source group / последний набор исходников.
    objectdrafts: array of ref ObjectDraft; # Bound clip editors / привязанные редакторы клипов.
    draftnames: array of string;   # Untitled captions by slot / Заголовки неназванных документов по номерам.
    searchtext: string;            # First-stage search string for Replace / Строка поиска для первого шага замены.
    replacing: int;                # Replacement field is active / Активно поле текста замены.
    modal: int;                    # Open dialog operation or zero / Операция открытого диалога или ноль.
    filetarget: int;               # Document slot retained by the file dialog / Номер окна, закреплённый за файловым диалогом.
    closing: int;                  # Dirty close target slot or zero / Номер закрываемого изменённого окна или ноль.
    field: ref Idefield->State;    # Current modal field state / Состояние поля открытого диалога.
    geometrybytes: array of byte; # Ordered AS3 path under the modal ticket / путь AS3 текущего диалога.
    geometryused: int; # Accepted ASCII byte count / число принятых байтов ASCII.
    fieldrevision: int;            # Captured vector revision / ревизия при открытии поля.
    fieldprofile: int;             # Captured frame script dialect / диалект кода кадра.
    imagebinding: string;          # Import frame and layer / кадр и слой импорта.
    fieldindex: int;               # Shape or layer index, or AS3 export flag / индекс контура, слоя или флаг экспорта AS3.
    fileticket: int;               # Active file chooser request identifier / Идентификатор запроса выбора файла.

    senders: array of chan of ref Idebulk->Job;         # Geometry worker owners by slot / Владельцы отправки геометрии по номерам.
    delivered: chan of int;                             # Completed worker publications / Подтверждения отправки от рабочих потоков.
    dropack: int;                                       # Last confirmed placement sequence / Последний подтверждённый номер размещения.
    dropbase: int;                                      # Ticket for the next placement acknowledgement / Билет для следующего подтверждения размещения.
    viewportbase: int;                                  # Ticket for the next viewport acknowledgement / Билет для подтверждения области просмотра.
    focusbase: int;                                     # Ticket for the next local focus acknowledgement / Билет для подтверждения локального фокуса.
    palettebase: int;                                   # Scene ticket retained for palette update / Билет сцены для обновления палитры.
    paletteticket: int;                                 # Result ticket for pending palette update / Билет результата обновления палитры.
    paletteprevious: int;                               # Palette action button to restore / Кнопка палитры для восстановления состояния.
    publishedticket: int;                               # Last fully delivered scene ticket / Билет последней полностью отправленной сцены.
    pointercredit: int;                                 # Pointer event eligible for a same-ticket acknowledgement / Указатель допускает подтверждение по тому же билету.
    snapshotmode: string;                               # Paired or native pane snapshot format / Формат снимка окна для парного или локального режима.
    textjobs: chan of ref PairedText;                   # Text actor mailbox / Очередь сообщений текстового процесса.
    textpid: int;                                       # Text actor PID / PID текстового процесса.
    filewatchstops: array of chan of int;                 # Stop and acknowledge watchers / остановка подписок.
    analysispids: array of int;                         # Analysis and file readers / анализ и чтение каталогов.
    actionsPid: int;                                    # Frame compiler actor PID / PID процесса компиляции кадров.
    debugStatePid: int;                        # State file owner / Владелец файла состояния.
    sceneLinkPid: int; # Session resident for in-memory scene linking.
    textowners: array of chan of Idedeskpane->Request;  # Open paired text owners by slot / Владельцы парного текста по номерам окон.
    textids: array of int;                              # Paired text identity by slot / Идентификаторы парного текста по номерам окон.
    textloaded: array of int;                           # Paired text identities confirmed by the host / Идентификаторы парного текста, подтверждённые хостом.
    vectorpublished: array of ref PublishedVector;     # Last AS3 geometry per slot / Последняя геометрия AS3 по слотам.
    vectorserial: int;                                # Most recent AS3 body number / Номер последнего тела геометрии AS3.
};


# EN: The event loop reuses this value for the current host event.
# RU: Цикл событий повторно использует эту запись для текущего события хоста.
DesktopCommand: adt
{
    action: int;              # Admitted tool operation or zero / Принятая команда или ноль.
    filecommand: int;         # Document slot for this file operation / Номер окна для файловой операции.
    buildtarget: int;         # Exact live editor for Run or Debug / Точный редактор для запуска или отладки.
    debugpoint: string;       # Explicit debug location, if provided / Явная позиция для отладчика, если указана.
    openedworkspace: string;  # Workspace path selected for opening / Путь в рабочей области для открытия.
    approved: int;            # Explicit discard on a dirty close / Явное подтверждение закрытия без сохранения.
};
