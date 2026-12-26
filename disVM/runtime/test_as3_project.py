# Copyright (c) 2026 bhgv
# EN: Check the real Dis IDE build worker and its exact AS3 source index.
# RU: Проверить штатный worker сборки Dis IDE и точный индекс исходников AS3.
from pathlib import Path
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib

from test_as3_inheritance import tags


# EN: Keep the native ABC and extend the fixture with a second, labeled frame.
# RU: Сохранить нативный ABC и добавить в тест второй кадр с меткой.
def labeled_frame(source, output):
    movie = source.read_bytes()
    body = bytearray(zlib.decompress(movie[8:]))
    count = (5 + 4 * (body[0] >> 3) + 7) // 8 + 2
    if body[count:count + 2] != b"\x01\x00" or body[-4:] != b"\x40\x00\x00\x00":
        raise RuntimeError("expected native single-frame SWF 9")
    body[count] = 2
    label = b"second\0"
    body[-2:] = struct.pack("<H", (43 << 6) | len(label)) + label + b"\x40\x00\x00\x00"
    output.write_bytes(b"FWS\x09" + struct.pack("<I", 8 + len(body)) + body)


# EN: Run the actual workspace build worker with only the supplied snapshots.
# RU: Запустить сборщик рабочей области с переданными снимками.
def run_worker(runtime, directory, mode):
    command = [str(runtime), "--native-spawn", mode, str(runtime.parent / "as3-project.dis")]
    return subprocess.run(command, cwd=directory, text=True, capture_output=True, timeout=60,
                          env=dict(os.environ, TMPDIR=str(directory / "unavailable")))


# EN: Rebuild with the same source paths while preserving the original exported artifacts.
# RU: Повторить сборку с прежними путями, сохранив первоначально экспортированные файлы.
def check_repeat(runtime, directory, mode, inputs):
    names = ("Library.swf", "Library-debug.swf", "Library-labeled.swf", "Library-debug.sources")
    generated = set(directory.iterdir()) - inputs
    with tempfile.TemporaryDirectory(prefix="native-as3-saved-exports-", dir=directory.parent) as saved:
        backup = Path(saved)
        try:
            for path in generated:
                path.rename(backup / path.name)
            repeated = run_worker(runtime, directory, mode)
            if repeated.returncode:
                raise RuntimeError(repeated.stdout + repeated.stderr)
            for name in names:
                if (directory / name).read_bytes() != (backup / name).read_bytes():
                    raise RuntimeError(f"repeated SWC project build changed {name}")
        finally:
            for path in backup.iterdir():
                path.replace(directory / path.name)


