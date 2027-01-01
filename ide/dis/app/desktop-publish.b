# Copyright (c) 2027 bhgv
# EN: Publish editor and terminal metadata on the desktop channel.
# RU: Публикация метаданных редактора и терминала по каналу рабочего стола.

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
