# Copyright (c) 2026 bhgv
# EN: Process a mixed message in a real typed RPC and project a cyclic native pick.
# RU: Обработать смешанное сообщение в типизированном RPC и спроецировать циклический pick.
implement Relay;
include "sys.m";
include "styxnamed.m";

Relay: module
{
    turn: fn(input: chan of array of byte): chan of array of byte; # Echo refs and return a native graph.
};

Branch: adt
{
    next: ref Branch; # Native recursive reference.
    pick {
    Title =>
        label: string; # Payload of the text branch.
    Count =>
        count: int; # Payload of the numeric branch.
    }
};


# EN: Retain the native branch tag and its own selected data in a portable node.
# RU: Сохранить в переносимом узле тег ветви и её собственные данные.
project(v: Styxvalue, branch: ref Branch, next: int): ref Styxvalue->Node
{
    Field, Node, Value: import v;
    link := Field("next", ref Value.Link(next));
    pick selected := branch {
    Title =>
        return ref Node(Styxvalue->Objectkind, big 0, array[] of {
            Field("tag", v->text("Title")), Field("label", v->text(selected.label)), link
        }, nil);
    Count =>
        return ref Node(Styxvalue->Objectkind, big 0, array[] of {
            Field("tag", v->text("Count")), Field("count", ref Value.Numeric(real selected.count)), link
        }, nil);
    }
    raise "missing native branch";
}


# EN: Project the exact two native objects and both links of their cycle.
# RU: Спроецировать два нативных объекта и обе связи их цикла.
cycle(v: Styxvalue): ref Styxvalue->Value
{
    DataGraph, Value: import v;
    first := ref Branch.Title(nil, "original");
    second := ref Branch.Count(first, 6);
    first.next = second;
    return v->build(ref DataGraph(ref Value.Link(0),
        array[] of {project(v, first, 1), project(v, first.next, 0)}));
}


# EN: Update the original exports through their descriptors and return both messages.
# RU: Изменить исходные экспорты через дескрипторы и вернуть оба сообщения.
turn(input: chan of array of byte): chan of array of byte
{
    named := load Styxnamed Styxnamed->PATH;
    v := load Styxvalue Styxvalue->PATH;
    refs := load Styxmodref Styxmodref->PATH;
    if (named == nil || v == nil || refs == nil) {
        raise "missing typed graph codecs";
    }
    Attachment, Message, Table: import named;
    Cell: import refs;
    named->init();
    v->init();
    refs->init();
    message := named->unpack(<-input);
    output := chan[2] of array of byte;
    pick record := message {
    Structure =>
        if (len record.attachments != 2) {
            raise "mixed typed graph lost its leaves";
        }
        view := named->project(message);
        title := string view.loop.title;
        exact: big;
        exact = view.data[0];
        original := string view.data[1];
        if (title != "roundtrip" || exact != big 9007199254740992 || original != "last") {
            raise "typed projection lost its snapshot or exact leaves";
        }
        rejected := 0;
        {
            view.loop.title = "invalid write";
        } exception {
            "*" =>
                rejected = 1;
        }
        if (!rejected) {
            raise "copied projection member accepted a write";
        }
        view.data[0] = exact+big 1;
        view.data[1] = "native";
        view.close();
        output <-= named->pack(message);
        for (i := 0; i < len record.attachments; ++i) {
            pick slot := record.attachments[i] {
            Modref =>
                slot.reference.close();
            }
        }
    * =>
        raise "expected a typed structured message";
    }
    output <-= named->pack(ref Message.Data(cycle(v)));
    return output;
}
