# Copyright (c) 2026 bhgv
# EN: Cross-module call used during migration with a live Sys.FD.
# RU: Межмодульный вызов для переноса с живым Sys.FD.
Resourcework: module {
    PATH: con "/resourcework.dis";
    start: fn(sys: Sys, position: ref Sys->FD): int;
    value: fn(): int;
};
