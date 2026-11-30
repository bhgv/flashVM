# Copyright (c) 2026 bhgv
# EN: Drive a stock named-channel rendezvous from the paired Limbo application.
# RU: Проверить штатный именованный канал из парного приложения Limbo.
implement Client;
include "sys.m";
include "styxnamed.m";

Client: module { init: fn(); };
sys: Sys; # Paired runtime filesystem and scheduler.
named: Styxnamed; # Limbo binding to the common native registry.
v: Styxvalue; # Codec for copied scalar fields.
RecordPort, Cell, Message, Field, Table, RecordMessage: import named;

include "named_record_checks.b";
Value, Node, DataGraph: import v;


include "named_movie_upload.b";


# EN: Compare wire frames byte for byte, including embedded NUL values.
# RU: Сравнить сетевые кадры побайтово, включая нулевые байты.
equal(a, b: array of byte): int
{
    if (len a != len b) {
        return 0;
    }
    for (i := 0; i < len a; ++i) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}


# EN: Return one if a real VFS file rejects enrollment as a channel.
# RU: Вернуть единицу, если обычный файл VFS нельзя открыть как канал.
collision(): int
{
    {
        port := named->open("/named.swf");
        port.close();
    } exception e {
    "*" =>
        return 1;
    }
    return 0;
}


# EN: Both peers share the exact name. Test scalar and graph frames and lease retirement.
# RU: Общий точный путь у обеих сторон. Проверить скаляры, графы и закрытие аренды.
init()
{
    sys = load Sys Sys->PATH;
    named = load Styxnamed Styxnamed->PATH;
    if (named == nil) {
        raise "cannot load Styxnamed";
    }
    named->init();
    v = load Styxvalue Styxvalue->PATH;
    v->init();
    if (!collision()) {
        raise "named channel replaced an existing file";
    }
    blocking();
    port := named->open("/jobs");
    temporary := named->open("/jobs");
    temporary.close();
    (exists, meta) := sys->stat("/jobs");
    if (exists != 0 || meta.mode != 0 || sys->open("/jobs", Sys->OREAD) != nil) {
        raise "named channel failed to reserve its VFS name";
    }
    start("named.swf");
    value := array[] of {byte Styxnamed->Text, byte 'A', byte 0, byte 'B'};
    port.send(wire_message(value));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), value)) {
        raise "named channel scalar frame differs";
    }
    graph := wire_body(port.recv(Styxnamed->RawRecords));
    if (len graph < 2 || int graph[0] != Styxnamed->Snapshot) {
        raise "named channel array is not a snapshot";
    }
    port.send(wire_message(graph));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), graph)) {
        raise "named channel array frame changed on decode and encode";
    }
    cell := refexchange(port, graph);
    graphexchange(port, graph);
    indexexchange(port);
    raw := nativeindices(port);
    snapshotexchange(port, raw, graph);
    literalexchange(port, graph);
    memberexchange(port);
    nestedmemberexchange(port);
    pathrefexchange(port);
    checktableview();
    typedpathexchange(port);
    hybridviewexchange(port);
    port.close();
    for (i := 0; i < 100; ++i) {
        (exists, meta) = sys->stat("/jobs");
        if (exists < 0) {
            if (!equal(cell.get(), count111())) {
                raise "closing the channel retired a live cell lease";
            }
            value := raw.get();
            if (len value != 7 || int value[0] != Styxnamed->Text || string value[1:] != "edited") {
                raise "closing the channel retired a live numeric cell lease";
            }
            cell.close();
            raw.close();
            sys->print("PASS native named RPC paired VMs\n");
            return;
        }
        sys->sleep(10);
    }
    raise "last close did not release the name";
}


# EN: Construct the binary64 frame for 111 used in the alias write proof.
# RU: Собрать кадр binary64 числа 111 для проверки записи через ссылку.
count111(): array of byte
{
    return array[] of {byte Styxnamed->Number, byte 16r40, byte 16r5b, byte 16rc0,
        byte 0, byte 0, byte 0, byte 0, byte 0};
}


