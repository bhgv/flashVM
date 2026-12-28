# Copyright (c) 2026 bhgv
# EN: Revision-bound compiler jobs over Dis channels.
# RU: Задания компиляции по ревизии через каналы Dis.
Idecompiler: module
{
    PATH: con "idecompiler.dis"; # Portable channel worker, built with matching interfaces.
    Build, # Begin/snapshot, compile and finish one revision-bound workspace job.
    Shutdown: con iota; # Acknowledge after all prior builds; endpoint is then terminal.


    # Borrowed request values must remain immutable until the unique reply.
    Request: adt
    {
        id: int; # Nonnegative caller correlation identity.
        operation: int; # Build or Shutdown.
        document: int; # Workspace document identity.
        revision: int; # Exact expected source revision.
        language: int; # Fircompiler AS1/AS2/AS3/Limbo constant.
        target: int; # Fircompiler target or exact AS3 target from as3target.
        optimize: int; # Exactly zero or one.
        path: string; # Logical source path, empty for an unnamed build.
        includes: array of (string, array of byte); # Build-only source and SWC snapshots.
        reply: chan of Reply; # Required rendezvous; consume before abandoning call.
    };


    # First located compiler error for one immutable build snapshot.
    # Первая ошибка с координатой для одного неизменяемого снимка сборки.
    Diagnostic: adt
    {
        file: string; # Other logical source path, empty for the built editor.
        note: string; # Plain message for display inside the editor.
        line: int; # One-based physical source line.
        offset: int; # Byte position in that file, -1 for a line-only error.
        length: int; # Byte width, zero for a position or a line-only error.
    };


    # Copied result metadata; the artifact is fetched separately through workspace.
    Reply: adt
    {
        id: int; # Original request correlation identity.
        status: int; # Workspace status; Ok does not mean native compiler success.
        compiler: int; # Native stage, or -1 if no compilation was attempted.
        ticket: int; # Snapshot ticket, zero if BeginBuild failed.
        diagnostic: string; # Plain copied native diagnostic; never markup.
        debug: array of byte; # Fresh symbols or FIRDBG1 only after admitted success.
        kind: int; # Public source diagnostic kind, zero for other failures.
        line: int; # One-based diagnostic line, zero if absent.
        offset: int; # Zero-based original UTF-8 byte offset, -1 if absent.
        length: int; # Diagnostic byte length, zero if absent.
        location: ref Diagnostic; # Immutable first location or nil.
    };


    # Load the optional builtin and spawn one sequential worker. workspace/owner
    # are borrowed live module/endpoint roots. Return nil if unavailable or nil
    # inputs. The worker awaits builds in order. Other Dis residents can continue.
    # Worker owns no document or UI and never shuts down the workspace.
    start: fn(workspace: Ideworkspace, owner: chan of Ideworkspace->Request): chan of Request;

    # EN: Compile a frozen AS3 workspace in the caller's VFS, including its sibling SWC.
    # RU: Собрать снимок проекта AS3 в VFS вызывающего, включая соседний SWC.
    project: fn(native: Fircompiler, optimize, debug: int, source: array of byte, path: string,
        includes: array of (string, array of byte)):
        (int, array of byte, array of byte, string, int, int, int, int, string, string);
    # EN: Encode a checked exact SWF version, encoding and debug policy into an
    # existing Request.target cell. Return -1 for an invalid tuple. Capability
    # (including built-in LZMA) is separately checked by the native compiler.
    # RU: Кодировать проверенные версию SWF, формат и отладку в существующее
    # поле Request.target. При неверном кортеже вернуть -1. Доступность LZMA
    # отдельно проверяется нативным компилятором.
    as3target: fn(swfversion, encoding, debug: int): int;

    # EN: Same sibling SWC snapshot as project, but with an exact target.
    # RU: Тот же снимок соседнего SWC, но с точной целью.
    projecttarget: fn(native: Fircompiler, optimize, debug, swfversion, encoding: int,
        source: array of byte, path: string, includes: array of (string, array of byte)):
        (int, array of byte, array of byte, string, int, int, int, int, string, string);
};
