# Copyright (c) 2026 bhgv
# EN: Exchange source snapshots with the paired editor's AS I/O thread.
# RU: Обмен снимками исходника с потоком ввода-вывода редактора на AS.

PairedText: adt
{
    slot: int;       # One-based editor slot, or the AS3 build generation for SourceBuildMovie.
    instance: int;   # Slot generation, changed when the pane is replaced.
    revision: int;   # Exact Dis source revision for an update.
    anchor: int;     # Absolute scalar selection anchor, or the analysis language profile.
    caret: int;      # Absolute scalar insertion point.
    source: string;  # Full copied text, or counted source rows for SourceBuildMovie.
    apply: int;      # Decoded operation for the pane or paused movie.
    reply: chan of Idedeskpane->Reply; # One reply releases the desktop owner.
};

textnamed: Styxnamed; # Immutable named-channel provider for this desktop.
RecordPort, RecordMessage: import textnamed;
ViewerReplyPart: con 65536; # Unicode scalars per bulk model reply / порция ответа модели.
TextPart: con 2048;    # Unicode scalars per named-channel source fragment.
# EN: Each nonfinal chunk carries at least 1024 scalars, even for surrogate pairs.
# RU: В непоследней порции не менее 1024 символов даже с суррогатными парами.
TextParts: con 1 + Idecore->MaxCharacters / (TextPart / 2);
SourceFetch, SourceReplace, SourceSelect, SourceSubmit, SourceApply, SourceBuildMovie: con iota; # Decoded wire operations.
SourceColors, SourceComplete: con iota + 6; # Read-only analysis operations on the separate port.
SourceReadAttached: con 8; # Read one embedded source range from the mounted debugger.
SourceFolder: con 10; # EN/RU: Search directory / каталог поиска.
SourceLinked: con 9; # EN/RU: Search input / текст для поиска.
ViewerList: con 12; # Read-only VFS directory page / Страница VFS.
ViewerBinary: con 14; # EN/RU: Bounded VFS bytes / Бинарный снимок VFS.
ViewerRead: con 13; # Read-only model text / Текст модели.
SourceProject: con 11; # EN/RU: Compiler-selected paths / пути, выбранные компилятором.


# EN: Receive one immutable string value on the borrowed blocking port.
# RU: Получить строку из заимствованного блокирующего порта.
textrecv(port: ref RecordPort): string
{
    pick value := port.recv() {
    Textval =>
        return value.value;
    * =>
        raise "invalid editor channel value";
    }
}


# EN: Send one immutable string value on the exchange task's port.
# RU: Отправить строку через порт задачи обмена.
textsend(port: ref RecordPort, text: string)
{
    port.send(ref RecordMessage.Textval(text));
}