# EN: Read, change type, forward, and observe changes to one cell in both VMs.
# RU: Прочитать ячейку, сменить тип, передать её обратно и проверить изменения в обеих VM.
refexchange(port: ref RecordPort, snapshot: array of byte): ref Cell
{
    descriptor := wire_body(port.recv(Styxnamed->RawRecords));
    cell := named->adopt(descriptor);
    before := array[] of {byte Styxnamed->Number, byte 16r40, byte 16r35, byte 0,
        byte 0, byte 0, byte 0, byte 0, byte 0};
    if (!equal(cell.get(), before)) {
        raise "the new reference did not expose the AS source";
    }
    changed := array[] of {byte Styxnamed->Text, byte 'B', byte 0, byte 'C'};
    cell.set(changed);
    flag := array[] of {byte Styxnamed->Boolean, byte 1};
    port.send(wire_message(flag));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), changed)) {
        raise "AS value did not observe the changed scalar";
    }
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), descriptor) || !equal(cell.get(), flag)) {
        raise "AS assignment or forwarded cell identity changed";
    }
    port.send(wire_message(cell.payload()));
    after := count111();
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), after) || !equal(cell.get(), after)) {
        raise "assignment through the returned AS alias did not reach the source";
    }
    own := named->share(snapshot);
    port.send(wire_message(own.payload()));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), snapshot)) {
        raise "AS did not read the graph cell created by Limbo";
    }
    result := wire_body(port.recv(Styxnamed->RawRecords));
    if (len result != 7 || int result[0] != Styxnamed->Text || string result[1:] != "edited" ||
        !equal(own.get(), result)) {
        raise "AS alias did not update the cell created by Limbo";
    }
    own.close();
    return cell;
}


# EN: Replace a live graph with an array, then restore it through the returned alias.
# RU: Заменить живой граф массивом, затем восстановить граф через полученную ссылку.
graphexchange(port: ref RecordPort, replacement: array of byte)
{
    original := wire_body(port.recv(Styxnamed->RawRecords));
    if (len original <= 16384 || int original[0] != Styxnamed->Snapshot) {
        raise "the AS object did not produce a multi-fragment snapshot";
    }
    graph := named->adopt(wire_body(port.recv(Styxnamed->RawRecords)));
    if (!equal(graph.get(), original)) {
        raise "the graph reference lost the original snapshot";
    }
    port.send(wire_message(graph.payload()));
    ready := array[] of {byte Styxnamed->Boolean, byte 1};
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), original)) {
        raise "the graph snapshot lost shared array edges or a self-cycle";
    }
    graph.set(replacement);
    port.send(wire_message(ready));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), replacement)) {
        raise "the original AS slot did not see the array replacement";
    }
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), original) || !equal(graph.get(), original)) {
        raise "assigning through the AS alias did not restore the graph";
    }
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), original)) {
        raise "an edit to a local snapshot reached the shared cell without assignment";
    }
    edited := wire_body(port.recv(Styxnamed->RawRecords));
    if (equal(edited, original) || !equal(graph.get(), edited)) {
        raise "an assigned snapshot edit did not reach the shared cell";
    }
    graph.close();
    field := named->adopt(wire_body(port.recv(Styxnamed->RawRecords)));
    field.set(count111());
    port.send(wire_message(field.payload()));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), count111()) || !equal(wire_body(port.recv(Styxnamed->RawRecords)), field.payload()) ||
        !equal(wire_body(port.recv(Styxnamed->RawRecords)), count111())) {
        raise "capturing ref model.count again lost the updated field";
    }
    field.close();
}


# EN: Both runtimes read and write the same indexed slot. A noncanonical key stays separate.
# RU: Обе VM читают и записывают один элемент. Неканоническое имя остаётся отдельным.
indexexchange(port: ref RecordPort)
{
    one := array[] of {byte Styxnamed->Number, byte 16r3f, byte 16rf0, byte 0,
        byte 0, byte 0, byte 0, byte 0, byte 0};
    port.send(wire_message(one));
    numeric := wire_body(port.recv(Styxnamed->RawRecords));
    slot := named->adopt(numeric);
    initial := array[] of {byte Styxnamed->Number, byte 16r40, byte 16r35, byte 0,
        byte 0, byte 0, byte 0, byte 0, byte 0};
    if (!equal(slot.get(), initial)) {
        raise "capturing the AS array index did not expose the current element";
    }
    slot.set(count111());
    port.send(wire_message(slot.payload()));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), count111())) {
        raise "reading the AS array index bypassed the shared cell";
    }
    local := array[] of {byte Styxnamed->Number, byte 16r40, byte 16r5e, byte 16r40,
        byte 0, byte 0, byte 0, byte 0, byte 0};
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), local) || !equal(slot.get(), local)) {
        raise "writing the AS array index bypassed the shared cell";
    }
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), numeric)) {
        raise "numeric and string subscripts did not capture the same array index";
    }
    namedframe := wire_body(port.recv(Styxnamed->RawRecords));
    field := named->adopt(namedframe);
    if (equal(namedframe, numeric) || !equal(field.get(), initial)) {
        raise "the noncanonical string key collapsed onto the numeric index";
    }
    field.set(count111());
    port.send(wire_message(one));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), count111()) || !equal(wire_body(port.recv(Styxnamed->RawRecords)), local)) {
        raise "AS reads did not distinguish the computed key and index";
    }
    field.close();
    slot.close();
}