# EN: Require precise diagnostics for invalid signatures, visibility, defaults and class access.
# RU: Проверить точную диагностику неверных сигнатур, видимости, умолчаний и доступа к классам.
def check_rejections(runtime, directory, mode):
    unrelated_document = """package outsider
{
    import demo.Payload;
    public class DefaultsDocument extends flash.display.MovieClip
    {
        public function DefaultsDocument()
        {
            super();
            trace(Payload.reading);
        }
    }
}
"""  # EN/RU: Keep the real linked providers / сохранить реальные связанные исходники.
    cases = (
        ("Document.as3", "trace(this.reading);", "use namespace metric; trace(this.points);",
         "ambiguous AS3 member in open namespaces: points", "Document-debug.swf"),
        ("DefaultsDocument.as3", "observe(detail);", "trace(observe(detail));",
         "AS3 package result does not match FIR operand: demo.observe", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "typeof this.typeOperand()", "typeof " * 65 + "this.typeOperand()",
         "block/group/unary nesting limit exceeded", "Defaults-debug.swf"),
        ("Adjust.as3", "right:uint = 0x10", "right:uint = 0x100000000",
         "AS3 default Number is outside the declared integer type", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "up:Number = Number.POSITIVE_INFINITY", "up:int = Number.POSITIVE_INFINITY",
         "AS3 default Number is outside the declared integer type", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "high:int = int.MAX_VALUE", "high:int = int.UNKNOWN_CONSTANT",
         "AS3 default parameter requires a literal constant", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "total:int = 7 * 3 + 2", "total:int = 7 * true + 2",
         "AS3 default arithmetic requires numeric constants", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "opened:String = Event.OPEN", "opened:Number = Event.OPEN",
         "AS3 default literal does not match the declared type", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "opened:String = Event.OPEN", "opened:String = ProgressEvent.OPEN",
         "AS3 default parameter requires a literal constant", "Defaults-debug.swf"),
        ("Adjust.as3", "...extra", "...extra, tail:Number",
         "AS3 rest parameter must be last", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "function get retained():Payload", "function get retained(...extra):Payload",
         "AS3 accessor cannot have a rest parameter", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "var first:Payload", "var first:MissingPayload",
         "missing AS3 class type: demo.MissingPayload", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "new Payload(17)", "new IValue(17)",
         "cannot construct AS3 interface: demo.payload.IValue", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "new Payload(17)", "new DefaultsDocument(17, true, 18)",
         "wrong argument count for AS3 constructor: demo.DefaultsDocument", "Defaults-debug.swf"),
        ("IValue.as3", "collect(...members):Array", "collect(members:Array):Array",
         "incompatible AS3 interface method collect", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "function restSize(...items):uint", "function restSize(items:Array):uint",
         "invalid AS3 override: restSize", "Defaults-debug.swf"),
        ("Payload.as3", "keep(item:Payload = null):Payload", "keep(item:Object = null):Object",
         "incompatible AS3 interface method keep", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "Payload.rate = 11;", "Payload.Floor = 11;",
         "cannot assign AS3 const field: Floor", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "trace(Payload.Floor);", "trace(Payload.stored);",
         "missing or inaccessible AS3 static member: stored", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", None, unrelated_document,
         "missing or inaccessible AS3 static member: reading", "Defaults-debug.swf"),
        ("Transfer.as3", "Payload.reading = Payload.reading;", "Payload.stored = Payload.stored;",
         "missing or inaccessible AS3 static member: stored", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "trace(Payload.amplify(3));", "trace(Payload.amplify(3, 5));",
         "wrong argument count for AS3 static method: amplify", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "Payload.reset();", "trace(Payload.reset());",
         "AS3 static method has no result: reset", "Defaults-debug.swf"),
        ("Payload.as3", "return Payload.stored;", "return this.reading;",
         "this requires an AS3 instance method", "Defaults-debug.swf"),
        ("Payload.as3", "public function keep", "public static function keep",
         "incompatible AS3 interface method keep", "Defaults-debug.swf"),
        ("Payload.as3", "public static const Boot:uint = Payload.later + Payload.reading + Payload.amplify();",
         "public static const Boot:uint;", "AS3 const field requires an initializer", "Defaults-debug.swf"),
        ("Payload.as3", "Payload.later + Payload.reading + Payload.amplify()",
         "Payload.later + this.value", "this requires an AS3 instance method", "Defaults-debug.swf"),
        ("Payload.as3", "Payload.later + Payload.reading + Payload.amplify()",
         "Payload.amplify(1, 2)", "wrong argument count for AS3 static method: amplify", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "fromCall + weight + forward",
         "unknownField + weight + forward", "missing AS3 document member: unknownField", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "fromCall + weight + forward",
         "this.fromCall + weight + forward", "use an unqualified instance member", "Defaults-debug.swf"),
        ("DefaultsDocument.as3", "trace(Payload.Floor);", "trace(IValue.read());",
         "AS3 static receiver must be a class: read", "Defaults-debug.swf"),
        ("OptionalBase.as3", 'case "2":', "default:",
         "duplicate default clause in AS3 switch", "Defaults-debug.swf"),
        ("OptionalBase.as3", 'trace("unexpected coercion");\n                    break;',
         'trace("unexpected coercion");\n                    continue;',
         "continue requires an enclosing loop", "Defaults-debug.swf"),
        ("OptionalBase.as3", 'trace("normal cleanup");\n            }\n            finally\n            {',
         'trace("normal cleanup");', "try requires catch or finally", "Defaults-debug.swf"),
        ("OptionalBase.as3", 'throw "checked failure";', 'throw\n"checked failure";',
         "line terminator after throw", "Defaults-debug.swf"),
    )
    for filename, original, replacement, diagnostic, artifact in cases:
        with tempfile.TemporaryDirectory(prefix="native-as3-rejected-", dir=directory) as work:
            folder = Path(work)
            for path in directory.iterdir():
                if path.suffix in (".as3", ".swlp"):
                    shutil.copyfile(path, folder / path.name)
            source = folder / filename
            text = replacement
            if original is not None:
                text = source.read_text(encoding="utf-8")
                if original not in text:
                    raise RuntimeError(f"missing rejection case in {filename}")
                text = text.replace(original, replacement, 1)
            source.write_text(text, encoding="utf-8")
            result = run_worker(runtime, folder, mode)
            if result.returncode == 0 or diagnostic not in result.stderr or (folder / artifact).exists():
                raise RuntimeError(result.stdout + result.stderr)


