# Copyright (c) 2026 bhgv
# EN: Capture all slots of a native scalar array and project its fixed length.
# RU: Захватывать все слоты нативного массива скаляров и сохранять фиксированную длину.


# EN: Keep each int in the supplied array; on refusal withdraw earlier slots.
# RU: Удержать каждый int в данном массиве, при отказе снять предыдущие слоты.
publishints(prefix: string, writable: int, items: array of int): ref Group
{
    group := newgroup(prefix, writable, len items);
    {
        for (i := 0; i < len items; ++i) {
            group.fields[i] = publishintref(prefix+"-"+string i, writable, ref items[i]);
        }
        group.message = groupmessage(group, nil);
        return group;
    } exception e {
    "*" =>
        group.close();
        raise e;
    }
}


# EN: Keep each big in the supplied array; on refusal withdraw earlier slots.
# RU: Удержать каждый big в данном массиве, при отказе снять предыдущие слоты.
publishbigs(prefix: string, writable: int, items: array of big): ref Group
{
    group := newgroup(prefix, writable, len items);
    {
        for (i := 0; i < len items; ++i) {
            group.fields[i] = publishbigref(prefix+"-"+string i, writable, ref items[i]);
        }
        group.message = groupmessage(group, nil);
        return group;
    } exception e {
    "*" =>
        group.close();
        raise e;
    }
}


# EN: Keep each string in the supplied array; on refusal withdraw earlier slots.
# RU: Удержать каждую строку в данном массиве, при отказе снять предыдущие слоты.
publishstrings(prefix: string, writable: int, items: array of string): ref Group
{
    group := newgroup(prefix, writable, len items);
    {
        for (i := 0; i < len items; ++i) {
            group.fields[i] = publishstringref(prefix+"-"+string i, writable, ref items[i]);
        }
        group.message = groupmessage(group, nil);
        return group;
    } exception e {
    "*" =>
        group.close();
        raise e;
    }
}
