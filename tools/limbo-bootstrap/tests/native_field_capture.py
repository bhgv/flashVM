# Copyright (c) 2026 bhgv
# EN: Check native field captures and refusal before bytecode emission.
# RU: Проверить захват нативных полей и отказ до выпуска байткода.
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


PREFIX = """implement Probe;
Probe: module { init: fn(); };
Counter: adt {
    count: int;
    label: string;
    total: big;
    Constant: con 5;
};
Choice: adt {
    pick {
    Amount =>
        count: int;
    Note =>
        text: string;
    }
};
"""  # Every fixture has a regular ADT and a tagged variant.

VALID = """
variant(owner: ref Choice)
{
    pick item := owner {
    Amount =>
        (original, access) := ref item.count;
        (accepted, answer) := access(original, 1, 21);
        if (!accepted || answer != 21 || item.count != 21)
            raise "tagged field capture";
    }
}

init()
{
    operation := ref Counter(3, "normal ADT reference", big 0);
    value := 17;
    saved := ref operation.count;
    (original, access) := saved;
    (accepted, result) := access(original, 1, value);
    if (!accepted || result != value || operation.count != value)
        raise "ordinary field capture";
    (textowner, textaccess) := ref operation.label;
    (validtext, text) := textaccess(textowner, 1, "updated");
    (bigowner, bigaccess) := ref operation.total;
    (validbig, total) := bigaccess(bigowner, 1, big 9223372036854775807);
    slots := array[] of {big 4, big 8};
    (slotowner, slotaccess) := ref slots[1];
    (validslot, newslot) := slotaccess(slotowner, 1, -total);
    if (!validtext || !validbig || !validslot || text != "updated" || newslot != -total)
        raise "typed field and array capture";
    pair := ref (2, "ordinary tuple ref");
    if (pair == nil)
        raise "tuple ref";
    variant(ref Choice.Amount(11));
}
"""  # Keeps both generated functions and ordinary ref forms in the image.

REFUSED = (
    ("by_value", 'owner := Counter(0, "", big 0); denied := ref owner.count;'),
    ("string_index", 'label := "a"; denied := ref label[0];'),
    ("constant", 'owner := ref Counter(0, "", big 0); denied := ref owner.Constant;'),
    ("scalar", "value := 1; denied := ref value;"),
)  # None of these expressions denotes a supported native scalar location.


# EN: Compile one isolated source and return its status, diagnostics and image path.
# RU: Собрать один изолированный исходник и вернуть код, диагностику и путь образа.
def compile_source(compiler, directory, name, body):
    source = directory / (name + ".b")
    image = directory / (name + ".dis")
    source.write_text(PREFIX + body, encoding="utf-8")
    result = subprocess.run(
        [compiler, "-g", "-o", image, source],
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=15,
    )
    return result, image


# EN: Require a usable image for legal captures and diagnostics for all refusals.
# RU: Потребовать образ для корректного захвата и диагностику для всех отказов.
def main():
    compiler = Path(sys.argv[1]).resolve()
    with TemporaryDirectory(prefix="limbo-native-field-") as temporary:
        directory = Path(temporary)
        result, image = compile_source(compiler, directory, "legal", VALID)
        if result.returncode or not image.is_file() or image.stat().st_size == 0:
            raise RuntimeError(result.stdout)
        for name, body in REFUSED:
            result, image = compile_source(compiler, directory, name, "init() { " + body + " }\n")
            if result.returncode != 1 or image.exists() or "cannot make a ref" not in result.stdout:
                raise RuntimeError(name + ": " + result.stdout)


if __name__ == "__main__":
    main()
