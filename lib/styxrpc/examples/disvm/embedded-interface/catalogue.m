# Copyright (c) 2026 bhgv
# EN: Declare the public interface that the compiler retains in catalogue.dis.
# RU: Открытый интерфейс, который компилятор сохраняет в catalogue.dis.
Catalogue: module {
    Step: con 42; # Added by the native and C implementations.
    Label: con "☀; }"; # Delimiters inside a string belong to the constant.
    Floor: con big "-9223372036854775808"; # Exact signed 64-bit boundary.
    Weight: con 1.125; # A finite Limbo real.

    Entry: adt {
        Initial: con 7; # Qualified lookup uses Entry.Initial.
        count: int; # One stock field in the serialized declaration.
    };

    Item: type ref Entry; # Assign the same newly constructed ADT to this alias.

    add: fn(input: int): int; # Use an ordinary compiled typed call after load.
};