# EN: Consume the fixed header and its parts. Publish only a complete source.
# RU: Прочитать фиксированный заголовок и все части. Выдать только полный исходник.
textrequest(codec: Uibridge, port: ref RecordPort, header: string): ref PairedText
{
    if (len header != 49 || (header[0] != 's' && header[0] != 'r' &&
        header[0] != 'p' && header[0] != 'e' && header[0] != 'a' && header[0] != 'm' &&
        header[0] != 'y' && header[0] != 'c' && header[0] != 'j' && header[0] != 'q' && header[0] != 'd' && header[0] != 'g' &&
        header[0] != 'D' && header[0] != 'Q' && header[0] != 'B')) {
        return nil;
    }
    words := array[6] of int;
    bytes := array of byte header;
    for (i := 0; i < len words; i++) {
        (valid, word) := codec->parseword(bytes, 1 + 8*i);
        if (!valid || word < 0 || big word > big Sys->Maxint) {
            return nil;
        }
        words[i] = word;
    }
    count := words[5];
    if (count > TextParts) {
        return nil;
    }
    chunks := array[count] of string;
    used := 0;
    accepted := 1;
    limit := Idecore->MaxCharacters;
    analysis := header[0] == 'y' || header[0] == 'c';
    if (analysis) {
        limit = Idesyntax->MaxCharacters;
    }
    if (header[0] == 'q' || header[0] == 'd' || header[0] == 'Q' || header[0] == 'B') {
        limit = 256;
    }
    if (header[0] == 'D') {
        limit = 256 + ViewerMaskLimit + 6; # @, order, **/, newline / Заголовок, **/ и перевод строки.
    }
    if (header[0] == 'j') {
        limit = 32;
    }
    for (i = 0; i < count; i++) {
        part := textrecv(port);
        if (len part > TextPart || len part > limit - used) {
            accepted = 0;
        }
        if (accepted) {
            chunks[i] = part;
            used += len part;
        }
    }
    if (!accepted || (!analysis && header[0] != 's' && header[0] != 'e' &&
        header[0] != 'm' && header[0] != 'j' && header[0] != 'q' && header[0] != 'd' &&
        header[0] != 'D' && header[0] != 'Q' && header[0] != 'B' && count != 0)) {
        return nil;
    }
    # EN: Balanced join avoids copying the growing prefix once per record.
    # RU: Попарное соединение не копирует растущий префикс на каждой порции.
    for (step := 1; step < count; step *= 2) {
        for (i = 0; i + step < count; i += 2*step) {
            chunks[i] += chunks[i+step];
        }
    }
    source := "";
    if (count > 0) {
        source = chunks[0];
    }
    operation := SourceFetch;
    case header[0] {
    's' =>
        operation = SourceReplace;
    'p' =>
        operation = SourceSelect;
    'e' =>
        operation = SourceSubmit;
    'a' =>
        operation = SourceApply;
    'm' =>
        # Movie generation in slot, counted source rows instead of editor coordinates.
        operation = SourceBuildMovie;
    'y' =>
        operation = SourceColors;
    'c' =>
        operation = SourceComplete;
    'd' =>
        operation = SourceFolder;
    'q' =>
        operation = SourceLinked;
    'g' =>
        operation = SourceProject;
    'j' =>
        operation = SourceReadAttached;
    'D' =>
        operation = ViewerList;
    'B' =>
        operation = ViewerBinary;
    'Q' =>
        operation = ViewerRead;
    }
    return ref PairedText(words[0], words[1], words[2], words[3], words[4], source,
        operation, chan[1] of Idedeskpane->Reply);
}


# EN: Send the fixed reply and its counted scalar fragments on the owned port.
# RU: Передать фиксированный ответ и порции текста через принадлежащий задаче порт.
textanswerparts(codec: Uibridge, port: ref RecordPort, revision, saved, anchor, caret: int, reply: string, partsize: int)
{
    parts := len reply / partsize + (len reply % partsize != 0);
    textsend(port, "k" + codec->hexword(revision) + codec->hexword(saved) +
        codec->hexword(anchor) + codec->hexword(caret) + codec->hexword(parts));
    for (first := 0; first < len reply; ) {
        last := len reply;
        if (last-first > partsize) {
            last = first + partsize;
        }
        textsend(port, reply[first:last]);
        first = last;
    }
}


# EN: Preserve the ordinary editor response fragmentation. Only the VFS
# model reader selects larger bounded records below.
# RU: Сохранить дробление ответа редактора; лишь чтение модели выбирает
# более крупные ограниченные записи ниже.
textanswer(codec: Uibridge, port: ref RecordPort, revision, saved, anchor, caret: int, reply: string)
{
    textanswerparts(codec, port, revision, saved, anchor, caret, reply, TextPart);
}