# EN: Share one raw numeric slot, assign a received alias at UInt32 max and verify ownership.
# RU: Разделить числовой слот, принять ссылку по максимальному UInt32 и проверить владение.
nativeindices(port: ref RecordPort): ref Cell
{
    descriptor := wire_body(port.recv(Styxnamed->RawRecords));
    cell := named->adopt(descriptor);
    initial := array[] of {byte Styxnamed->Number, byte 16r40, byte 16r35, byte 0,
        byte 0, byte 0, byte 0, byte 0, byte 0};
    if (!equal(cell.get(), initial)) {
        raise "native table publication selected the wrong namespace";
    }
    cell.set(count111());
    port.send(wire_message(cell.payload()));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), count111())) {
        raise "native numeric read did not observe the peer's write";
    }
    value := wire_body(port.recv(Styxnamed->RawRecords));
    if (len value != 7 || int value[0] != Styxnamed->Text || string value[1:] != "edited" ||
        !equal(cell.get(), value)) {
        raise "assigning through the native numeric alias did not update the cell";
    }
    field := wire_body(port.recv(Styxnamed->RawRecords));
    if (len field != 6 || int field[0] != Styxnamed->Text || string field[1:] != "named") {
        raise "the numeric slot changed the string with the same spelling";
    }
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), descriptor) || !equal(wire_body(port.recv(Styxnamed->RawRecords)), descriptor)) {
        raise "forwarding the native slot or its numeric alias lost identity";
    }
    namedkey := wire_body(port.recv(Styxnamed->RawRecords));
    word := named->adopt(namedkey);
    if (equal(namedkey, descriptor) || !equal(word.get(), field)) {
        raise "the named key and numeric index published the same cell";
    }
    word.set(count111());
    port.send(wire_message(count111()));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), count111()) || !equal(wire_body(port.recv(Styxnamed->RawRecords)), value)) {
        raise "named cell write also affected the numeric cell";
    }
    word.close();
    return cell;
}


# EN: Sample a cyclic graph with an AS alias and two leases to the same value cell.
# RU: Снять циклический граф с привязкой AS и двумя арендами одной ячейки.
snapshotexchange(port: ref RecordPort, source: ref Cell, graph: array of byte)
{
    before := source.get();
    source.set(graph);
    port.send(wire_message(count111()));
    snapshot := wire_body(port.recv(Styxnamed->RawRecords));
    if (len snapshot < 2 || int snapshot[0] != Styxnamed->Snapshot) {
        raise "a table containing live bindings did not produce a detached graph";
    }
    port.send(wire_message(snapshot));
    for (i := 0; i < 4; ++i) {
        if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), count111())) {
            raise "the sampled graph lost its cycle, shared identities, or distinct key";
        }
    }
    number := array[] of {byte Styxnamed->Number, byte 16r40, byte 16r35, byte 0,
        byte 0, byte 0, byte 0, byte 0, byte 0};
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), number) || !equal(wire_body(port.recv(Styxnamed->RawRecords)), graph) || !equal(source.get(), graph)) {
        raise "editing the received snapshot changed the source cell";
    }
    captured := named->adopt(wire_body(port.recv(Styxnamed->RawRecords)));
    if (!equal(captured.get(), snapshot)) {
        raise "creating a new cell did not capture the live slots of the assigned graph";
    }
    captured.close();
    source.set(before);
}


# EN: Write one frame from an independent Dis thread and report its return.
# RU: Записать один кадр из отдельного потока Dis и сообщить о возврате.
send(port: ref RecordPort, sent: chan of int)
{
    port.send(wire_message(array[] of {byte Styxnamed->Boolean, byte 1}));
    sent <-= 1;
}


