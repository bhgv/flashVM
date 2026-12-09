# Copyright (c) 2026 bhgv
# EN: Line-oriented console for shell and buffer runs, with independent byte I/O.
# RU: Построчная консоль shell и запуска буфера с независимым вводом-выводом.
implement Ideterminal;
include "sys.m";
include "draw.m";
include "sh.m";
include "processctl.m";
include "limboscript.m";
include "uibridge.m";
include "idecore.m";
include "ideinput.m";
include "idefield.m";
include "idedeskpane.m";
include "idedebug.m";
include "ideterminal.m";

Window: con 200; # Visible scalars per desktop descriptor.
Scrollback: con 4096; # Retained transcript scalars.
History: con 32; # Command lines retained for Up and Down.
OutputEnd, OutputText, InputEnd: con iota; # Worker events; closing stdin does not end output.

include "ideterminal-reload.b";


# EN: Give the shell its own working directory and attach standard streams.
# Return its PID through ready before entering the interactive command loop.
# RU: Выделить shell свой рабочий каталог и подключить стандартные потоки.
# Перед входом в интерактивный цикл вернуть PID через ready.
shelltask(sys: Sys, control: Processctl, shell: Sh, input, output: ref Sys->FD, ready: chan of int)
{
    if (sys->pctl(Sys->FORKNS, nil) < 0 ||
        sys->dup(input.fd, 0) != 0 || sys->dup(output.fd, 1) != 1 || sys->dup(output.fd, 2) != 2 ||
        sys->pctl(Sys->NEWFD, 0 :: 1 :: 2 :: nil) < 0) {
        ready <-= -1;
        return;
    }
    input = nil;
    output = nil;
    ready <-= control->pid();
    {
        shell->init(nil, "sh" :: "-i" :: "-c" :: "load std" :: nil);
    } exception failure {
    "*" =>
        sys->fprint(sys->fildes(2), "%s\n", failure);
    }
}


# EN: Submit ordered command bytes to the borrowed pipe end. Report a failed
# write to events, then exit. A blocked stdin occupies only this resident.
# RU: Записать команды по порядку в канал ввода shell. Об ошибке сообщить events
# и завершиться. Заблокированный stdin занимает только этот резидент.
supply(sys: Sys, control: Processctl, fd: ref Sys->FD, lines: chan of string,
       events: chan of (int, string), ready: chan of int)
{
    ready <-= control->pid();
    for (;;) {
        text := <-lines;
        if (text == "") {
            return;
        }
        bytes := array of byte text;
        for (at := 0; at < len bytes;) {
            count := sys->write(fd, bytes[at:], len bytes - at);
            if (count <= 0) {
                events <-= (InputEnd, "\n[Terminal input closed]\n");
                return;
            }
            at += count;
        }
    }
}


# EN: Decode the shared stdout/stderr stream. Keep a split UTF-8 suffix for
# the next read. Publish immutable text and one EOF or error event.
# RU: Декодировать общий поток stdout/stderr. Сохранить неполный хвост UTF-8
# до следующего чтения. Передать неизменяемый текст и один EOF либо ошибку.
recvoutput(sys: Sys, control: Processctl, fd: ref Sys->FD, events: chan of (int, string),
           ready: chan of int, done: string)
{
    ready <-= control->pid();
    buffer := array[1024] of byte;
    pending := 0;
    for (;;) {
        count := sys->read(fd, buffer[pending:], len buffer - pending);
        if (count <= 0) {
            if (pending) {
                events <-= (OutputText, "�");
            }
            if (count < 0) {
                events <-= (OutputEnd, "\n[Terminal output closed]\n");
            } else {
                events <-= (OutputEnd, done);
            }
            return;
        }
        total := pending + count;
        complete := sys->utfbytes(buffer, total);
        if (complete) {
            chunk := string buffer[:complete];
            text := "";
            for (index := 0; index < len chunk; index++) {
                scalar := chunk[index];
                if (scalar == '\n' || scalar == '\t' || (scalar >= 32 && scalar != 127)) {
                    text[len text] = scalar;
                }
            }
            if (text != "") {
                events <-= (OutputText, text);
            }
        }
        pending = total - complete;
        if (pending) {
            buffer[0:] = buffer[complete:total];
        }
    }
}