# EN: A negative lane owns editor transfers. Each file lane accepts only
# read-only requests, including when a previous listing is still draining.
# RU: Отрицательный номер обслуживает редакторы. Остальные порты принимают
# лишь запросы чтения, в том числе пока предыдущий каталог ещё передаётся.
textserve(codec: Uibridge, control: Processctl, commands: chan of ref PairedText, ready: chan of int, lane: int)
{
    port: ref RecordPort;
    endpoint := "/ide-source";
    if (lane >= 0) {
        endpoint = "/ide-files-" + string lane;
    }
    {
        port = textnamed->open(endpoint);
    } exception {
        * => ready <-= 0; return;
    }
    ready <-= control->pid();
    sys := load Sys Sys->PATH;
    files := load Idefileops Idefileops->PATH;
    for (;;) {
        job := textrequest(codec, port, textrecv(port));
        # EN: The viewer has no editor slot. Its operations are read-only and
        # run here on the file service, with the same workspace namespace.
        # RU: Просмотрщик не занимает слот редактора; чтение идёт через службу.
        if (job != nil && (job.apply == ViewerList || job.apply == ViewerRead || job.apply == ViewerBinary)) {
            if (job.slot != 0 || job.instance != 0 || job.anchor != 0 || job.caret != 0 ||
                (job.apply != ViewerList && job.revision != 0)) {
                textsend(port, "!");
                continue;
            }
            reply := "";
            if (job.apply == ViewerList) {
                reply = viewerlist(sys, job.source, job.revision);
            } else if (job.apply == ViewerBinary) {
                reply = viewerbinary(sys, files, job.source);
            } else {
                (status, bytes) := viewersnapshot(sys, files, job.source);
                if (len bytes) {
                    textutf8(codec, port, bytes);
                    continue;
                }
                reply = status;
            }
            partsize := TextPart;
            if (job.apply != ViewerList || (len job.source > 0 && job.source[0] == '=')) {
                partsize = ViewerReplyPart;
            }
            textanswerparts(codec, port, 0, 0, 0, 0, reply, partsize);
            continue;
        }
        if (lane >= 0) {
            textsend(port, "!");
            continue;
        }
        if (job != nil && job.apply == SourceReadAttached) {
            (ok, source) := readdebugarchive(sys, job.source, job.instance, job.revision);
            if (ok) {
                textanswer(codec, port, 0, 0, 0, 0, source);
            } else {
                textsend(port, "!");
            }
            continue;
        }
        if (job == nil || job.apply == SourceColors || job.apply == SourceComplete) {
            textsend(port, "!");
            continue;
        }
        commands <-= job;
        result := <-job.reply;
        if (result.status != Idecore->Ok) {
            detail := "";
            if (job.apply == SourceApply || job.apply == SourceBuildMovie) {
                detail = result.diagnostic;
            }
            textsend(port, "!" + detail);
            continue;
        }
        if (job.apply == SourceFolder) {
            result.transfer = searchfolder(sys, job.source);
        }
        textanswer(codec, port, result.revision, result.saved, result.anchor, result.caret, result.transfer);
    }
}


include "desktop-file-watch.b";


# EN: One analyzer per editor plus two independent read ports for each
# chooser. Keep all PIDs in the existing desktop shutdown list.
# RU: По анализатору на редактор и два порта чтения на каждый диалог.
# Все PID входят в штатный список завершения рабочего стола.
startanalysis(codec: Uibridge, control: Processctl, slots: int, stops: array of chan of int): array of int
{
    ready := chan of int;
    pids := array[slots+4+len stops] of int;
    for (index := 0; index < len pids; index++) {
        if (index < slots) {
            spawn analysisserve(codec, control, index + 1, ready);
        } else if (index < slots+4) {
            spawn textserve(codec, control, nil, ready, index-slots);
        } else {
            lane := index-slots-4;
            stops[lane] = chan of int;
            spawn filewatchserve(control, ready, lane, stops[lane]);
        }
        pids[index] = <-ready;
        if (pids[index] == 0) {
            for (previous := 0; previous < index; previous++) {
                control->kill(pids[previous]);
            }
            raise "fail: open paired read channel";
        }
    }
    return pids;
}