# EN: A write must still be waiting until the other participant requests a read.
# RU: Запись должна ждать, пока другой участник не запустит чтение.
blocking()
{
    writer := named->open("/waiting");
    reader := named->open("/waiting");
    sent := chan[1] of int;
    spawn send(writer, sent);
    sys->sleep(50);
    alt {
    <-sent =>
        raise "named channel acknowledged before a read";
    * =>
        ;
    }
    frame := wire_body(reader.recv(Styxnamed->RawRecords));
    if (len frame != 2 || int frame[0] != Styxnamed->Boolean || int frame[1] != 1 || <-sent != 1) {
        raise "named channel rendezvous changed the sent value";
    }
    writer.close();
    reader.close();
}


# EN: Accept a literal reference and verify local root replacement and rebinding.
# RU: Принять ссылку на литерал и проверить локальную замену и перепривязку.
literalexchange(port: ref RecordPort, snapshot: array of byte)
{
    literal := named->adopt(wire_body(port.recv(Styxnamed->RawRecords)));
    initial := literal.get();
    if (len initial < 2 || int initial[0] != Styxnamed->Snapshot) {
        raise "anonymous array reference did not hold an array";
    }
    port.send(wire_message(literal.payload()));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), initial)) {
        raise "returned anonymous reference did not expose its value";
    }
    replacement := wire_body(port.recv(Styxnamed->RawRecords));
    if (equal(replacement, initial) || !equal(literal.get(), initial)) {
        raise "assigning a received root reference modified its original cell";
    }
    literal.close();

    first := named->share(snapshot);
    second := named->share(count111());
    port.send(wire_message(first.payload()));
    port.send(wire_message(second.payload()));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), second.payload()) || !equal(wire_body(port.recv(Styxnamed->RawRecords)), count111()) ||
        !equal(first.get(), snapshot) || !equal(second.get(), count111())) {
        raise "root rebinding changed a cell instead of replacing the local descriptor";
    }
    first.close();
    second.close();

    mixedexchange(port);
}


# EN: Select the attached lease at a mixed slot of the expected kind.
# RU: Взять подключённую аренду поля требуемого вида.
mixedcell(message: ref Field): ref Cell
{
    pick m := message {
    Shared =>
        return m.cell;
    }
    raise "expected named vector cell";
}


# EN: Verify one exact integral payload in a typed numeric field.
# RU: Проверить целое значение в типизированном числовом поле.
checkmixednumber(value: ref Value, expected: real)
{
    pick n := value {
    Numeric =>
        if (n.value == expected) {
            return;
        }
    }
    raise "wrong named vector number";
}


# EN: Round-trip three fields, repeat a lease and append a new Dis-owned cell.
# RU: Вернуть три поля, повторить одну аренду и добавить ячейку владельца Dis.
mixedexchange(port: ref RecordPort)
{
    message := typed_message(port.recv());
    items: array of ref Field;
    pick m := message {
    Mixed =>
        items = m.items;
    }
    if (len items != 3) {
        raise "wrong named vector length";
    }
    pick item := items[0] {
    Data =>
        checkmixednumber(item.val, real 17);
    * =>
        raise "first named vector field was not copied";
    }
    number := mixedcell(items[1]);
    text := mixedcell(items[2]);
    checkmixednumber(number.getval(), real 31);
    if (!equal(text.get(), v->encode(v->text("new")))) {
        raise "wrong initial named vector text";
    }
    text.setval(v->text("Limbo"));
    own := named->shareval(v->text("Dis"));
    reply := array[] of {
        ref Field.Data(ref Value.Numeric(real 77)),
        items[1], items[2], ref Field.Shared(own), items[1]
    };
    port.send(ref RecordMessage.Typed(ref Message.Mixed(reply)));
    proof := wire_body(port.recv(Styxnamed->RawRecords));
    if (len proof < 2 || int proof[0] != Styxnamed->Text ||
        string proof[1:] != "99,77,6,17,2,str,77,42,Limbo,again,42") {
        raise "copy or live alias differs after named vector exchange";
    }
    checkmixednumber(number.getval(), real 42);
    if (!equal(text.get(), v->encode(v->text("again"))) ||
        !equal(own.get(), v->encode(v->text("edited")))) {
        raise "FlashVM write did not reach the two leased cells";
    }
    number.close();
    text.close();
    own.close();
}


include "named_members.b";
include "named_nested_members.b";
include "named_path_refs.b";
include "named_table_view.b";
include "named_typed_paths.b";
include "named_hybrid_view.b";
