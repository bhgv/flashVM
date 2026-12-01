# Copyright (c) 2026 bhgv
# EN: A typed linkage contract for tagged layouts and shared tag groups.
# RU: Контракт связывания для размеченных раскладок и групп тегов.
OwnPick: module {
    PATH: con "own-pick.dis"; # Test provider selected by the caller.
    Message: adt {
        source: byte; # Shared prefix starts after the hidden NC64 tag.
        pick {
        Text =>
            text: string; # Managed text under the first tag.
        Note =>
            text: string; # The same structural layout under a different tag.
        Count =>
            count: int; # Different payload layout under the same base type.
        }
    };
    describe: fn(message: ref Message): string; # Exercise the base type's signature.
    note: fn(message: ref Message.Text): string; # Exercise a concrete variant signature.
};