# EN: Convert copied scalar token spans to counted ASCII UTF-16 ranges for TextField.
# RU: Преобразовать интервалы токенов из символов в диапазоны UTF-16 для TextField.
syntaxranges(codec: Uibridge, catalog: Idesyntax->Result, source: string): string
{
    offsets := array[len source + 1] of int;
    unit := 0;
    for (i := 0; i < len source; i++) {
        offsets[i] = unit;
        unit += 1 + (source[i] > 16rffff);
    }
    offsets[len source] = unit;
    data := array[len catalog.tokens * 17] of byte;
    used := 0;
    for (index := 0; index < len catalog.tokens; index++) {
        token := catalog.tokens[index];
        if (token.kind >= 2) {
            data[used] = byte('0' + token.kind);
            data[used+1:] = array of byte codec->hexword(offsets[token.first]);
            data[used+9:] = array of byte codec->hexword(offsets[token.last]);
            used += 17;
        }
    }
    return string data[:used];
}


# EN: Project sorted lexical candidates and the full scalar token replacement range.
# RU: Вернуть отсортированные подсказки и границы полной замены токена в символах.
sourcecandidates(query: Idetokenquery, catalog: Idesyntax->Result, job: ref PairedText): (int, int, string)
{
    (status, token) := query->at(catalog, job.revision, job.anchor, job.caret - 1);
    if (status == query->Ok && job.anchor == Idesyntax->ActionScript && token.kind == 4 &&
        job.source[token.first:token.last] == "this") {
        return (token.first, token.last, "this");
    }
    if (status != query->Ok || token.kind != 1 || job.caret <= token.first ||
        job.caret - token.first > query->MaxPrefix) {
        return (0, 0, "");
    }
    prefix := job.source[token.first:job.caret];
    (completion, names) := query->complete(catalog, job.revision, job.anchor, job.source, prefix,
        query->MaxCandidates);
    output := "";
    if (completion == query->Ok) {
        current := job.source[token.first:token.last];
        for (i := 0; i < len names; i++) {
            if (names[i] != current) {
                if (output != "") {
                    output += "\n";
                }
                output += names[i];
            }
        }
    }
    return (token.first, token.last, output);
}


# EN: Scan copied drafts for one slot on its independent read-only port.
# RU: Разбирать копии черновиков одного слота на его отдельном порту.
analysisserve(codec: Uibridge, control: Processctl, slot: int, ready: chan of int)
{
    port: ref RecordPort;
    {
        port = textnamed->open("/ide-analysis-" + string slot);
    } exception {
        * =>
            sys := load Sys Sys->PATH;
            sys->fprint(sys->fildes(2), "IDE analysis slot %d: %r\n", slot);
            ready <-= 0;
            return;
    }
    ready <-= control->pid();
    syntax := load Idesyntax Idesyntax->PATH;
    query := load Idetokenquery Idetokenquery->PATH;
    for (;;) {
        job := textrequest(codec, port, textrecv(port));
        if (job == nil || job.slot != slot || (job.apply != SourceColors && job.apply != SourceComplete) ||
            syntax == nil || query == nil ||
            job.caret > len job.source) {
            textsend(port, "!");
            continue;
        }
        catalog := syntax->inspect(Idesyntax->Request(1, job.revision, job.anchor, job.source, 0));
        if (catalog.status != syntax->Ok) {
            textsend(port, "!");
        } else if (job.apply == SourceColors) {
            textanswer(codec, port, job.revision, 0, 0, 0, syntaxranges(codec, catalog, job.source));
        } else {
            (first, last, names) := sourcecandidates(query, catalog, job);
            textanswer(codec, port, job.revision, 0, first, last, names);
        }
    }
}


