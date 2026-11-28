# Copyright (c) 2026 bhgv
# EN: Insert a host-only metadata hook at the existing compiler output boundary.
# RU: Подключить метаданные в существующей точке вывода hosted-компилятора.
import argparse
from pathlib import Path


# EN: Prepare a build copy of the compiler source; fail on anchor drift.
# RU: Подготовить сборочную копию компилятора и проверить точку вставки.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--lexer", action="store_true")
    args = parser.parse_args()
    source = args.source.read_text()
    if args.lexer:
        edits = (
            ('#include "y.tab.h"\n', '#include "y.tab.h"\n#include "interface_source.h"\n'
             'static vlong interface_offset; /* Physical offset of the current token. */\n'
             'static int interface_inputs[MaxInclude]; /* Compiled declaration include frames. */\n'),
            ('\tineof = 0;\n\tbstack = 0;', '\tlimbo_interface_reset();\n\tinterface_inputs[0] = 0;\n\tineof = 0;\n\tbstack = 0;'),
            ('\tlinestack[bstack].line = lineno;', '\tif(interface_inputs[bstack]){\n'
             '\t\tyyerror("a compiled module declaration cannot include another file");\n'
             '\t\treturn;\n\t}\n\tlinestack[bstack].line = lineno;'),
            ('\tbins[bstack] = b;', '\tinterface_inputs[bstack] = b != nil && strlen(file->name) >= 4 &&\n'
             '\t\t!strcmp(file->name + strlen(file->name) - 4, ".dis");\n\tbins[bstack] = b;'),
            ('return Bopen(buf, OREAD);', 'return limbo_interface_include(buf);'),
            ('\tc = getrune(); /* ehg:', '\tinterface_offset = IBY2WD == 8 && !debug[\'L\'] ? Boffset(bin) : -1;\n'
             '\tc = getrune(); /* ehg:'),
            ('\tlasttok = t;\n', '\tif(t >= 0 && interface_offset >= 0){\n'
             '\t\tlimbo_interface_token(bin, t, interface_offset, Boffset(bin), &yylval.tok.src);\n\t}\n\tlasttok = t;\n'),
        )
    else:
        edits = (
            ('#include "limbo.h"\n', '#include "limbo.h"\n#include "styx_export.h"\n'),
            ('\t\tdispath();\n', '\t\tdispath();\n\t\tlimbo_styx_export(impdecl, ldts);\n'),
        )
    for anchor, replacement in edits:
        if source.count(anchor) != 1:
            parser.error("compiler metadata boundary changed: " + anchor)
        source = source.replace(anchor, replacement)
    args.output.write_text(source)


if __name__ == "__main__":
    main()
