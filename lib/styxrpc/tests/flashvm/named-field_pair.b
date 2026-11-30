# Copyright (c) 2026 bhgv
# EN: Check exact named references to fields of one actual native Limbo ADT.
# RU: Проверить точные именованные ссылки на поля настоящего нативного ADT Limbo.
implement Client;
include "sys.m";
include "styxnamed.m";
include "styxfield.m";

Client: module { init: fn(); };
Model: adt
{
    hits: int;   # Writable count owned by the Limbo instance.
    misses: int; # Second independent field published read-only.
};

Tagged: adt
{
    pick {
    Amount or Count =>
        amount: int; # Native field shared by these two tags.
    Label =>
        label: string; # Live managed value under a different tag.
    }
};

sys: Sys; # Native system operations and terminal upload.
named: Styxnamed; # Paired channel for reference transfer.
refs: Styxmodref; # Typed exact field leases.
fields: Styxfield; # Guest owner of each publication.
v: Styxvalue; # Encode a synchronization pulse.
selections: int; # Count evaluations of the receiver used for native capture.
RecordPort, Message, RecordMessage: import named;

include "named_record_checks.b";
Cell: import refs;
Field: import fields;
Value: import v;
Hits: con "/mounted/native-fields.dis/.var/hits"; # Stable path for the first publication.
Misses: con "/mounted/native-fields.dis/.var/misses"; # The read-only field.

include "named_movie_upload.b";


# EN: Return the original instance and count each evaluation of its expression.
# RU: Вернуть исходный экземпляр и посчитать вычисления выражения получателя.
choose(owner: ref Model): ref Model
{
    ++selections;
    return owner;
}


# EN: Escape the pick scope with a capture of an exact tagged instance.
# RU: Вернуть захват точного экземпляра за пределы области pick.
captureamount(owner: ref Tagged): (ref Tagged, ref fn(owner: ref Tagged, operation, value: int): (int, int))
{
    pick item := owner {
    Amount or Count =>
        return ref item.amount;
    * =>
        raise "expected a tagged amount";
    }
}


# EN: Verify the generated tag check before it may touch a different layout.
# RU: Проверить сгенерированную проверку тега до обращения к другой раскладке.
checktagged()
{
    (owner, access) := captureamount(ref Tagged.Count(5));
    other := ref Tagged.Label("retained");
    (ok, found) := access(other, Styxfield->Set, 73);
    if (ok || found != 0) {
        raise "tagged accessor accepted a different layout";
    }
    (ok, found) = access(owner, Styxfield->Set, 25);
    if (!ok || found != 25) {
        raise "escaped tagged capture lost the selected field";
    }
    if (other.label != "retained") {
        raise "refusing the tag changed another field";
    }
}


# EN: Access the actual Model.hits slot. Thirteen demonstrates application refusal.
# RU: Обратиться к полю Model.hits. Тринадцать демонстрирует отказ приложения.
hits(owner: ref Model, operation, value: int): (int,int)
{
    if (operation == Styxfield->Set) {
        if (value == 13) {
            return (0, owner.hits);
        }
        owner.hits = value;
    }
    return (1, owner.hits);
}


# EN: Check a text proof over the borrowed port without changing any lease.
# RU: Проверить текстовый ответ на заимствованном порте, не меняя аренды.
expect(port: ref RecordPort, expected: string)
{
    bytes := wire_body(port.recv(Styxnamed->RawRecords));
    if (!len bytes || int bytes[0] != Styxnamed->Text || string bytes[1:] != expected) {
        if (len bytes) {
            sys->print("expected %s, got tag %d and text %s\n", expected, int bytes[0], string bytes[1:]);
        }
        raise "unexpected native field proof";
    }
}


# EN: Attach one forwarded module reference before the next port operation.
# RU: Подключить одну пересланную ссылку на поле до следующей операции порта.
take(port: ref RecordPort): ref Cell
{
    return refs->adopt(wire_body(port.recv(Styxnamed->RawRecords)));
}


# EN: Compare two complete descriptors byte for byte, including the Qid.
# RU: Сравнить полные дескрипторы побайтово, включая Qid.
same(left, right: array of byte): int
{
    if (len left != len right) {
        return 0;
    }
    for (i := 0; i < len left; ++i) {
        if (left[i] != right[i]) {
            return 0;
        }
    }
    return 1;
}