# EN: Return the bounded tail of old plus new text, preserving Unicode scalars.
# RU: Вернуть ограниченный хвост old и new с сохранением символов Unicode.
append(old, new: string): string
{
    old += new;
    if (len old > Scrollback) {
        old = old[len old - Scrollback:];
    }
    return old;
}


# EN: Serve the shell, its pipes and the editable command line until Shutdown.
# Own all three child identities. Post coalesced readiness without blocking
# a pane rendezvous. Startup receives nil if this terminal could not be opened.
# RU: Обслуживать shell, каналы и редактируемую строку до Shutdown. Владеть
# тремя дочерними процессами. Объединять сигналы готовности без блокировки
# ответа окна. При ошибке запуска startup получает nil.
serve(sys: Sys, control: Processctl, fields: Idefield, policy: Ideinput, title: string, image, symbols: array of byte,
      requests: chan of Idedeskpane->Request, replacement: chan of Idedebug->LocalRequest, notices: chan of int, identity: int,
      startup: chan of (chan of Idedeskpane->Request, int, string))
{
    input := array[2] of ref Sys->FD;
    output := array[2] of ref Sys->FD;
    if (sys->pipe(input) < 0 || sys->pipe(output) < 0) {
        startup <-= (nil, 0, "");
        return;
    }
    lines := chan[8] of string;
    received := chan[4] of (int, string);
    ready := chan of int;
    pid := 0;
    key := "";
    runner: Limboscript;
    done := "\n[Shell exited]\n";
    if (image == nil) {
        shell := load Sh Sh->PATH;
        if (shell != nil) {
            spawn shelltask(sys, control, shell, input[1], output[1], ready);
            pid = <-ready;
        }
    } else {
        runner = load Limboscript Limboscript->PATH;
        if (runner != nil) {
            if (symbols != nil) {
                (pid, key) = debuglaunch(sys, runner, image, symbols, input[1], output[1]);
            } else {
                pid = runner->runstdio(image, input[1].fd, output[1].fd, output[1].fd);
            }
        }
        image = nil;
        symbols = nil;
        done = "\n[Program output closed]\n";
    }
    if (pid <= 0) {
        startup <-= (nil, 0, "");
        return;
    }
    input[1] = nil;
    output[1] = nil;
    spawn supply(sys, control, input[0], lines, received, ready);
    writer := <-ready;
    spawn recvoutput(sys, control, output[0], received, ready, done);
    reader := <-ready;
    input = nil;
    output = nil;
    startup <-= (requests, pid, key);

    line := fields->create();
    history := array[History] of string;
    head := 0;
    count := 0;
    recalled := 0;
    draft := "";
    transcript := "";
    shift := 0;
    ctrl := 0;
    scroll := 0;
    running := 1;
    inputopen := 1;
    local := 0; # An AS pane has fetched the transcript and owns the command line.
    delta := ""; # Bounded output accumulated since the last delivery.
    reset := 0; # The next delivery replaces the tail after an overflow.
    parked := chan of int; # No receiver while the pane has no repaint to publish.
    notification := parked;
    candidate: ref PendingLocal;
    for (;;) {
        request: Idedeskpane->Request;
        alt {
        notification <-= identity =>
            notification = parked;
            continue;
        (status, chunk) := <-received =>
            transcript = append(transcript, chunk);
            if (local) {
                if (len chunk + len delta > Scrollback) {
                    reset = 1;
                }
                delta = append(delta, chunk);
            }
            if (scroll) {
                scroll += len chunk;
            }
            if (status == OutputEnd) {
                running = 0;
                control->killwait(writer);
            } else if (status == InputEnd) {
                inputopen = 0;
            }
            if (notices != nil) {
                notification = notices;
            }
            continue;
        request = <-requests =>
            ;
        swap := <-replacement =>
            if (swap.reply == nil) {
                continue;
            }
            answer := Idedebug->LocalReply(0, nil);
            if (swap.operation == Idedebug->PrepareLocal && swap.key == key && candidate == nil) {
                candidate = preparedebug(sys, runner, swap.image, swap.symbols);
                if (candidate != nil) {
                    answer = Idedebug->LocalReply(candidate.pid, candidate.key);
                }
            } else if (candidate != nil && swap.key == candidate.key) {
                if (swap.operation == Idedebug->AbortLocal) {
                    retiredebug(control, runner, candidate.pid, candidate.key);
                    candidate = nil;
                } else if (swap.operation == Idedebug->CommitLocal) {
                    retiredebug(control, runner, pid, key);
                    control->killwait(writer);
                    control->killwait(reader);
                    lines = chan[8] of string;
                    received = chan[4] of (int, string);
                    spawn supply(sys, control, candidate.input, lines, received, ready);
                    writer = <-ready;
                    spawn recvoutput(sys, control, candidate.output, received, ready, done);
                    reader = <-ready;
                    pid = candidate.pid;
                    key = candidate.key;
                    candidate = nil;
                    running = 1;
                    inputopen = 1;
                    scroll = 0;
                    recalled = 0;
                    fields->set(line, "", 0);
                    transcript = append(transcript, "\n[Program restarted]\n");
                    delta = transcript;
                    reset = 1;
                    if (notices != nil) {
                        notification = notices;
                    }
                    answer = Idedebug->LocalReply(pid, key);
                }
            }
            swap.reply <-= answer;
            continue;
        }
        if (request.reply == nil) {
            continue;
        }
        status := Idecore->Invalid;
        if (request.operation == Idedeskpane->Shutdown) {
            if (candidate != nil) {
                retiredebug(control, runner, candidate.pid, candidate.key);
            }
            retiredebug(control, runner, pid, key);
            control->killwait(writer);
            control->killwait(reader);
            request.reply <-= Idedeskpane->Reply(request.id, Idecore->Ok, Idedeskpane->Terminal,
                "", "", 0, 0, 0, -1, -1, 0, 0, "", 0, "", "", nil, 0, "", nil, nil, nil, nil, "");
            return;
        }
        transfer := "";
        outputflags := 0;
        if (request.operation == Idedeskpane->FetchSource) {
            local = 1;
            transfer = transcript;
            delta = "";
            reset = 0;
            outputflags = running && inputopen;
            status = Idecore->Ok;
        } else if (request.operation == Idedeskpane->TerminalDelta && local) {
            transfer = delta;
            outputflags = ((running && inputopen) | (reset << 1));
            delta = "";
            reset = 0;
            status = Idecore->Ok;
        } else if (request.operation == Idedeskpane->SubmitLine && local && running && inputopen) {
            submitted := request.text;
            if (len submitted <= 2 * Idefield->MaxCharacters + 1 &&
                (submitted == "" || submitted[len submitted - 1] == '\n')) {
                alt {
                lines <-= submitted =>
                    transcript = append(transcript, submitted);
                    if (submitted == "") {
                        inputopen = 0;
                    }
                    status = Idecore->Ok;
                * => status = Idecore->Conflict;
                }
            }
        } else if (request.operation == Idedeskpane->Snapshot) {
            status = Idecore->Ok;
        } else if (request.operation == Idedeskpane->Input && request.event != nil) {
            event := request.event;
            status = Idecore->Ok;
            if (event.kind == Uibridge->Focus) {
                ctrl = shift = 0;
            } else if (event.kind == Uibridge->Key && event.code == 17) {
                ctrl = event.flags;
            } else if (event.kind == Uibridge->Key && event.code == 16) {
                shift = event.flags;
            } else if (event.kind == Uibridge->Key && event.flags == 1 && (event.code == 33 || event.code == 34)) {
                if (event.code == 33) {
                    scroll += Window - 24;
                } else {
                    scroll -= Window - 24;
                }
            } else if (running && inputopen) {
                scroll = 0;
                if (event.kind == Uibridge->Key && event.flags == 1 && event.code == 68 && ctrl && line.text == "") {
                    alt {
                    lines <-= "" =>
                        inputopen = 0;
                    * =>
                        transcript = append(transcript, "\n[Terminal input queue is full]\n");
                    }
                } else if (event.kind == Uibridge->Key && event.flags == 1 && event.code == 13) {
                    submitted := line.text + "\n";
                    alt {
                    lines <-= submitted =>
                        transcript = append(transcript, submitted);
                        if (line.text != "") {
                            history[head] = line.text;
                            head = (head + 1) % History;
                            if (count < History) {
                                count++;
                            }
                        }
                        recalled = 0;
                        fields->set(line, "", 0);
                    * =>
                        transcript = append(transcript, "\n[Terminal input queue is full]\n");
                    }
                } else if (event.kind == Uibridge->Key && event.flags == 1 && (event.code == 38 || event.code == 40)) {
                    if (event.code == 38 && recalled < count) {
                        if (!recalled) {
                            draft = line.text;
                        }
                        recalled++;
                    } else if (event.code == 40 && recalled) {
                        recalled--;
                    }
                    text := draft;
                    if (recalled) {
                        text = history[(head + History - recalled) % History];
                    }
                    fields->set(line, text, 0);
                } else {
                    fields->apply(policy, line, event, ctrl, shift);
                }
            }
        }
        if (scroll < 0) {
            scroll = 0;
        }
        if (scroll > len transcript) {
            scroll = len transcript;
        }
        body := transcript[:len transcript - scroll];
        caret := -1;
        anchor := -1;
        if (!scroll && running && inputopen) {
            caret = len body + line.caret;
            anchor = len body + line.anchor;
            body += line.text;
        }
        first := len body - Window;
        if (caret >= 0 && first > caret) {
            first = caret;
        }
        if (first < 0) {
            first = 0;
        }
        last := first + Window;
        if (last > len body) {
            last = len body;
        }
        if (caret >= 0) {
            caret -= first;
            anchor -= first;
            if (anchor < 0) {
                anchor = 0;
            } else if (anchor > last - first) {
                anchor = last - first;
            }
        }
        request.reply <-= Idedeskpane->Reply(request.id, status, Idedeskpane->Terminal,
            title, body[first:last], outputflags, 0, first, caret, anchor, 0, 0, transfer, 0, "", "", nil, 0, "", nil, nil, nil, nil, "");
    }
}


