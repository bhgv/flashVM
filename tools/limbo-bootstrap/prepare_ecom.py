"""Prepare a derived compiler source without changing the pinned Inferno snapshot."""

import argparse
from pathlib import Path


# Verify upstream preserves all 64 big-constant identity bits on ILP32/LP64.
# source is pristine ecom text; cells selects the explicit target ABI. Returns derived text.
# Missing source anchors are errors, so an upstream refresh cannot silently lose the fix.
def prepare(source, cells):
    identity = '".B.%.8lux.%.8lux"'
    if source.count(identity) != 1 or source.count("(uvlong)n->val & 0xffffffffUL") != 1:
        raise ValueError("upstream big-constant identity changed")
    result = source
    if cells == 8:
        duplicate = "\t\tcase IBY2WD:\n\t\t\top = IINDW;\n\t\t\tbreak;\n"
        if result.count(duplicate) != 1:
            raise ValueError("pinned native-cell array-index anchor changed")
        result = result.replace(duplicate, "")
        index = "\tcase Oindx:\n\t\tif(right->addable < Rcant){"
        capture = "\t\top = IINDX;\n\t\tswitch(left->ty->tof->size)"
        release = "\t\tgenrawop(src, op, left, nto, right);\n"
        if any(result.count(anchor) != 1 for anchor in (index, capture, release)):
            raise ValueError("pinned native-cell array source anchor changed")
        # eacom can already own tl while returning an indirect operand. The
        # loaded array needs its own slot until the element address is consumed.
        # eacom может занять tl и вернуть косвенный операнд. Загруженному
        # массиву нужен отдельный слот до использования адреса элемента.
        result = result.replace(index, "\tcase Oindx: {\n\t\tNode array;\n"
                                "\t\tarray.decl = nil;\n\t\tif(right->addable < Rcant){")
        result = result.replace(capture, "\t\tif(left->addable == Radr || left->addable == Rmadr){\n"
                                 "\t\t\ttalloc(&array, left->ty, nil);\n"
                                 "\t\t\tgenrawop(src, IMOVP, left, nil, &array);\n"
                                 "\t\t\tleft = &array;\n"
                                 "\t\t}\n" + capture)
        result = result.replace(release, release + "\t\ttfreelater(&array);\n")
        end = "\t\ttfree(&tto);\n\t\tbreak;\n\tcase Oind:\n"
        if result.count(end) != 1:
            raise ValueError("pinned native-cell array case boundary changed")
        result = result.replace(end, "\t\ttfree(&tto);\n\t\tbreak;\n\t}\n\tcase Oind:\n")
    return result


# CLI source/output name pristine input and a caller-owned build file; cells is 4 or 8.
# Returns normally after writing the derived file; invalid anchors fail the build visibly.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--cells", type=int, choices=(4, 8), default=4)
    args = parser.parse_args()
    result = prepare(args.source.read_text(), args.cells)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    content = result.encode()
    if not args.output.is_file() or args.output.read_bytes() != content:
        args.output.write_bytes(content)


if __name__ == "__main__":
    main()
