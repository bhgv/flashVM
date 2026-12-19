# Copyright (c) 2026 bhgv
# EN: Resolve desktop modal input, file selection and dirty close prompts.
# RU: Обрабатывать модальный ввод, выбор файлов и запрос закрытия с несохранёнными правками.


# EN: Route event to desktop's current dialog. Return one if the dialog handled or held the event.
# Filesystem and pane requests can block while the dialog owns input.
# RU: Передать event открытому диалогу desktop. Вернуть единицу, если диалог принял или задержал событие.
# Файловые запросы и обмен с окном могут ждать, пока диалог владеет вводом.
handledesktopdialog(desktop: ref DesktopState, event: ref Uibridge->Message): int
{
    codec := desktop.codec;
    panes := desktop.panes;
    desk := desktop.desk;
    windows := desktop.windows;

    if (desktop.closing != 0) {
        # Only explicit close/cancel controls may resolve this decision.
        # No keyboard edit, focus switch or new file may alter its target.
        if (event.kind == codec->Key && event.flags == 1 && event.code == 27) {
            desktop.closing = 0;
            desktop.request.operation = desk->Tool;
            desktop.request.window = 0;
            desktop.view = deskcall(desktop.layout, desktop.request);
            return 1;
        }
        # EN: Match the pinned confirmation card consumed by the layout owner.
        # RU: Сверить координаты закреплённого диалога владельца компоновки.
        left := desktop.width - desk->ConfirmInset;
        if (left < 84) {
            left = 84;
        }
        if (event.kind != codec->Request || event.code != desk->PointerEvent ||
            event.first < left + 8 || event.first >= desktop.width - Idetools->RightWidth - 16 ||
            event.second < desk->ConfirmButtonY ||
            event.second >= desk->ConfirmButtonY + desk->ConfirmButtonHeight) {
            return 1;
        }
    }
    if (desktop.modal != 0) {
        if (desktop.modal == desk->AppearanceModal && handledappearance(desktop, event)) {
            return 1;
        }
        directsearch := 0;
        # EN/RU: Validate the complete edit once, on Enter / Проверить всё поле один раз при Enter.
        if (desktop.paired && event.kind == codec->Request && event.code == desk->FieldValue) {
            ticket := desktop.view.ticket;
            choosing := desktop.modal == desk->OpenFile || desktop.modal == desk->SaveFile;
            directsearch = event.first == 1 && (desktop.modal == Idetools->Find || desktop.modal == Idetools->Replace);
            if (choosing) {
                ticket = desktop.fileticket;
            }
            if (event.flags != ticket || (event.first != 0 && !directsearch) || event.second != 0) {
                return 1;
            }
            if (desktop.fields->set(desktop.field, event.text, 0) != desktop.fields->Ok) {
                if (choosing) {
                    send(codec, desktop.output, desk->FileFieldRefused, desktop.fileticket, 0, 0,
                        "Invalid workspace path.");
                } else if (directsearch) {
                    send(codec, desktop.output, desk->SearchField, ticket, 0, 1, "Enter up to 256 single-line characters.");
                }
                return 1;
            }
            event = ref Uibridge->Message(codec->Key, 0, 13, 1, 0, 0, "");
        }
        if (event.kind == codec->Key && event.flags == 1 && event.code == 27) {
            desktop.modal = 0;
            desktop.request.operation = desk->Tool;
            desktop.request.window = 0;
            desktop.view = deskcall(desktop.layout, desktop.request);
        } else if (event.kind == codec->Key && event.flags == 1 && event.code == 13) {
            if (desktop.modal == Idetools->Find || desktop.modal == Idetools->Replace) {
                if (desktop.modal == Idetools->Replace && !desktop.replacing) {
                    if (desktop.field.text != "") {
                        desktop.searchtext = desktop.field.text;
                        desktop.replacing = 1;
                        desktop.fields->set(desktop.field, "", 0);
                    }
                    return 1;
                }
                needle := desktop.field.text;
                replacement := "";
                operation := panes->FindText;
                if (desktop.modal == Idetools->Replace) {
                    operation = panes->ReplaceText;
                    needle = desktop.searchtext;
                    replacement = desktop.field.text;
                }
                if (!directsearch && desktop.textloaded[desktop.active - 1] != 0 &&
                    desktop.textloaded[desktop.active - 1] == desktop.textids[desktop.active - 1]) {
                    send(codec, desktop.output, desk->SourceSearch, desktop.view.ticket, desktop.active,
                        operation == panes->ReplaceText, needle + "\n" + replacement);
                } else {
                    current := panecall(windows[desktop.active - 1], panes->Snapshot, "", nil);
                    result := panecall(windows[desktop.active - 1], operation, needle,
                        ref Uibridge->Message(codec->Request, 0, 0, current.revision, 0, 0, replacement));
                    if (directsearch) {
                        report := "Search command was rejected.";
                        if (result.status == Idecore->NotFound) {
                            report = "No match.";
                        } else if (result.status == Idecore->Ok && operation == panes->FindText) {
                            report = "Match selected.";
                        } else if (result.status == Idecore->Ok) {
                            report = "Replacement applied.";
                        }
                        send(codec, desktop.output, desk->SearchField, desktop.view.ticket, 0, 0, report);
                    } else {
                        panecall(windows[1], panes->SetText, "Search status=" + string result.status, nil);
                    }
                }
                desktop.modal = 0;
                desktop.replacing = 0;
                desktop.request.operation = desk->Tool;
                desktop.request.window = 0;
                desktop.view = deskcall(desktop.layout, desktop.request);
                return 1;
            }
            if (desktop.modal == desk->OpenFile && desktop.filetarget == 0) {
                problem := activateworkspacefile(desktop, desktop.field.text, 0);
                if (problem != "") {
                    send(codec, desktop.output, desk->FileFieldRefused, desktop.fileticket, 0, 0, problem);
                    return 1;
                }
                desktop.modal = 0;
                desktop.request.operation = desk->Tool;
                desktop.request.window = 0;
                desktop.view = deskcall(desktop.layout, desktop.request);
                return 1;
            }
            operation := panes->Open;
            if (desktop.modal == desk->SaveFile) {
                operation = panes->Save;
            }
            result := panecall(windows[desktop.filetarget - 1], operation, desktop.field.text, nil);
            panecall(windows[1], panes->SetText, "File status=" + string result.status + " " + result.path, nil);
            if (result.status == Idecore->Ok) {
                if (operation == panes->Save || !desktop.paired) {
                    remembersaved(desktop, result.path);
                }
                desktop.modal = 0;
                desktop.request.operation = desk->Tool;
                desktop.request.window = 0;
                desktop.view = deskcall(desktop.layout, desktop.request);
            } else if (desktop.paired) {
                send(codec, desktop.output, desk->FileFieldRefused, desktop.fileticket, result.status, 0,
                    "Could not access this file.");
            }
        } else {
            desktop.fields->apply(desktop.policy, desktop.field, event, desktop.control, desktop.shift);
        }
        return 1;
    }
    return 0;
}


