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
TextPart: con 2048;    # Unicode scalars per named-channel source fragment.
TextParts: con 1024;   # Allows splitting at UTF-16 boundaries on the AS side.
SourceFetch, SourceReplace, SourceSelect, SourceSubmit, SourceApply, SourceBuildMovie: con iota; # Decoded wire operations.
SourceColors, SourceComplete: con iota + 6; # Read-only analysis operations on the separate port.
SourceReadAttached: con 8; # Read one embedded source range from the mounted debugger.
SourceFolder: con 10; # EN/RU: Search directory / каталог поиска.
SourceLinked: con 9; # EN/RU: Search input / текст для поиска.
ViewerList: con 12; # Read-only VFS directory page / Страница VFS.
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
        header[0] != 'D' && header[0] != 'Q')) {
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
    source := "";
    accepted := 1;
    limit := Idecore->MaxCharacters;
    analysis := header[0] == 'y' || header[0] == 'c';
    if (analysis) {
        limit = Idesyntax->MaxCharacters;
    }
    if (header[0] == 'q' || header[0] == 'd' || header[0] == 'D' || header[0] == 'Q') {
        limit = 256;
    }
    if (header[0] == 'j') {
        limit = 32;
    }
    for (i = 0; i < count; i++) {
        part := textrecv(port);
        if (len part > TextPart || len part > limit - len source) {
            accepted = 0;
        }
        if (accepted) {
            source += part;
        }
    }
    if (!accepted || (!analysis && header[0] != 's' && header[0] != 'e' &&
        header[0] != 'm' && header[0] != 'j' && header[0] != 'q' && header[0] != 'd' &&
        header[0] != 'D' && header[0] != 'Q' && count != 0)) {
        return nil;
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
    'Q' =>
        operation = ViewerRead;
    }
    return ref PairedText(words[0], words[1], words[2], words[3], words[4], source,
        operation, chan[1] of Idedeskpane->Reply);
}


# EN: Send the fixed reply and its counted scalar fragments on the owned port.
# RU: Передать фиксированный ответ и порции текста через принадлежащий задаче порт.
textanswer(codec: Uibridge, port: ref RecordPort, revision, saved, anchor, caret: int, reply: string)
{
    parts := (len reply + TextPart - 1) / TextPart;
    textsend(port, "k" + codec->hexword(revision) + codec->hexword(saved) +
        codec->hexword(anchor) + codec->hexword(caret) + codec->hexword(parts));
    for (first := 0; first < len reply; first += TextPart) {
        last := first + TextPart;
        if (last > len reply) {
            last = len reply;
        }
        textsend(port, reply[first:last]);
    }
}


