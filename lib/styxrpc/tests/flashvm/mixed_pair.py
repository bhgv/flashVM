# Copyright (c) 2026 bhgv
# EN: Compile both applications and run the ordinary paired executables over Styx.
# RU: Собрать оба приложения и запустить штатную пару через Styx.
import argparse
import os
from functools import partial
from pathlib import Path
from shutil import copyfile
import subprocess
from tempfile import TemporaryDirectory

from run import compile_image, paired_exchange
from vfs_control_gate import gated_exchange
from module_setup_gate import ModuleSetupGate
from channel_setup_gate import ChannelSetupGate
from cell_setup_gate import CellSetupGate
from int_ref_gate import IntRefGate, RefPortGate


# EN: Run the project frontend, FIR optimizer/object emitter and SWF linker.
# RU: Запустить фронтенд проекта, оптимизатор и эмиттер FIR и линкер SWF.
def compile_movie(args, directory, source, name, companions=()):
    movie = directory / (name + ".swf")
    objects = []
    for unit in (source, *companions):
        fir = directory / (unit.stem + ".fir")
        optimized = directory / (unit.stem + ".opt.fir")
        obj = directory / (unit.stem + ".swo")
        for command in ([args.as2, unit, fir], [args.fir, "check", fir],
                        [args.fir_opt, fir, optimized], [args.fir, "object", optimized, obj]):
            subprocess.run(command, check=True, timeout=15)
        objects.append(obj)
    subprocess.run([args.swl, "link", movie, *objects], check=True, timeout=15)


# EN: Fill the live-value catalogue to sixteen exports. The last method tests
# selection beyond the original limit on the same generation as managed calls.
# RU: Дополнить каталог живых значений до шестнадцати экспортов. Последний
# метод проверяет выбор за старым пределом в одном поколении со сложными вызовами.
def wide_library(directory, source):
    definitions = source.read_text()
    prototypes = []
    implementations = []
    for offset in range(13):
        name = f"offset{offset}"
        prototypes.append(f"    {name}: fn(value: int): int;")
        implementations.append(f"{name}(value: int): int {{ return value + {offset}; }}")
    insertion = definitions.index("    wide: fn")
    code = definitions[:insertion] + "\n".join(prototypes) + "\n" + definitions[insertion:]
    output = directory / source.name
    output.write_text(code + "\n" + "\n".join(implementations) + "\n")
    return output