# EN: Test whether writing the borrowed reference succeeds.
# RU: Проверить успех записи по заимствованной ссылке.
canwrite(cell: ref Cell, value: int): int
{
    {
        cell.write(value);
    } exception error {
    "*" =>
        return 0;
    }
    return 1;
}


# EN: Test whether the stale borrowed reference still admits a read.
# RU: Проверить, допускает ли устаревшая ссылка чтение.
canread(cell: ref Cell): int
{
    {
        cell.read();
    } exception error {
    "*" =>
        return 0;
    }
    return 1;
}


# EN: Wait for the close worker to retire an exact VFS layer before reusing its path.
# RU: Дождаться снятия точного слоя потоком закрытия до повторного использования пути.
retired(path: string)
{
    for (attempt := 0; attempt < 200; ++attempt) {
        (status, nil) := sys->stat(path);
        if (status < 0) {
            return;
        }
        sys->sleep(10);
    }
    raise "native field publication still active: " + path;
}


# EN: A publication rejected during reference capture must release its node.
# RU: Публикация, отклонённая при захвате ссылки, должна освободить узел.
invalidpath(owner: ref Model)
{
    path := "/not-a-module-export";
    rejected := 0;
    {
        wrong := fields->publishint(path, 1, owner, hits);
        wrong.close();
    } exception e {
    "*" =>
        rejected = 1;
    }
    if (!rejected) {
        raise "a non-module path admitted an Int32 reference";
    }
    retired(path);
}


# EN: Verify both live fields, explicit retirement and a replacement at the same path.
# RU: Проверить оба поля, явное снятие публикации и замену по тому же пути.
init()
{
    sys = load Sys Sys->PATH;
    named = load Styxnamed Styxnamed->PATH;
    refs = load Styxmodref Styxmodref->PATH;
    fields = load Styxfield Styxfield->PATH;
    v = load Styxvalue Styxvalue->PATH;
    named->init();
    refs->init();
    fields->init();
    v->init();
    checktagged();
    port := named->open("/native-fields");
    first := ref Model(41, 7);
    original := first;
    invalidpath(first);
    saved := ref choose(first).hits; # Capture occurs before publication and evaluates choose once.
    first = ref Model(901, 902); # The saved reference keeps the preceding instance.
    published := fields->publishintref(Hits, 1, saved);
    observer := fields->publishintref(Misses, 0, ref original.misses);
    if (selections != 1) {
        raise "native field capture evaluated its receiver more than once";
    }
    start("named-field.swf");
    port.send(ref RecordMessage.Typed(ref Message.Modref(published.reference)));
    port.send(ref RecordMessage.Typed(ref Message.Modref(observer.reference)));
    port.send(ref RecordMessage.Typed(ref Message.Modref(published.reference))); # Also bind the field to an unqualified AS name.
    expect(port, "41,7");

    original.hits = 84; # Direct Limbo assignment to the actual published slot.
    original.misses = 12;
    port.send(wire_message(v->encode(ref Value.Logical(1))));
    forwarded := take(port);
    readOnly := take(port);
    expect(port, "84,12,-2147483648,99");
    compound(port);
    nestedandarray(port);
    port.close(); # The returned references still hold the exact published paths.
    old := forwarded.payload();
    if (!same(old, published.reference.payload()) || !same(readOnly.payload(), observer.reference.payload())) {
        raise "forwarding changed the field descriptor or its rights";
    }
    if (original.hits != -2147483647-1 || original.misses != 12 ||
        first.hits != 901 || first.misses != 902) {
        raise "FlashVM changed the wrong Limbo ADT or field";
    }
    if (canwrite(readOnly, 78) || original.misses != 12 || !canwrite(forwarded, -5) ||
        original.hits != -5 || readOnly.read() != 12 || selections != 1) {
        raise "readonly field or saved capture selected the wrong native state";
    }

    published.close();
    published.close(); # Repeated close is harmless.
    observer.close();
    retired(Hits);
    retired(Misses);
    replacement := fields->publishint(Hits, 1, first, hits);
    if (canread(forwarded) || canread(readOnly) || same(old, replacement.reference.payload()) ||
        canwrite(replacement.reference, 13) || replacement.reference.read() != 901 || first.hits != 901) {
        raise "old reference reached a replacement publication";
    }
    replacement.close();
    retired(Hits);
    readOnly.close();
    forwarded.close();
    sys->print("PASS native named-field RPC paired VMs\n");
}


include "named-field_compound.b";