# EN/RU: See ideterminal.m. / См. ideterminal.m.
start(notices: chan of int, identity: int): chan of Idedeskpane->Request
{
    (pane, nil, nil) := startowner(notices, identity, "Terminal", nil, nil, nil);
    return pane;
}


# EN/RU: See ideterminal.m. / См. ideterminal.m.
startbuffer(notices: chan of int, identity: int, title: string, image: array of byte): chan of Idedeskpane->Request
{
    if (len image == 0) {
        return nil;
    }
    (pane, nil, nil) := startowner(notices, identity, title, image, nil, nil);
    return pane;
}


# EN/RU: See ideterminal.m. / См. ideterminal.m.
startdebug(notices: chan of int, identity: int, title: string, image, symbols: array of byte):
    (chan of Idedeskpane->Request, int, string, chan of Idedebug->LocalRequest)
{
    if (len image == 0 || len symbols == 0) {
        return (nil, 0, "", nil);
    }
    replacement := chan of Idedebug->LocalRequest;
    (pane, pid, key) := startowner(notices, identity, title, image, symbols, replacement);
    if (pane == nil) {
        replacement = nil;
    }
    return (pane, pid, key, replacement);
}


# EN: Resolve shared terminal services and wait for one private startup acknowledgement.
# RU: Загрузить общие службы терминала и дождаться подтверждения приватного запуска.
startowner(notices: chan of int, identity: int, title: string, image, symbols: array of byte,
    replacement: chan of Idedebug->LocalRequest):
    (chan of Idedeskpane->Request, int, string)
{
    sys := load Sys Sys->PATH;
    control := load Processctl Processctl->PATH;
    fields := load Idefield Idefield->PATH;
    policy := load Ideinput Ideinput->PATH;
    if (sys == nil || control == nil || fields == nil || policy == nil) {
        return (nil, 0, "");
    }
    startup := chan of (chan of Idedeskpane->Request, int, string);
    if (replacement == nil) {
        replacement = chan of Idedebug->LocalRequest;
    }
    spawn serve(sys, control, fields, policy, title, image, symbols, chan of Idedeskpane->Request,
        replacement, notices, identity, startup);
    return <-startup;
}
