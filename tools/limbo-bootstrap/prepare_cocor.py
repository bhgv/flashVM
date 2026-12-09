# Copyright (c) 2026 bhgv
# EN: Connect the retained semantic parser to Coco/R tokens in the build tree.
# RU: Подключить сохранённый семантический парсер к токенам Coco/R в дереве сборки.
import argparse
from pathlib import Path


# EN: Change one anchored boundary in the prepared upstream copy and reject source drift.
# RU: Изменить ровно одну границу в сборочной копии upstream и проверить исходник.
def prepare(source, edits):
    for anchor, replacement in edits:
        if source.count(anchor) != 1:
            raise ValueError(f"retained compiler integration anchor changed: {anchor!r}")
        source = source.replace(anchor, replacement)
    return source


# EN: Keep the established include search. Check bytes only after a path is selected.
# RU: Сохранить поиск include. Проверить байты после выбора конкретного файла.
def lexer(source):
    return prepare(source, (
        ('#include "interface_source.h"\n',
         '#include "interface_source.h"\n#include "cocor_input.h"\n'
         '#include "workspace_source.h"\n#include "script_source.h"\n'
         'static int cocor_pending_assign; /* Second half of a Coco/R <-= token. */\n'),
        ('return limbo_interface_include(buf);', 'return limbo_workspace_open(buf, 1);'),
        ('\tineof = 0;\n\tbstack = 0;', '\tineof = 0;\n\tcocor_pending_assign = 0;\n\tbstack = 0;'),
        ('\tinterface_inputs[bstack] =', '\tb = limbo_cocor_input(b, buf);\n\tinterface_inputs[bstack] ='),
        ('\nint\nyylex(void)\n', '\n#include "cocor_lex.inc"\n\nint\nyylex(void)\n'),
        ('\tt = lex();', '\tt = cocor_lex();'),
        ('\tfprint(2, "%L: %s\\n", line, buf);',
         '\tsave_workspace_error(line, buf);\n\tfprint(2, "%L: %s\\n", line, buf);'),
        ('\tfprint(2, "%L: %s\\n", n->src.start, buf);',
         '\tsave_workspace_error(n->src.start, buf);\n\tfprint(2, "%L: %s\\n", n->src.start, buf);'),
        ('\tif(lasttok != 0)\n\t\tfprint(2, "%L: near',
         '\tsave_workspace_error(curline(), buf);\n\tif(lasttok != 0)\n\t\tfprint(2, "%L: near'),
        ('%s:%d", file->name, fl.line', '%s:%d", limbo_script_path(file->name), fl.line'),
        ('\tif(file->act != nil)\n\t\ts = seprint',
         '\tif(file->act != nil && limbo_script_path(file->name) == file->name)\n\t\ts = seprint'),
    ))


# EN: Reuse the driver under an internal symbol and hand it a checked root input.
# RU: Использовать драйвер под внутренним именем и передать ему проверенный исходник.
def parser(source):
    return prepare(source, (
        ('#include "limbo.h"\n',
         '#include "limbo.h"\n#include "cocor_input.h"\n#include "compiler_output.h"\n'
         '#include "workspace_io.h"\n#include "workspace_source.h"\n'),
        ('\nmain(int argc, char *argv[])\n', '\nlimbo_retained_main(int argc, char *argv[])\n'),
        ('\tFPinit();', '''    if (argc > 1 && !strcmp(argv[1], LIMBO_WORKSPACE_FLAG)) {
        if (!limbo_workspace_enable()) {
            fprint(2, "could not initialize workspace input\\n");
            exits("workspace input");
        }
        argv[1] = argv[0];
        argv++;
        argc--;
    }
\tFPinit();'''),
        ('\trootincludes();', '''    if (!limbo_workspace_enabled()) {
        rootincludes();
    }'''),
        ('''\tcase '6':
\t\tif(strcmp(_args, "4") != 0 && strcmp(_args, "4m") != 0 && strcmp(_args, "4l") != 0)
\t\t\tusage();
\t\temitscalar64 = strcmp(_args, "4l") == 0 ? 3 : strcmp(_args, "4m") == 0 ? 2 : 1;
\t\t(void)ARGF();
\t\tbreak;''', "\tcase '6':\n\t\tusage();\n\t\tbreak;"),
        ('usage: limbo [-64] [-64m] [-64l]', 'usage: limbo_dis'),
        ('bins[0] = Bopen(in, OREAD);', '''bins[0] = limbo_workspace_open(in, 0);
    if (bins[0] != nil) {
        bins[0] = limbo_cocor_input(bins[0], in);
        if (bins[0] == nil) {
            fprint(2, "%s: %r\\n", in);
            toterrors++;
            return;
        }
    }'''),
        ('Bterm(bins[0]);', 'limbo_cocor_close(bins[0]);'),
        ('\tyyparse();', '\tyyparse();\n\tlimbo_cocor_finish();'),
        ('\tint doemit, haveout, havesym;',
         '\tint doemit, haveout, havesym;\n\tchar *destination = out;\n\tchar *symbols = dbg;'),
        ('bout = Bopen(out, OWRITE);', 'bout = limbo_output_stage(&out);\n\t\toutfile = out;'),
        ('bsym = Bopen(dbg, OWRITE);', 'bsym = limbo_output_stage(&dbg);\n\t\t\tsymfile = dbg;'),
        ('"can\'t write %s: %r\\n", out', '"can\'t write %s: %r\\n", destination'),
        ('"can\'t write %s: %r\\n", dbg', '"can\'t write %s: %r\\n", symbols'),
        ('\tbsym = nil;\n\ttoterrors += errors;', '''\tbsym = nil;
    if (!errors && havesym && !limbo_output_publish(dbg, symbols)) {
        errors++;
    }
    if (!errors && haveout && !limbo_output_publish(out, destination)) {
        errors++;
    }
\ttoterrors += errors;'''),
        ('\tif(errors && havesym)\n\t\tremove(dbg);',
         '''\tif(errors && havesym)
\t\tremove(dbg);
    if (haveout) {
        free(out);
    }
    if (havesym) {
        free(dbg);
    }
    outfile = nil;
    symfile = nil;'''),
    ))


# EN: Keep the virtual source path in workspace symbols, where the symbol file
# can be exported to a different directory than the document.
# RU: Сохранить виртуальный путь в символах рабочего пространства, поскольку
# файл символов можно экспортировать в другой каталог.
def symbols(source):
    return prepare(source, (
        ('#include "limbo.h"\n', '#include "limbo.h"\n#include "workspace_source.h"\n#include "script_source.h"\n'),
        ('\ti = 0;\n\tfor(s = sfiles;', '    if (limbo_script_initializer(name)) {\n'
         '        name = LIMBO_SCRIPT_AUTHORED;\n    }\n\ti = 0;\n\tfor(s = sfiles;'),
        ('filename(s->name));', '(limbo_workspace_enabled() || limbo_script_path(s->name) != s->name'
         ' ? limbo_script_path(s->name) : filename(s->name)));'),
    ))


# EN: Produce independent build copies for the integrated executable.
# RU: Подготовить отдельные сборочные копии для объединённого компилятора.
def main():
    options = argparse.ArgumentParser(description=__doc__)
    for name in ("lexer", "parser", "symbols", "output-lexer", "output-parser", "output-symbols"):
        options.add_argument("--" + name, type=Path, required=True)
    args = options.parse_args()
    args.output_lexer.write_text(lexer(args.lexer.read_text()))
    args.output_parser.write_text(parser(args.parser.read_text()))
    args.output_symbols.write_text(symbols(args.symbols.read_text()))


if __name__ == "__main__":
    main()
