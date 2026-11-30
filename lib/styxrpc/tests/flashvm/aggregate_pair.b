# Copyright (c) 2026 bhgv
# EN: Check whole scalar records and native arrays from their original Limbo owners.
# RU: Проверить целые записи и массивы скаляров у исходных владельцев Limbo.
implement Test;
include "sys.m";
include "styxnamed.m";
include "styxfield.m";

Test: module { init: fn(); };

Details: adt
{
    offset: int; # Scalar of the current referenced descendant.
    values: array of big; # Initial native buffer retained by the projection.
    empty: array of string; # A nil native array still has an Array shape.
};

Profile: adt
{
    label: string; # An inline ADT field accessed through the same root.
    detail: ref Details; # A checked live reference edge.
};

Model: adt
{
    count: int; # Read and written by both VMs.
    total: big; # Checked outside the exact range of binary64 integers.
    profile: Profile; # Inline and referenced descendants with a scalar array.
};

sys: Sys; # Paired runtime and SWF upload.
fields: Styxfield; # Owner of the published leaf groups.
named: Styxnamed; # Existing named rendezvous service.
RecordPort, RecordMessage, Message: import named;

include "named_record_checks.b";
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


# EN: Retain a shared Number/decimal slot across views without losing 64-bit precision.
# RU: Удержать общий числовой или десятичный слот в представлениях с точностью 64 бит.
checkshared()
{
    v := load Styxvalue Styxvalue->PATH;
    DataGraph, Node, Value, Slot: import v;
    Attachment, Cell, Table, Tablekey, Message: import named;
    if (v == nil) {
        raise "missing aggregate value codec";
    }
    v->init();
    payload := v->build(ref DataGraph(ref Value.Link(0), array[] of {
        ref Node(Styxvalue->Arraykind, big 1, nil, array[] of {
            Slot(big 0, v->text("-9223372036854775808"))
        }, nil)
    }));
    original := named->shareval(payload);
    seed := v->build(ref DataGraph(ref Value.Link(0), array[] of {
        ref Node(Styxvalue->Arraykind, big 1, nil, array[] of {
            Slot(big 0, ref Value.Undefinedval(0))
        }, nil)
    }));
    attachments := array[1] of ref Attachment;
    attachments[0] = ref Attachment.Shared(
        array[] of {ref Tablekey(Styxnamed->NumericKey, nil, big 0)}, original);
    view := named->project(ref Message.Structure(seed, attachments));
    if (big view[0][0] != big -9223372036854775808) {
        raise "shared projection lost the minimum big";
    }
    view[0][0] = big 9223372036854775807;
    view.close();
    readback := named->project(ref Message.Shared(original));
    if (big readback[0] != big 9223372036854775807) {
        raise "shared projection lost the maximum big or closed the original";
    }
    readback.close();
    original.close();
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
    checkshared();
    captured := array[] of {big 41, big 9007199254741000};
    old := ref Details(10, captured, nil);
    owner := ref Model(17, big 9007199254740992, Profile("source", old));
    original := array[] of {"first", "last"};
    if (!rollback(original)) {
        raise "aggregate publication did not roll back after a collision";
    }
    rejected := 0;
    excessive := ref Details(9, array[64] of big, nil);
    {
        overflow := fields->publishrecord(Base+"overflow", 1, excessive);
        overflow.close();
    } exception {
        "*" =>
            rejected = 1;
    }
    (exists, nil) := sys->stat(Base+"overflow-offset");
    if (!rejected || exists == 0) {
        raise "oversized record left a partial publication";
    }
    record := fields->publishrecord(Base+"model", 1, source(owner));
    strings := fields->publishstrings(Base+"text", 1, original);
    values := array[] of {11, 12};
    ints := fields->publishints(Base+"ints", 1, values);
    wide := array[] of {big -9223372036854775808};
    bigs := fields->publishbigs(Base+"bigs", 1, wide);
    owner.profile.label = "updated";
    replacement := array[] of {big 7, big 8};
    owner.profile.detail = ref Details(23, replacement, nil);
    start("aggregate.swf");
    port := named->open("/aggregate-rpc");
    port.send(ref RecordMessage.Typed(record.message));
    port.send(ref RecordMessage.Typed(strings.message));
    port.send(ref RecordMessage.Typed(ints.message));
    port.send(ref RecordMessage.Typed(bigs.message));
    proof := wire_body(port.recv(Styxnamed->RawRecords));
    if (len proof < 2 || int proof[0] != Styxnamed->Text) {
        raise "missing aggregate proof";
    }
    expected := "updated,29,9007199254740993,edited,native,91,17,-9223372036854775808,1,23,77,0" +
        "/shared/9007199254740993/native/native carrier/native carrier/closed Limbo issuer/body view/nested view/12/255" +
        "/129/forwarded ticket/Title/Count/13/local/19/intonation/request/4/98/body";
    if (string proof[1:] != expected ||
        selected != 1 || owner.count != 29 || owner.total != big 9007199254740993 ||
        original[0] != "edited" || original[1] != "native" ||
        values[0] != 91 || wide[0] != big 17 || old.offset != 10 ||
        owner.profile.detail.offset != 31 || old.values[1] != big 77 || replacement[1] != big 8) {
        raise sys->sprint("aggregate proof or exact owner inconsistent: %s", string proof[1:]);
    }
    record.close();
    strings.close();
    ints.close();
    bigs.close();
    (absent, nil) := sys->stat(Base+"model-profile.detail.values.1");
    if (absent == 0) {
        raise "aggregate close left a live field";
    }
    entry := ref Details(14, array[] of {big 81}, nil);
    another := ref Details(18, nil, nil);
    rows := array[4] of ref Details;
    rows[0] = entry;
    rows[1] = entry;
    rows[3] = another;
    grid := fields->publishrecords(Base+"grid", 1, rows);
    rows[0] = another; # The published row still owns entry, including both aliases.
    Table: import named;
    view := named->project(grid.message);
    view[1].offset = 32;
    if (int view[0].offset != 32 || entry.offset != 32 || another.offset != 18) {
        raise "native row aliases do not select the same leaf";
    }
    view.close();
    port.send(ref RecordMessage.Typed(grid.message));
    board := wire_body(port.recv(Styxnamed->RawRecords));
    if (len board < 2 || int board[0] != Styxnamed->Text || string board[1:] != "4,32,61,112,71,named,18,null" ||
        entry.offset != 61 || entry.values[0] != big 112 || another.offset != 18) {
        raise "record array lost aliases or exact numeric and named slots";
    }
    grid.close();
    port.close();
    sys->print("PASS native aggregate RPC paired VMs\n");
}
