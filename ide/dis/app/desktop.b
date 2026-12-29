# Copyright (c) 2026 bhgv
# EN: Enter the DesktopIDE session and coordinate its event loop.
# RU: Запускать сеанс DesktopIDE и координировать его цикл событий.


implement DesktopIDE;
include "sys.m";
include "uibridge.m";
include "idecore.m";
include "idefileops.m";
include "ideinput.m";
include "idefield.m";
include "unibus.m";
include "idebulk.m";
include "idevector.m";
include "idedeskpane.m";
include "ideterminal.m";
include "idedesktop.m";
include "idepick.m";
include "idedeskclip.m";
include "idedebug.m";
include "idemdi.m";
include "idesourcedomain.m";
include "idetools.m";
include "iderecent.m";
include "limboscript.m";
include "processctl.m";
include "styxnamed.m";
include "styxexec.m";
include "fircompiler.m";
include "ideworkspace.m";
include "idecompiler.m";
include "idesyntax.m";
include "idetokenquery.m";
include "desktop.m";
include "desktop-state.b";

domains: Idesourcedomain;  # Document classifier / Классификатор документов.


# EN: Run the desktop with native geometry until shutdown. Startup and I/O can block or raise.
# RU: Запустить рабочий стол с локальной геометрией до завершения. Запуск и ввод-вывод могут ждать или вызвать исключение.
init()
{
    run(0);
}


# EN: Run the desktop with paired presentation until shutdown. Startup and I/O can block or raise.
# RU: Запустить рабочий стол с парным представлением до завершения. Запуск и ввод-вывод могут ждать или вызвать исключение.
initpaired()
{
    run(1);
}


# EN: Start desktop mode paired, process input in publication order and stop its owners.
# The caller owns the event loop until shutdown. Module, file or channel failures may raise.
# RU: Запустить рабочий стол в режиме paired, обработать ввод в порядке публикации и остановить владельцев.
# Цикл событий занимает вызывающий поток до завершения. Ошибки загрузки, файлов или каналов могут вызвать исключение.
run(paired: int)
{
    desktop := startdesktop(paired);
    command := ref DesktopCommand;
    for (;;) {
        applydesktopnotices(desktop);
        refreshpanes(desktop, -1);
        if (desktop.finished) {
            break;
        }
        presentdesktop(desktop);
        (event, stroke) := recvdesktopinput(desktop);
        if (event == nil || handlecapture(desktop, event, stroke)) {
            continue;
        }
        command.action = 0;
        command.filecommand = desktop.active;
        command.buildtarget = 0;
        command.debugpoint = "";
        command.openedworkspace = "";
        command.approved = 0;
        if (handledesktoprequest(desktop, event, command) ||
            handledesktopdialog(desktop, event) ||
            resolvedesktopinput(desktop, event, command)) {
            continue;
        }
        applydesktopcommand(desktop, event, command);
    }
    stopdesktop(desktop);
}

include "desktop-lifecycle.b";
include "desktop-channels.b";
include "desktop-presentation.b";
include "desktop-vector-delivery.b";
include "desktop-notices.b";
include "desktop-requests.b";
include "desktop-dialog.b";
include "desktop-vector-preview.b";
include "desktop-vector-as3.b";
include "desktop-gestures.b";
include "desktop-commands.b";
include "desktop-object-source.b";
include "desktop-source-tabs.b";
include "desktop-frame-source.b";
include "desktop-image-import.b";
include "desktop-library.b";
include "desktop-library-removal.b";
include "desktop-appearance.b";
include "desktop-ink.b";
include "desktop-drop.b";
include "desktop-palette.b";
include "desktop-profile.b";
include "desktop-debug.b";
include "desktop-build.b";
include "desktop-debug-as3.b";
include "desktop-debug-local.b";
include "desktop-debug-attached-sources.b";
include "desktop-debug-diagnostic.b";
include "desktop-open.b";
include "desktop-help-project.b";
include "desktop-file-edit.b";
include "desktop-script.b";
include "desktop-text.b";
include "desktop-actions.b";
include "desktop-scene-link.b";
include "desktop-debug-state.b";