# EN: Start the independently cancellable editor exchange and return its PID.
# RU: Запустить отдельно отменяемый обмен редакторов и вернуть его PID.
starttext(codec: Uibridge, control: Processctl): (chan of ref PairedText, int)
{
    textnamed = load Styxnamed Styxnamed->PATH;
    if (textnamed == nil || control == nil) {
        raise "fail: paired editor channel module";
    }
    textnamed->init();
    commands := chan of ref PairedText;
    ready := chan of int;
    spawn textserve(codec, control, commands, ready, -1);
    pid := <-ready;
    if (pid == 0) {
        raise "fail: open paired editor channel";
    }
    return (commands, pid);
}


include "desktop-search.b";
include "desktop-viewer-files.b";
include "desktop-utf8.b";


# EN: Prefer open drafts over VFS contents. Never create an editor for a search probe.
# RU: Читать открытый черновик прежде файла в VFS. Не открывать окно ради проверки.
linkedsource(desktop: ref DesktopState, path: string): Idedeskpane->Reply
{
    result: Idedeskpane->Reply;
    result.status = Idecore->NotFound;
    if (len path < 2 || path[0] != '/' || workspacekind(path) != Idedeskpane->Editor) {
        return result;
    }
    for (i := 0; i < len desktop.windows; i++) {
        if (desktop.windows[i] != nil && desktop.shown[i].path == path &&
            desktop.shown[i].kind == Idedeskpane->Editor) {
            return panecall(desktop.windows[i], Idedeskpane->FetchSource, "", nil);
        }
    }
    (status, contents) := desktop.files->read(desktop.sys, path, Idefileops->MaxBytes);
    if (status == Idefileops->Ok) {
        result.status = Idecore->Ok;
        result.transfer = contents;
    }
    return result;
}


# EN: Validate a request against the live slot, then use its ordinary pane channel.
# RU: Сверить запрос с живым слотом и использовать штатный канал его панели.
textcommand(job: ref PairedText, desktop: ref DesktopState)
{
    if (job.apply == SourceBuildMovie) {
        job.reply <-= rebuildas3movie(desktop, job.slot, job.source);
        return;
    }
    windows := desktop.windows;
    identity := desktop.textids;
    loaded := desktop.textloaded;
    slot := job.slot - 1;
    result: Idedeskpane->Reply;
    result.status = Idecore->Conflict;
    if (slot >= 0 && slot < len windows && identity[slot] == job.instance && windows[slot] != nil) {
        if (job.apply == SourceFolder && loaded[slot] == job.instance) {
            result.status = Idecore->Ok;
            # EN/RU: The port owner does the I/O / чтение выполняет владелец порта.
        } else if (job.apply == SourceLinked && loaded[slot] == job.instance) {
            result = linkedsource(desktop, job.source);
        } else if (job.apply == SourceProject && loaded[slot] == job.instance) {
            result = sourceprojectpaths(desktop, slot+1);
        } else if (job.apply == SourceApply && loaded[slot] == job.instance) {
            if (desktop.debugrebuilding) {
                result.diagnostic = "Wait for the current rebuild before applying another edit.";
            } else if (desktop.localdebug != nil && desktop.debugattached) {
                result = applylocaldebug(desktop, windows[slot], job.revision);
            } else {
                result = applyattachedsource(desktop, windows[slot], job.revision);
            }
        } else if (job.apply == SourceSubmit && loaded[slot] == job.instance) {
            result = panecall(windows[slot], Idedeskpane->SubmitLine, job.source, nil);
        } else if (job.apply == SourceReplace || job.apply == SourceSelect) {
            event := ref Uibridge->Message(Uibridge->Request, 0, job.apply, job.revision, job.anchor, job.caret, "");
            result = panecall(windows[slot], Idedeskpane->SyncSource, job.source, event);
        } else if (job.apply == SourceFetch) {
            result = panecall(windows[slot], Idedeskpane->FetchSource, "", nil);
            if (result.status == Idecore->Ok) {
                loaded[slot] = job.instance;
            }
        }
    }
    job.reply <-= result;
}


include "desktop-publish.b";
