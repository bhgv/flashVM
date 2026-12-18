#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Verify the native compiler's ABC annotations on exported and member traits.
Проверить метаданные ABC у экспортируемых и внутренних членов нативной сборки.
"""
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from test_as3_inheritance import tags
from test_as3_project import run_worker


class ABC:
    """Walk the counted parts of ABC which precede method bodies.
    Обойти части ABC с заданной длиной, предшествующие телам методов.
    """

    def __init__(self, data):
        """Borrow frozen ABC bytes and start after the version.
        Заимствовать байты ABC и начать после версии.
        """
        self.data = data
        self.offset = 4
        self.strings = [""]
        self.names = [""]
        self.metadata = []

    def take(self, count):
        """Return the next count bytes, checking for a truncated block.
        Вернуть следующие count байтов с проверкой на обрезанный блок.
        """
        end = self.offset + count
        if end > len(self.data):
            raise RuntimeError("truncated ABC metadata fixture")
        value = self.data[self.offset:end]
        self.offset = end
        return value

    def uint(self):
        """Read an ABC variable-width integer.
        Прочитать целое переменной длины ABC.
        """
        result = 0
        for shift in range(0, 35, 7):
            value = self.take(1)[0]
            result |= (value & 127) << shift
            if value < 128:
                return result
        raise RuntimeError("invalid ABC integer")

    def integers(self, count):
        """Read count consecutive ABC integers.
        Прочитать count последовательных целых ABC.
        """
        return [self.uint() for _ in range(count)]

    def pools(self):
        """Read strings and local multiname components after the numeric pools.
        Прочитать строки и локальные части имён после числовых пулов.
        """
        for _ in range(2):
            self.integers(max(0, self.uint() - 1))
        self.take(8 * max(0, self.uint() - 1))
        self.strings += [self.take(self.uint()).decode("utf-8") for _ in range(1, self.uint())]
        for _ in range(1, self.uint()):
            self.take(1)
            self.uint()
        for _ in range(1, self.uint()):
            self.integers(self.uint())
        for _ in range(1, self.uint()):
            kind = self.take(1)[0]
            local = 0
            if kind in (7, 13):
                _, local = self.integers(2)
            elif kind in (9, 14):
                local, _ = self.integers(2)
            elif kind in (15, 16):
                local = self.uint()
            elif kind in (27, 28):
                self.uint()
            elif kind == 29:
                self.uint()
                self.integers(self.uint())
            elif kind not in (17, 18):
                raise RuntimeError(f"unknown ABC name kind {kind}")
            self.names.append(self.strings[local])

    def methods_and_metadata(self):
        """Skip method signatures and decode ordered metadata key-value pairs.
        Пропустить сигнатуры методов и прочитать упорядоченные пары метаданных.
        """
        for _ in range(self.uint()):
            count = self.uint()
            self.integers(count + 2)
            flags = self.take(1)[0]
            if flags & 8:
                for _ in range(self.uint()):
                    self.uint()
                    self.take(1)
            if flags & 128:
                self.integers(count)
        for _ in range(self.uint()):
            name, count = self.integers(2)
            keys = self.integers(count)
            values = self.integers(count)
            self.metadata.append((self.strings[name],
                                  tuple((self.strings[key], self.strings[value]) for key, value in zip(keys, values))))

    def traits(self):
        """Yield annotated trait names and the referenced metadata entries.
        Вернуть имена аннотированных членов и записи их метаданных.
        """
        for _ in range(self.uint()):
            name = self.names[self.uint()]
            flags = self.take(1)[0]
            kind = flags & 15
            if kind in (0, 6):
                self.integers(2)
                if self.uint():
                    self.take(1)
            elif kind in (1, 2, 3, 4, 5):
                self.integers(2)
            else:
                raise RuntimeError(f"unknown ABC trait kind {kind}")
            if flags & 64:
                yield name, tuple(self.metadata[index] for index in self.integers(self.uint()))

    def annotations(self):
        """Associate metadata with instance, class and script trait names.
        Связать метаданные с именами членов экземпляров, классов и скриптов.
        """
        self.pools()
        self.methods_and_metadata()
        classes = self.uint()
        for _ in range(classes):
            self.integers(2)
            if self.take(1)[0] & 8:
                self.uint()
            self.integers(self.uint())
            self.uint()
            yield from self.traits()
        for _ in range(classes):
            self.uint()
            yield from self.traits()
        for _ in range(self.uint()):
            self.uint()
            yield from self.traits()


def annotations(movie):
    """Return the annotations attached to traits across the movie's ABC blocks.
    Вернуть аннотации членов из всех блоков ABC фильма.
    """
    result = {}
    for kind, body in tags(movie):
        if kind == 82:
            data = body[body.index(0, 4) + 1:]
        elif kind == 72:
            data = body
        else:
            continue
        for name, metadata in ABC(data).annotations():
            if name in result:
                raise RuntimeError(f"duplicate metadata fixture trait {name}")
            result[name] = metadata
    return result


def verify_metadata(runtime, parent, mode, scalar, fixtures):
    """Build the annotated class and function, check their traits and play both films.
    Собрать класс и функцию с аннотациями, проверить члены и воспроизвести оба фильма.
    """
    def tag(*pairs):
        """Describe one expected DocTag and its exact ordered arguments.
        Описать ожидаемый DocTag с точным порядком аргументов.
        """
        return "DocTag", pairs

    expected = {
        "DefaultsDocument": (tag(("type", "library"), ("note", "two\nlines")), tag(("", "positional"))),
        "adjust": (tag(("role", "package")), tag(("role", "package-first"))),
        "first": (tag(("role", "slots")),),
        "second": (tag(("role", "slots")),),
        "value": (tag(("role", "getter")),),
        "plus": (tag(("role", "method")),),
    }
    with TemporaryDirectory(prefix="native-as3-metadata-", dir=parent) as work:
        folder = Path(work)
        for path in fixtures.iterdir():
            if path.suffix in (".as3", ".swlp"):
                shutil.copyfile(path, folder / path.name)
        for name in ("DefaultsDocument.as3", "Adjust.as3"):
            shutil.copyfile(fixtures / "metadata" / name, folder / name)
        compiled = run_worker(runtime, folder, mode)
        if compiled.returncode:
            raise RuntimeError(compiled.stdout + compiled.stderr)
        trace = fixtures / "metadata/trace.txt"
        films = [folder / name for name in ("Defaults.swf", "Defaults-debug.swf")]
        for film in films:
            actual = annotations(film)
            if actual != expected:
                raise RuntimeError(f"unexpected metadata in {film.name}: {actual!r}")
        subprocess.run((scalar, trace, films[0], trace, films[1]), check=True, timeout=30)
