# Copyright (c) 2026 bhgv
# EN: Install hosted Styxnamed selectors and script entry handling in derived typechecking source.
# RU: Подключить селекторы Styxnamed и обработку входа скрипта в сборочной копии проверки типов.
import argparse
from pathlib import Path


# EN: Inject one Unicode text replacement at anchor. A changed upstream layout fails the build.
# RU: Вставить одно текстовое изменение на месте anchor. Изменение upstream останавливает сборку.
def replace_once(source, anchor, replacement):
    if source.count(anchor) != 1:
        raise ValueError("pinned Limbo typecheck anchor changed: " + anchor)
    return source.replace(anchor, replacement, 1)


# EN: Derive source with narrow hooks for script initialization and checked selectors.
# RU: Получить сборочный исходник с обработкой инициализаторов скрипта и селекторов.
def prepare(source):
    start = source.index("\nOk\necheck(Node")
    before, expression = source[:start], source[start:]
    before = replace_once(before, '#include "y.tab.h"\n',
                          '#include "y.tab.h"\n'
                          '#ifdef LIMBO_FIR_LINKER\n#include "script_initializer.inc"\n#endif\n')
    before = replace_once(before, "\t\tcase Ovardecli:\n\t\t\tvardecled(left);",
                          "\t\tcase Ovardecli:\n"
                          "#ifdef LIMBO_FIR_LINKER\n"
                          "\t\t\tif (script_initializer(n)) {\n\t\t\t\treturn top;\n\t\t\t}\n"
                          "#endif\n"
                          "\t\t\tvardecled(left);")
    changes = (
        (
            "kidsok = echeck(right, 0, isglobal, nil);\n\t\tt = left->ty;\n\t\tusedty(t);",
            "right = n->right;\n"
            "\t\tkidsok = echeck(right, 0, isglobal, nil);\n"
            "\t\tif(kidsok.allok)\n\t\t\tkidsok = styxmessageargs(n);\n"
            "\t\tright = n->right;\n"
            "\t\tif(kidsok.allok)\n\t\t\tkidsok = styxrecordargs(n, isglobal);\n"
            "\t\tt = left->ty;\n\t\tusedty(t);",
        ),
        (
            "case Odot:\n\t\tt = left->ty;",
            "case Odot:\n\t\tif(styxcarrierselector(n, par))\n"
            "\t\t\treturn styxcarriercallee(n, par, isglobal);\n\t\tt = left->ty;",
        ),
        ("int max, nocheck;", "int max, nocheck, selectorleft;"),
        (
            "left = n->left;\n\tright = n->right;\n\n\tnocheck = 0;",
            "left = n->left;\n\tright = n->right;\n"
            "\tselectorleft = n->op == Oas && (left->op == Odot || left->op == Oindex);\n\n\tnocheck = 0;",
        ),
        (
            "case Oas:\n\t\tt = right->ty;",
            "case Oas:\n\t\tif(selectorleft && styxselector(left))\n"
            "\t\t\treturn styxstore(n, left, right);\n"
            "\t\tkidsok = styxassignread(&n->right, left->ty);\n"
            "\t\tif(!kidsok.allok)\n\t\t\treturn kidsok;\n"
            "\t\tright = n->right;\n\t\tt = right->ty;",
        ),
        (
            "case Oref:\n\t\tt = left->ty;",
            "case Oref:\n\t\tif(styxtable(left->ty) && !valistype(left))\n"
            "\t\t\treturn styxcall(n, left, \"capture\", nil);\n"
            "\t\tif(!isglobal){\n"
            "\t\t\tStyxRecordPath path = {0};\n"
            "\t\t\tNode *index = styxinlineselection(left, &path);\n"
            "\t\t\tif(index != nil)\n"
            "\t\t\t\treturn styxinlinecapture(n, index, &path);\n"
            "\t\t}\n"
            "\t\tif(!isglobal && styxfieldoperand(left))\n"
            "\t\t\treturn styxfieldcapture(n, left);\n\t\tt = left->ty;",
        ),
        (
            "tt = left->ty;\n\t\tif(tcompat(t, tt, 0)){",
            "tt = left->ty;\n\t\tif(styxtable(tt) && styxcast(t))\n"
            "\t\t\treturn styxcall(n, left, styxcast(t), nil);\n\t\tif(tcompat(t, tt, 0)){",
        ),
        (
            "if(id == nil){\n\t\t\tnerror(n, \"%V is not a member of %Q\", right, left);",
            "if(id == nil && styxtable(left->ty) && !valistype(left)){\n"
            "\t\t\tchar *name = right->decl->sym->name;\n"
            "\t\t\tint length = strlen(name);\n"
            "\t\t\tchar *bytes = allocmem(length + 1);\n"
            "\t\t\tmemcpy(bytes, name, length + 1);\n"
            "\t\t\tNode *key = mksconst(&right->src, enterstring(bytes, length));\n"
            "\t\t\treturn styxcall(n, left, \"selectname\", key);\n\t\t}\n\t\t"
            "if(id == nil){\n\t\t\tnerror(n, \"%V is not a member of %Q\", right, left);",
        ),
        (
            "kidsok = echeck(right, 0, isglobal, n);\n\t\tif(t->kind != Tarray && t != tstring){",
            "kidsok = echeck(right, 0, isglobal, n);\n\t\tif(styxtable(t)){\n"
            "\t\t\tif(!kidsok.allok)\n\t\t\t\treturn kidsok;\n"
            "\t\t\treturn styxcall(n, left, right->ty == tstring ? \"selectname\" : right->ty == tbig ? \"selectbig\" : \"selectindex\", right);\n"
            "\t\t}\n"
            "\t\tif(styxrecordview(t)){\n"
            "\t\t\tif(!kidsok.allok)\n\t\t\t\treturn kidsok;\n"
            "\t\t\treturn styxcall(n, left, \"at\", right);\n"
            "\t\t}\n\t\tif(t->kind != Tarray && t != tstring){",
        ),
    )
    for anchor, replacement in changes:
        # The two member-not-found branches are identical in the upstream source.
        if anchor.startswith("if(id == nil){"):
            dot = expression.index("\n\tcase Odot:\n")
            mdot = expression.index("\n\tcase Omdot:\n", dot)
            expression = (expression[:dot] + replace_once(expression[dot:mdot], anchor, replacement)
                          + expression[mdot:])
        else:
            expression = replace_once(expression, anchor, replacement)
    return before + '\n#include "styx_table_check.inc"\n#include "styx_field_check.inc"\n#include "styx_record_check.inc"\n#include "styx_carrier_check.inc"\n' + expression


# EN: Read pristine compiler source and write only a derived build artifact.
# RU: Прочитать исходник компилятора и записать только производный файл сборки.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.write_text(prepare(args.source.read_text()))


if __name__ == "__main__":
    main()
