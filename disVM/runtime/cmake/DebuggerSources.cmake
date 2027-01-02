# Copyright (c) 2026 bhgv
# EN: Sources for the native Dis debugger and inspection service.
# RU: Исходники нативного отладчика и службы инспекции Dis.

target_sources(disvm PRIVATE
    debugger/service.c
    debugger/local_events.c
    debugger/modules.c
    debugger/condition_apply.c
    debugger/condition_parse.c
    debugger/transport.c
    debugger/pipe_transport.c
    debugger/mounted_reload.c
    debugger/namespace.c
    debugger/protocol.c
    debugger/profile.c
    debugger/inspector_owner.c
    debugger/frames.c
    debugger/migration_source.c
    debugger/migration_group.c
    debugger/inspection.c
    debugger/census_graph.c
    debugger/census_roots.c
    debugger/watch.c
    debugger/symbols.c
)
