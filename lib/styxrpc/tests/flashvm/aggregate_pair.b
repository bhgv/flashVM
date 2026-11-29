# Copyright (c) 2026 bhgv
# EN: Check whole scalar records and native arrays from their original Limbo owners.
# RU: Проверить целые записи и массивы скаляров у исходных владельцев Limbo.
implement Test;
include "sys.m";
include "styxnamed.m";
include "styxfield.m";

Test: module { init: fn(); };

Model: adt
{
    count: int; # Read and written by both VMs.
    total: big; # Checked outside the exact range of binary64 integers.
    label: string; # UTF-8 text from the actual native field.
};

sys: Sys; # Paired runtime and SWF upload.
fields: Styxfield; # Owner of the published leaf groups.
named: Styxnamed; # Existing named rendezvous service.
Port: import named;
Field, Group: import fields;
Base: con "/mounted/aggregate.dis/.var/"; # Driver prepares the parent directory.
selected: int; # Number of evaluations of the publication's owner expression.

include "named_movie_upload.b";


# EN: Evaluate an owner expression once, despite publication of several fields.
# RU: Вычислить выражение владельца один раз при публикации нескольких полей.
source(model: ref Model): ref Model
{
    ++selected;
    return model;
}


# EN: Exercise rollback on a later positive-index collision, holding the conflicting leaf.
# RU: Проверить откат при конфликте следующего индекса, удерживая конфликтующий слот.
rollback(values: array of string): int
{
    busy := fields->publishstringref(Base+"busy-1", 1, ref values[1]);
    refused := 0;
    {
        group := fields->publishstrings(Base+"busy", 1, values);
        group.close();
    } exception e {
    "*" =>
        refused = 1;
    }
    (found, nil) := sys->stat(Base+"busy-0");
    busy.close();
    return refused && found != 0;
}


# EN: Offer the compiled record and the complete native array; verify the original owners and withdrawal.
# RU: Предложить скомпилированную запись и полный массив; проверить владельцев и снятие.
init()
{
    sys = load Sys Sys->PATH;
    fields = load Styxfield Styxfield->PATH;
    named = load Styxnamed Styxnamed->PATH;
    if (sys == nil || fields == nil || named == nil) {
        raise "missing aggregate adapters";
    }
    fields->init();
    named->init();
    owner := ref Model(17, big 9007199254740992, "source");
    original := array[] of {"first", "last"};
    if (!rollback(original)) {
        raise "aggregate publication did not roll back after a collision";
    }
    record := fields->publishrecord(Base+"model", 1, source(owner));
    strings := fields->publishstrings(Base+"text", 1, original);
    values := array[] of {11, 12};
    ints := fields->publishints(Base+"ints", 1, values);
    wide := array[] of {big -9223372036854775808};
    bigs := fields->publishbigs(Base+"bigs", 1, wide);
    owner.label = "updated";
    start("aggregate.swf");
    port := named->open("/aggregate-rpc");
    port.sendvalue(record.message);
    port.sendvalue(strings.message);
    port.sendvalue(ints.message);
    port.sendvalue(bigs.message);
    proof := port.recv();
    if (len proof < 2 || int proof[0] != Styxnamed->Text) {
        raise "missing aggregate proof";
    }
    expected := "updated,29,9007199254740993,edited,native,91,17,-9223372036854775808,1" +
        "/shared/9007199254740993/native/Title/Count/6/cycled";
    if (string proof[1:] != expected ||
        selected != 1 || owner.count != 29 || owner.total != big 9007199254740993 ||
        original[0] != "edited" || original[1] != "native" ||
        values[0] != 91 || wide[0] != big 17) {
        raise sys->sprint("aggregate proof or exact owner inconsistent: %s", string proof[1:]);
    }
    record.close();
    strings.close();
    ints.close();
    bigs.close();
    port.close();
    (absent, nil) := sys->stat(Base+"model-label");
    if (absent == 0) {
        raise "aggregate close left a live field";
    }
    sys->print("PASS native aggregate RPC paired VMs\n");
}
