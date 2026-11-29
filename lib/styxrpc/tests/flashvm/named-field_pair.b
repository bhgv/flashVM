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

sys: Sys; # Native system operations and terminal upload.
named: Styxnamed; # Paired channel for reference transfer.
refs: Styxmodref; # Typed exact field leases.
fields: Styxfield; # Guest owner of each publication.
v: Styxvalue; # Encode a synchronization pulse.
Port, Message: import named;
Cell: import refs;
Field: import fields;
Value: import v;
Hits: con "/mounted/native-fields.dis/.var/hits"; # Stable path for the first publication.
Misses: con "/mounted/native-fields.dis/.var/misses"; # The read-only field.

include "named_movie_upload.b";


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


# EN: Read the second field of that Model through its permanently read-only export.
# RU: Прочитать второе поле Model через экспорт только для чтения.
misses(owner: ref Model, operation, value: int): (int,int)
{
    return (operation == Styxfield->Get, owner.misses);
}


# EN: Check a text proof over the borrowed port without changing any lease.
# RU: Проверить текстовый ответ на заимствованном порте, не меняя аренды.
expect(port: ref Port, expected: string)
{
    bytes := port.recv();
    if (!len bytes || int bytes[0] != Styxnamed->Text || string bytes[1:] != expected) {
        raise sys->sprint("unexpected native field proof: %q", string bytes);
    }
}


# EN: Attach one forwarded module reference before the next port operation.
# RU: Подключить одну пересланную ссылку на поле до следующей операции порта.
take(port: ref Port): ref Cell
{
    pick message := port.recvvalue() {
    Modref =>
        return message.reference;
    * =>
        raise "expected an Int32 field reference";
    }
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
    raise "native field publication still active";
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
    port := named->open("/native-fields");
    first := ref Model(41, 7);
    original := first;
    invalidpath(first);
    published := fields->publishint(Hits, 1, first, hits);
    observer := fields->publishint(Misses, 0, first, misses);
    first = ref Model(901, 902); # The publications must keep the preceding instance.
    start("named-field.swf");
    port.sendvalue(ref Message.Modref(published.reference));
    port.sendvalue(ref Message.Modref(observer.reference));
    port.sendvalue(ref Message.Modref(published.reference)); # Also bind the field to an unqualified AS name.
    expect(port, "41,7");

    original.hits = 84; # Direct Limbo assignment to the actual published slot.
    original.misses = 12;
    port.send(v->encode(ref Value.Logical(1)));
    forwarded := take(port);
    readOnly := take(port);
    expect(port, "84,12,-2147483648,99");
    port.close(); # The returned references still hold the exact published paths.
    old := forwarded.payload();
    if (!same(old, published.reference.payload()) || !same(readOnly.payload(), observer.reference.payload())) {
        raise "forwarding changed the field descriptor or its rights";
    }
    if (original.hits != -2147483647-1 || original.misses != 12 ||
        first.hits != 901 || first.misses != 902) {
        raise "FlashVM changed the wrong Limbo ADT or field";
    }
    if (canwrite(readOnly, 78) || canwrite(forwarded, 13) || original.hits != -2147483647-1 ||
        !canwrite(forwarded, -5) || original.hits != -5 || readOnly.read() != 12) {
        raise "readonly field or rejected write changed native state";
    }

    published.close();
    published.close(); # Repeated close is harmless.
    observer.close();
    retired(Hits);
    retired(Misses);
    replacement := fields->publishint(Hits, 1, first, hits);
    if (canread(forwarded) || canread(readOnly) || same(old, replacement.reference.payload()) ||
        replacement.reference.read() != 901) {
        raise "old reference reached a replacement publication";
    }
    replacement.close();
    retired(Hits);
    readOnly.close();
    forwarded.close();
    sys->print("PASS native named-field RPC paired VMs\n");
}
