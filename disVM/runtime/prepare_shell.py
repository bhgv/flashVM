# Copyright (c) 2026 bhgv
"""Adapt Inferno sh for .bs launch. / Подготовить запуск .bs из Inferno sh."""
import argparse
from pathlib import Path


# EN: Insert one suffix dispatch in the upstream command search. Read source
# and write only the generated output. Reject changed anchors.
# RU: Добавить ветвь расширения в поиск команд. Читать исходник, писать
# сборочную копию. Отклонить расхождение границ upstream.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    text = args.source.read_text()
    for before, after in (
        ('include "sh.m";', 'include "sh.m";\ninclude "scriptcmd.m";'),
        ('\tprogname := (hd args).word;\n\tdisfile := 0;',
         '\tprogname := (hd args).word;\n\tscriptfile := limboscriptname(progname);\n\tdisfile := 0;'),
        ('\t\tnpath := path;', '''\t\tif (scriptfile) {
            (found, status) := scriptexternal(ctxt, path, list2stringlist(args), last);
            if (found) {
                return status;
            }
            err = status;
            pathlist = tl pathlist;
            continue;
        }
\t\tnpath := path;'''),
        ('\t\trunscript(ctxt, hd argv, stringlist2list(tl argv), 1);',
         '''\t\tif (limboscriptname(hd argv)) {
            status := ctxt.run(stringlist2list(argv), 1);
            if (status != nil) {
                raise "fail: " + status;
            }
        } else {
            runscript(ctxt, hd argv, stringlist2list(tl argv), 1);
        }'''),
    ):
        if text.count(before) != 1:
            raise ValueError(f"shell integration boundary changed: {before!r}")
        text = text.replace(before, after, 1)
    args.output.write_text(text + '\ninclude "shell-script.b";\n')


if __name__ == "__main__":
    main()