# EN: Test the stock mounted exchange using only the compiled Limbo and AS applications.
# RU: Проверить штатный смонтированный обмен только с собранными приложениями Limbo и AS.
def main():
    parser = argparse.ArgumentParser()
    for field in ("source", "runtime", "player", "limbo", "as2", "fir", "fir-opt", "swl"):
        parser.add_argument("--" + field, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--jit", action="store_true")
    parser.add_argument("--tcp", action="store_true")
    profiles = parser.add_mutually_exclusive_group()
    for profile in ("mixed", "named", "named-buffer", "typed", "modref", "modref-reverse", "execute", "publish", "nodes",
                    "positioned", "withdraw", "dirlive", "rebind", "module-channel", "asinc-vfs", "asinc-chan", "private-channel",
                    "live-dis", "live-values", "live-stage", "named-adt", "named-field", "aggregate", "pick-record",
                    "table-access", "nested-record", "inline-record", "reenter", "result-channels",
                    "cancel-dis-call", "cancel-dis-channel", "cancel-vfs-read", "cancel-vfs-write",
                    "cancel-vfs-control", "cancel-dis-setup", "cancel-channel-setup", "cancel-cell-setup",
                    "cancel-int-ref", "cancel-ref-port"):
        profiles.add_argument("--" + profile, dest="profile", action="store_const", const=profile)
    parser.set_defaults(profile="mixed")
    args = parser.parse_args()
    tests = Path(__file__).resolve().parent
    name = args.profile
    if name == "result-channels":
        os.environ["STYXRPC_DIAGNOSTICS"] = "1"
    mode = "--jit" if args.jit else "--no-jit"
    with TemporaryDirectory(prefix="styxrpc-mixed-pair-") as scratch:
        directory = Path(scratch)
        fixture_bytes = b"A\x00RPC"
        if name == "mixed":
            (directory / "rpc-source").write_bytes(fixture_bytes)
            (directory / "created").mkdir()
        if name in ("publish", "nodes", "positioned", "withdraw", "dirlive"):
            (directory / "tools").mkdir()
        if name == "asinc-vfs":
            (directory / "tools/.prog").mkdir(parents=True)
            (directory / "tools/result").write_bytes(b"0")
            (directory / "front").mkdir()
            (directory / "front/result").write_bytes(b"1")
        if name == "live-dis":
            for folder, source in (
                ("library", tests / "live-dis_library.b"),
                ("replacement", args.source / "runtime/tests/loaded_exports/replacement.b"),
            ):
                (directory / folder).mkdir()
                compile_image(args, directory, source, folder + "/target.dis")
            (directory / "scalar.dis").write_bytes((directory / "replacement/target.dis").read_bytes())
            (directory / "gate").write_bytes(b"0")
            (directory / "cancel-gate").write_bytes(b"0")
            (directory / "malformed.dis").write_bytes(b"not a Dis image\n")
        if name == "aggregate":
            (directory / "mounted/aggregate.dis/.var").mkdir(parents=True)
            compile_image(args, directory, tests / "aggregate_library.b", "aggregate-library.dis")
        if name in ("pick-record", "nested-record", "inline-record"):
            (directory / ("mounted/" + name + ".dis/.var")).mkdir(parents=True)
        if name == "reenter":
            compile_image(args, directory, tests / "reenter_library.b", "reenter-library.dis")
        if name == "live-values":
            compile_image(args, directory, wide_library(directory, tests / "live-values_library.b"), "wide.dis")
        if name == "live-stage":
            (directory / "live/.var").mkdir(parents=True)
            compile_image(args, directory, tests / "live-stage_library.b", "stage-library.dis")
        if name == "named-adt":
            compile_image(args, directory, tests / "live-stage_library.b", "named-adt-library.dis")
            source = directory / "packet_values.b"
            copyfile(tests / source.name, source)
            compile_image(args, directory, source, "packet-values.dis")
        if name == "cancel-dis-call":
            compile_image(args, directory, tests / "cancel-dis-call_library.b", "cancel-target.dis")
            (directory / "call-gate").write_bytes(b"0")
        if name in ("cancel-dis-channel", "cancel-channel-setup"):
            compile_image(args, directory, tests / "cancel-dis-channel_library.b", "queues.dis")
        if name == "cancel-dis-channel":
            (directory / "channel-gate").write_bytes(b"0")
        if name in ("cancel-vfs-read", "cancel-vfs-write"):
            gate = "read-gate" if name == "cancel-vfs-read" else "write-gate"
            (directory / gate).write_bytes(b"0")
            (directory / "neighbour").write_bytes(b"Z")
        if name == "cancel-dis-setup":
            compile_image(args, directory, tests / "live-dis_library.b", "setup.dis")
        if name in ("cancel-vfs-control", "cancel-dis-setup", "cancel-channel-setup", "cancel-cell-setup", "cancel-int-ref"):
            (directory / "control-gate").write_bytes(b"0")
            (directory / "neighbour").write_bytes(b"Z")
        if name == "cancel-ref-port":
            (directory / "control-gate").write_bytes(b"0")
        if name == "cancel-vfs-control":
            (directory / "hold-dir").mkdir()
            (directory / "hold-dir/child").touch()
            for path in ("remove-by-cancel", "attr-cancel", "open-cancel"):
                (directory / path).touch()
        if name == "dirlive":
            (directory / "tools/before").touch()
        if name in ("modref-reverse", "cancel-int-ref"):
            (directory / "mounted/counter.dis/.var").mkdir(parents=True)
        if name == "named-field":
            (directory / "mounted/native-fields.dis/.var").mkdir(parents=True)
            compile_image(args, directory, tests / "ref-carrier_library.b", "ref-carrier.dis")
        if name == "rebind":
            for path, byte, unique in (("live", b"A", "base-only"), ("front", b"CCC", "front-only"),
                                       ("tail", b"BB", "tail-only")):
                branch = directory / path
                branch.mkdir()
                (branch / "value").write_bytes(byte)
                (branch / unique).write_bytes(byte[:1])
            (directory / "front/.prog").mkdir()
        modules = {
            "positioned": ("styxnodes", "styxexec"),
            "withdraw": ("styxexec",),
            "dirlive": ("styxexec", "styxnodes"),
            "rebind": ("styxexec",),
            "nodes": ("styxnodes",),
            "publish": ("styxexec",),
            "execute": ("styxexec",),
            "typed": ("styxvalue", "styxnamed"),
            "modref": ("styxnamed", "styxmodref"),
            "modref-reverse": ("styxnamed", "styxmodref", "styxnodes"),
            "module-channel": (),
            "live-dis": ("styxnodes",),
            "live-values": (),
            "live-stage": (),
            "named-adt": (),
            "result-channels": ("styxvalue", "styxnamed"),
            "cancel-dis-call": (),
            "cancel-dis-channel": (),
            "cancel-vfs-read": ("styxnodes",),
            "cancel-vfs-write": ("styxnodes",),
            "cancel-vfs-control": (),
            "cancel-dis-setup": (),
            "cancel-channel-setup": (),
            "cancel-cell-setup": ("styxvalue", "styxnamed"),
            "cancel-int-ref": ("styxvalue", "styxnamed", "styxmodref", "styxnodes"),
            "cancel-ref-port": ("styxmodref",),
            "asinc-vfs": ("styxnodes",),
            "asinc-chan": ("styxvalue", "styxnamed"),
            "private-channel": ("styxvalue", "styxnamed"),
            "named": ("styxvalue", "styxnamed"),
            "named-buffer": ("styxvalue", "styxnamed"),
            "reenter": (),
            "aggregate": ("styxvalue", "styxnamed", "styxmodref", "styxnodes", "styxfield"),
            "pick-record": ("styxvalue", "styxnamed", "styxmodref", "styxnodes", "styxfield"),
            "nested-record": ("styxvalue", "styxnamed", "styxmodref", "styxnodes", "styxfield"),
            "inline-record": ("styxvalue", "styxnamed", "styxmodref", "styxnodes", "styxfield"),
            "table-access": ("styxvalue", "styxnamed"),
            "named-field": ("styxvalue", "styxnamed", "styxmodref", "styxnodes", "styxfield"),
            "mixed": ("styxintref", "styxchannel"),
        }[name]
        for module in modules:
            compile_image(args, directory, args.source / "limbo" / (module + ".b"), module + ".dis")
        if name in ("publish", "nodes", "positioned"):
            compile_image(args, directory, tests / (name + "_handler.b"), name + "-handler.dis")
        if name == "named":
            (directory / "named-area").mkdir()
        client = compile_image(args, directory, tests / (name + "_pair.b"), name + ".dis")
        companions = {
            "aggregate": ("aggregate_grid.as", "aggregate_value.as", "aggregate_carrier.as", "aggregate_replay.as"),
            "pick-record": ("pick-record_single.as", "pick-record_rows.as"),
            "nested-record": ("nested-record_view.as",),
            "table-access": ("table-access_source.as", "table-access_returned.as"),
            "named": ("named_exchange.as", "named_ref_bindings.as", "named_members.as", "named_nested_members.as",
                      "named_path_refs.as", "named_typed_paths.as", "named_hybrid_view.as"),
            "execute": ("execute_apply.as", "execute_refuse.as"),
            "positioned": ("positioned_transfer.as",),
            "withdraw": ("withdraw_original.as", "withdraw_replacement.as"),
            "dirlive": ("dirlive_signal.as",),
            "rebind": ("rebind_signal.as",),
            "live-dis": ("live-dis_worker.as", "live-dis_refusal.as", "live-dis_direct.as",
                         "live-dis_reuse.as", "live-dis_closed.as", "live-dis_cancel.as"),
            "live-values": ("live-values_calls.as",),
            "reenter": ("reenter_callback.as",),
            "live-stage": ("live-stage_calls.as", "live-stage_mixed.as",
                           "live-stage_fields.as", "live-stage_owned.as",
                           "live-stage_relay.as", "live-stage_rows.as", "live-stage_churn.as",
                           "live-stage_field_checks.as"),
            "named-adt": ("named-adt_calls.as", "named-adt_graph.as", "named-adt_info.as", "limbo-types_calls.as"),
            "result-channels": ("result-channels_compose.as", "result-channels_buffered.as",
                                "result-channels_meeting.as", "result-channels_retired.as",
                                "result-channels_carrier.as", "result-channels_carrier_active.as",
                                "result-channels_liveport.as"),
            "cancel-dis-call": ("cancel-dis-call_worker.as",),
            "cancel-dis-channel": ("cancel-dis-channel_worker.as",),
            "cancel-vfs-read": ("cancel-vfs-read_worker.as",),
            "cancel-vfs-write": ("cancel-vfs-write_worker.as", "cancel-vfs-read_worker.as"),
            "cancel-vfs-control": ("cancel-vfs-control_worker.as",),
            "cancel-dis-setup": ("cancel-dis-setup_worker.as",),
            "cancel-channel-setup": ("cancel-channel-setup_worker.as",),
            "cancel-cell-setup": ("cancel-cell-setup_worker.as",),
            "cancel-int-ref": ("cancel-int-ref_worker.as",),
            "asinc-vfs": ("asinc-vfs_worker.as",),
            "asinc-chan": ("asinc-chan_worker.as",),
            "private-channel": ("private-channel_wait.as",),
        }.get(name, ())
        movie_source = "cancel-dis-setup" if name in ("cancel-channel-setup", "cancel-cell-setup", "cancel-int-ref") else name
        compile_movie(args, directory, tests / (movie_source + "_pair.as"), name,
                      tuple(tests / unit for unit in companions))
        exchange = {
            "cancel-vfs-control": gated_exchange,
            "cancel-dis-setup": partial(gated_exchange, gate_type=ModuleSetupGate),
            "cancel-channel-setup": partial(gated_exchange, gate_type=ChannelSetupGate),
            "cancel-cell-setup": partial(gated_exchange, gate_type=CellSetupGate),
            "cancel-int-ref": partial(gated_exchange, gate_type=IntRefGate),
            "cancel-ref-port": partial(gated_exchange, gate_type=RefPortGate, lane=0, requests_from_player=False),
        }.get(name, paired_exchange)
        exchange(
            directory,
            lambda connection: [args.player, *connection, mode],
            lambda connection: [args.runtime, *connection, "--at", "/peer",
                                *(("--live-dis-load",) if name in ("live-dis", "live-values", "live-stage", "named-adt", "named-field", "aggregate", "reenter", "cancel-dis-call",
                                                                  "cancel-dis-channel", "cancel-dis-setup",
                                                                  "cancel-channel-setup") else ()), "--",
                                "--native-spawn", mode, client.name],
            f"PASS native {name} RPC paired VMs",
            tcp=args.tcp, timeout=30 if name in (
                "live-dis", "live-stage", "named", "table-access", "nested-record", "inline-record"
            ) else 15,
        )
        if name == "asinc-vfs" and ((directory / "tools/result").read_bytes() != b"0" or
                                    (directory / "task-temp").exists()):
            raise RuntimeError("worker write used the old branch or left a directory behind")
        if name == "mixed" and (directory / "created/nested").exists():
            raise RuntimeError("the movie did not remove its temporary directory")
        for created in (("created/rpc-file", "rpc-root-file") if name == "mixed" else ()):
            if (directory / created).read_bytes() != fixture_bytes:
                raise RuntimeError("the movie did not create the expected VFS file")


if __name__ == "__main__":
    main()