# EN: Own the port and serialize source exchanges until Processctl retires it.
# RU: Владеть портом и упорядочивать обмен до остановки через Processctl.
textserve(codec: Uibridge, control: Processctl, commands: chan of ref PairedText, ready: chan of int)
{
    port: ref RecordPort;
    {
        port = textnamed->open("/ide-source");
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
        if (job != nil && (job.apply == ViewerList || job.apply == ViewerRead)) {
            if (job.slot != 0 || job.instance != 0 || job.anchor != 0 || job.caret != 0 ||
                (job.apply == ViewerRead && job.revision != 0)) {
                textsend(port, "!");
                continue;
            }
            reply := "";
            if (job.apply == ViewerList) {
                reply = viewerlist(sys, job.source, job.revision);
            } else {
                reply = viewerread(sys, files, job.source);
            }
            textanswer(codec, port, 0, 0, 0, 0, reply);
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


# EN: Start a lexical owner per editor slot, with PIDs owned by the desktop.
# RU: Запустить процесс разбора для каждого слота. Владельцем PID остаётся рабочий стол.
startanalysis(codec: Uibridge, control: Processctl, slots: int): array of int
{
    ready := chan of int;
    pids := array[slots] of int;
    for (index := 0; index < slots; index++) {
        spawn analysisserve(codec, control, index + 1, ready);
        pids[index] = <-ready;
        if (pids[index] == 0) {
            for (previous := 0; previous < index; previous++) {
                control->kill(pids[previous]);
            }
            raise "fail: open paired analysis channel";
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
    spawn textserve(codec, control, commands, ready);
    pid := <-ready;
    if (pid == 0) {
        raise "fail: open paired editor channel";
    }
    return (commands, pid);
}


include "desktop-search.b";
include "desktop-viewer-files.b";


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


# EN: Send the identity and source revision for a staged editor pane. For a newly
# created AS3-view bound draft, emptydraft certifies an empty buffer and caret zero.
# reused marks a vector whose bytes already belong to this AS3 pane owner.
# RU: Передать идентичность и ревизию исходника. Для нового привязанного окна
# в представлении AS3 флаг emptydraft подтверждает пустой буфер и каретку в начале.
# Флаг reused сообщает, что этот владелец AS3 уже получил те же байты геометрии.
textmetadata(codec: Uibridge, output: chan of array of byte, ticket, slot: int,
             owner: chan of Idedeskpane->Request, previous: array of chan of Idedeskpane->Request,
             identity: array of int, snapshot: Idedeskpane->Reply, active: int, draft: string,
             bound, emptydraft, reused: int)
{
    index := slot - 1;
    if (previous[index] != owner) {
        previous[index] = owner;
        identity[index]++;
    }
    if (snapshot.kind == Idedeskpane->Terminal) {
        send(codec, output, Idedesktop->TerminalView, ticket, slot, identity[index], codec->hexword(active == slot));
        return;
    }
    if (snapshot.kind == Idedeskpane->Vector) {
        mode := "";
        if (bound != 0) {
            mode = "d" + string bound;
        }
        flags := active == slot;
        if (reused) {
            flags |= Idedesktop->VectorRetainGeometry;
        }
        vectorviewmetadata(codec, output, ticket, slot, snapshot.revision,
            codec->hexword(identity[index]) + codec->hexword(snapshot.saved) + codec->hexword(flags) + mode,
            snapshot.colors);
        return;
    }
    language := "";
    name := snapshot.path;
    if (name == "") {
        name = draft;
    }
    extension := domains->suffix(name);
    if (name == "" || extension == ".b" || extension == ".bs" || extension == ".m") {
        language = "limbo";
    }
    if (extension == ".as") {
        language = "as2";
    }
    if (extension == ".as1" || extension == ".as2" || extension == ".as3") {
        language = extension[1:];
    }
    if (bound) {
        language += "c";
        if (emptydraft) {
            language += "e";
        }
    }
    send(codec, output, Idedesktop->SourceView, ticket, slot, snapshot.revision,
        codec->hexword(identity[index]) + codec->hexword(snapshot.saved) +
        codec->hexword(active == slot) + codec->hexword(snapshot.rangefirst) +
        codec->hexword(snapshot.rangelast) + language + "\n" + snapshot.path);
}


# EN: Keep the vector header within the common message size. The AS3 layer
# and library catalog follows as counted ASCII fragments for the same owner/ticket.
# RU: Уложить заголовок в общий предел сообщения. Каталог слоёв и ресурсов AS3
# идёт нумерованными фрагментами ASCII для того же владельца и билета.
vectorviewmetadata(codec: Uibridge, output: chan of array of byte, ticket, slot, revision: int, header, colors: string)
{
    catalog := "";
    if (len colors >= 9 && colors[0] == 'q') {
        (valid, size) := codec->parseword(array of byte colors[:9], 1);
        if (!valid || size < 0 || size > len colors-9) {
            raise "fail: desktop vector catalog";
        }
        catalog = colors[9:9+size];
        colors = colors[9+size:];
    }
    send(codec, output, Idedesktop->VectorView, ticket, slot, revision, header + colors);
    for (offset := 0; offset < len catalog;) {
        end := offset + Uibridge->MaxText - 17;
        if (end > len catalog) {
            end = len catalog;
        }
        send(codec, output, Idedesktop->VectorView, ticket, slot, revision,
            "m" + codec->hexword(offset) + codec->hexword(len catalog) + catalog[offset:end]);
        offset = end;
    }
}


# EN: Publish a bounded output delta for a live terminal. The first fragment
# may replace the retained tail. No layout ticket or scene is changed.
# RU: Передать порцию вывода. Первая часть может заменить сохранённый хвост.
# Билет компоновки и снимок при этом не меняются.
terminaloutput(codec: Uibridge, output: chan of array of byte, slot, generation: int, owner: chan of Idedeskpane->Request)
{
    delta := panecall(owner, Idedeskpane->TerminalDelta, "", nil);
    if (delta.status != Idecore->Ok) {
        return;
    }
    flags := delta.revision;
    if (delta.transfer == "") {
        send(codec, output, Idedesktop->TerminalOutput, generation, slot, flags, "");
    }
    limit := Uibridge->MaxText / 4;
    for (first := 0; first < len delta.transfer; first += limit) {
        last := first + limit;
        if (last > len delta.transfer) {
            last = len delta.transfer;
        }
        send(codec, output, Idedesktop->TerminalOutput, generation, slot, flags, delta.transfer[first:last]);
        flags &= 1;
    }
}
