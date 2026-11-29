# Copyright (c) 2026 bhgv
# EN: Exercise the hosted Limbo syntax over one real shared hybrid graph.
# RU: Проверить синтаксис хостового Limbo на общем гибридном графе.

selectorcalls: int; # Counts how often the computed left-hand key executes.


# EN: Return the field name used for a chained assignment and count the call.
# RU: Вернуть имя поля для цепочки присваивания и посчитать вызов.
tablekey(): string
{
    ++selectorcalls;
    return "items";
}


# EN: Check distinct key types, graph identity and a saved path after root closure.
# RU: Проверить типы ключей, связи графа и сохранённый путь после закрытия корня.
checktableview()
{
    arraynode := ref Node(Styxvalue->Arraykind, big 1, nil,
        array[] of {Styxvalue->Slot(big 0, ref Value.Numeric(real 40))}, nil);
    rootnode := ref Node(Styxvalue->Tablekind, big 0, array[] of {
        Styxvalue->Field("2", v->text("text")),
        Styxvalue->Field("items", ref Value.Link(1))
    }, array[] of {Styxvalue->Slot(big 2, ref Value.Numeric(real 11))}, nil);
    root := named->sharevalue(v->build(ref DataGraph(ref Value.Link(0), array[] of {rootnode, arraynode})));
    cell := root.view();
    peer := root.view();
    root.close(); # Each view has its own independent lease.
    if (int cell[2] != 11 || string cell["2"] != "text") {
        raise "numeric and string keys unexpectedly merged";
    }
    cell[2] = 21;
    cell["2"] = "kept";
    cell[big 4294967294] = 29; # An unsigned graph index beyond the int cast range.
    if (int peer[2] != 21 || string peer["2"] != "kept" || int peer[big 4294967294] != 29) {
        raise "key-domain writes selected incompatible storage";
    }
    selectorcalls = 0;
    cell[tablekey()][2] = 55; # A computed path grows the nested Array.
    if (selectorcalls != 1 || int peer.items[2] != 55 || int peer.items.length != 3) {
        raise "chained assignment duplicated its key or lost sparse growth";
    }
    entry := cell.items[2]; # Retain the live path and reread the latest value below.
    peer.items["2"] = 57; # Array numeric strings identify the same index.
    number: int;
    number = entry; # A statically typed destination requests the matching value.
    if (number != 57) {
        raise "saved path returned an outdated value";
    }
    peer.alias = cell.items; # Two separately attached views of the same root still share identity.
    cell.alias[0] = 98;
    if (int peer.items[0] != 98) {
        raise "same-cell Table copy lost the shared edge";
    }
    peer.close();
    cell.close();
}