# EN: Open the exact appearance prompt with the current vector selection as target.
# RU: Открыть диалог точного оформления для текущего выделенного контура.
beginappearance(desktop: ref DesktopState, slot: int)
{
    codec := desktop.codec;
    panes := desktop.panes;
    result := panecall(desktop.windows[slot - 1], panes->VectorControl, "",
        ref Uibridge->Message(codec->Request, 0, panes->ReadAppearance, desktop.shown[slot - 1].revision, 0, 0, ""));
    if (result.status != Idecore->Ok) {
        return;
    }
    desktop.field = desktop.fields->create();
    desktop.fields->set(desktop.field, result.transfer, 1);
    desktop.modal = desktop.desk->AppearanceModal;
    desktop.filetarget = slot;
    desktop.paintrevision = result.revision;
    desktop.paintindex = result.rangefirst;
    desktop.request.operation = desktop.desk->Tool;
    desktop.request.window = 0;
    desktop.view = deskcall(desktop.layout, desktop.request);
    desktop.fileticket = desktop.view.ticket;
    desktop.refresh = 1;
}


# EN: Apply a complete paint field or consume input while the prompt owns the desk.
# RU: Применить всё поле оформления или принять ввод, пока диалог владеет столом.
handledappearance(desktop: ref DesktopState, event: ref Uibridge->Message): int
{
    codec := desktop.codec;
    panes := desktop.panes;
    desk := desktop.desk;
    if (event.kind == codec->Key && event.flags == 1 && event.code == 27) {
        return 0; # Ordinary modal cancellation / штатная отмена.
    }
    if (event.kind == codec->Request && event.code == desk->FieldValue &&
        event.flags == desktop.fileticket && event.first == 0 && event.second == 0) {
        result := panecall(desktop.windows[desktop.filetarget - 1], panes->VectorControl, "",
            ref Uibridge->Message(codec->Request, 0, panes->ApplyAppearance, desktop.paintrevision,
                desktop.paintindex, 0, event.text));
        if (result.status == Idecore->Ok) {
            desktop.modal = 0;
            desktop.refresh = 1;
        } else if (result.status == Idecore->Conflict) {
            send(codec, desktop.output, desk->FileFieldRefused, desktop.fileticket, result.status, 0,
                "The selected contour changed. Reopen the appearance editor.");
        } else {
            send(codec, desktop.output, desk->FileFieldRefused, desktop.fileticket, result.status, 0,
                "Use #RRGGBB or -, width 0–32, and opacity 0–100.");
        }
    }
    return 1;
}
