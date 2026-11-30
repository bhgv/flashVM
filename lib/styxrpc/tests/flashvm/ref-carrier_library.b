# Copyright (c) 2026 bhgv
# EN: Use an exact scalar reference received on a typed channel inside a native RPC.
# RU: Использовать точную скалярную ссылку из типизированного канала внутри нативного RPC.
implement Relay;
include "sys.m";
include "styxnamed.m";

Relay: module
{
    relay: fn(input: chan of array of byte): chan of array of byte;
    caption: fn(id: int, text: string): (int, string); # Export the fields of one known variant.
};


Caption: adt
{
    id: int; # Common identifier of all variants.
    pick {
    Text =>
        text: string; # Payload of the selected Text variant.
    Count =>
        count: big; # Exact integral payload of the Count variant.
    }
};


# EN: Project the selected native case as an ordinary RPC tuple with compatible schema.
# RU: Спроецировать выбранный нативный вариант в обычный кортеж RPC с совместимой схемой.
caption(id: int, text: string): (int, string)
{
    value := ref Caption.Text(id, text);
    return (value.id, value.text);
}


# EN: Adopt the borrowed descriptor, update its original big and return it unchanged.
# RU: Принять дескриптор, изменить исходный big и вернуть тот же дескриптор.
relay(input: chan of array of byte): chan of array of byte
{
    named := load Styxnamed Styxnamed->PATH;
    refs := load Styxmodref Styxmodref->PATH;
    if (refs == nil || named == nil) {
        raise "cannot load the reference adapter";
    }
    RecordMessage, Table: import named;
    refs->init();
    named->init();
    wire := input.recv(Styxnamed->RawRecords);
    pick item := named->unpack(wire) {
    Reference =>
        if (item.target.asbig() != big 9007199254740992) {
            raise "typed ref channel selected a different export";
        }
        item.target.putbig(big 9007199254740993);
        item.target.close();
    * =>
        raise "typed ref channel lost the module reference";
    }
    output := chan[1] of array of byte;
    output.send(wire, Styxnamed->RawRecords);
    return output;
}