# EN: Require an exact ordered list of selected UTF-8 paths, with no source
# bytes, unrelated buffers or binary libraries in the ordinary SWF index.
# RU: Сверить точный порядок выбранных путей UTF-8. В индексе обычного SWF
# не должно быть исходного текста, посторонних буферов и двоичных библиотек.
def check_selected_paths(index, paths):
    expected = b"PATHS1\n" + b"".join(path.encode("utf-8").hex().encode("ascii") + b"\n" for path in paths)
    if index.read_bytes() != expected:
        raise RuntimeError(f"Incorrect selected source paths in {index.name}")


# EN: Build borrowed fixtures in an owned temporary directory or the caller's
# empty output directory. Return only after verifying the exported images/map.
# RU: Собрать исходники во временном каталоге либо в пустом каталоге владельца.
# Завершиться после проверки экспортированных образов и карты.
def check(runtime, sources, mode, directory, swc=None, cell_library=None):
    names = ("Main.as3", "Quote.as3", "UnitPrice.as3")
    paths = ("/project/Main.as3", "/project/shop/Quote.as3", "/project/measures/UnitPrice.as3")
    defaults = ("DefaultsDocument.as3", "OptionalBase.as3", "Adjust.as3", "Observe.as3",
                "Transfer.as3", "Payload.as3", "IValue.as3")
    for name in (*names, *defaults, "Document.as3", "FrameArrival.as3", "StatefulDocument.as3", "StatefulDocument.swlp", "BoundButton.as3"):
        shutil.copyfile(sources / name, directory / name)
    if swc is not None:
        shutil.copyfile(swc, directory / "StatefulLibrary.swc")
        shutil.copyfile(sources / "swc/SwcQuote.as3", directory / "SwcQuote.as3")
    if cell_library is not None:
        shutil.copyfile(cell_library, directory / "StaticCell.swc")
        shutil.copyfile(sources / "swc/NativeCells.as3", directory / "NativeCells.as3")
    inputs = set(directory.iterdir())
    manifest = directory / "Project-debug.sources"
    result = run_worker(runtime, directory, mode)
    if result.returncode or "PASS native AS3 project worker" not in result.stdout:
        raise RuntimeError(result.stdout + result.stderr)
    if swc is not None:
        check_repeat(runtime, directory, mode, inputs)
    check_selected_paths(directory / "Project.paths", paths)
    check_selected_paths(directory / "Document.paths",
                         ("/project/Document-release.as3", *paths[1:], "/project/demo/FrameArrival.as3"))
    check_selected_paths(directory / "StatefulDocument.paths", ("/project/StatefulRelease.as3", *paths[1:]))
    if swc is not None:
        check_selected_paths(directory / "Library.paths", ("/project/LibraryRelease.as3", paths[1]))
    for index, files, origins in (
            (manifest, names, paths),
            (directory / "Defaults-debug.sources", defaults,
             ("/project/DefaultsDocument.as3", "/project/demo/OptionalBase.as3", "/project/demo/Adjust.as3",
              "/project/demo/Observe.as3", "/project/demo/Transfer.as3", "/project/demo/Payload.as3",
              "/project/demo/payload/IValue.as3")),
            (directory / "Document-debug.sources", ("Document.as3", *names[1:], "FrameArrival.as3"),
             ("/project/Document.as3", *paths[1:], "/project/demo/FrameArrival.as3")),
            (directory / "StatefulDocument-debug.sources", ("StatefulDocument.as3", *names[1:]),
             ("/project/StatefulDocument.as3", *paths[1:]))):
        expected = ["ABC1"] + [
            path.encode().hex() + " " + (sources / name).read_bytes().hex()
            for name, path in zip(files, origins)
        ]
        if index.read_text(encoding="ascii").splitlines() != expected:
            raise RuntimeError(f"native AS3 project lost source identity or bytes in {index.name}")
    for image in ("Project.swf", "Project-debug.swf", "Document.swf", "Document-debug.swf", "DefaultSprite.swf",
                  "StatefulDocument.swf", "StatefulDocument-debug.swf", "StatefulDocument-labeled.swf",
                  "Defaults.swf", "Defaults-debug.swf", "BoundButton.swf", "BoundButton-debug.swf"):
        if (directory / image).read_bytes()[:4] != b"CWS\x09":
            raise RuntimeError("native build did not emit a complete SWF 9")
    labeled_frame(directory / "Document.swf", directory / "Document-labeled.swf")
    for button in ("BoundButton", "BoundButton-debug"):
        button_blocks = [payload for code, payload in tags(directory / (button + ".swf")) if code == 82]
        if len(button_blocks) != 1:
            raise RuntimeError("native button class must emit exactly one DoABC block")
        (directory / (button + ".doabc")).write_bytes(button_blocks[0])
    if swc is not None:
        if "PASS native AS3 SWC project" not in result.stdout:
            raise RuntimeError("SWC worker acceptance did not run")
        mapping = (directory / "Library-debug.sources").read_text(encoding="ascii").splitlines()
        if len(mapping) != 3 or mapping[0] != "ABC1":
            raise RuntimeError("SWC bytes or extra sources entered the editor's source index")
        source, body = mapping[1].split()
        if not bytes.fromhex(source).endswith(b"/StatefulLibrary.as3") or \
                bytes.fromhex(body) != (sources / "StatefulDocument.as3").read_bytes() or \
                mapping[2] != paths[1].encode().hex() + " " + (sources / "swc/SwcQuote.as3").read_bytes().hex():
            raise RuntimeError("SWC project lost an authored source snapshot")
        for image in ("Library.swf", "Library-debug.swf", "Library-labeled.swf"):
            if (directory / image).read_bytes()[:4] != b"CWS\x09":
                raise RuntimeError("SWC project did not emit SWF 9")
    if cell_library is not None and (directory / "Cells.swf").read_bytes()[:4] != b"CWS\x09":
        raise RuntimeError("SWC live-cell project did not emit SWF 9")
    print(result.stdout.strip())


# EN: Accept paths to a built runtime and authored source files plus a dispatch mode.
# RU: Принять пути к runtime и исходникам и режим исполнения.
def main():
    runtime, sources = (Path(arg).resolve() for arg in sys.argv[1:3])
    mode = sys.argv[3]
    if len(sys.argv) >= 5:
        directory = Path(sys.argv[4]).resolve()
        directory.mkdir()
        swc = Path(sys.argv[5]).resolve() if len(sys.argv) >= 6 else None
        cells = Path(sys.argv[6]).resolve() if len(sys.argv) == 7 else None
        check(runtime, sources, mode, directory, swc, cells)
    else:
        with tempfile.TemporaryDirectory(prefix="native-as3-project-") as work:
            check(runtime, sources, mode, Path(work))


if __name__ == "__main__":
    main()
