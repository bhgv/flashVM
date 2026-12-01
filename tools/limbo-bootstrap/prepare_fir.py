# Copyright (c) 2026 bhgv
# EN: Replace the retained NC64 writer with a FIR/linker boundary in generated sources.
# RU: Подключить FIR и линкер вместо записи NC64 в генерируемых исходниках.
import argparse
import re
from pathlib import Path

from prepare_cocor import prepare


# EN: Redirect the selected body's streaming output to the owned FIR unit.
# RU: Направить вывод скомпилированного тела в FIR.
def module_writer(source):
    return prepare(source, (
        ('#include "styx_export.h"\n', '#include "styx_export.h"\n#include "fir_dis.h"\n'),
        ('\t\tdiscon(XMAGIC);', '\t\tlimbo_fir_begin(ninst);\n\t\tdiscon(XMAGIC);'),
        ('\t\tlimbo_styx_export(impdecl, ldts);',
         '\t\tlimbo_styx_export(impdecl, ldts);\n\t\tlimbo_fir_link();'),
    ))


# EN: Replace checked function bodies while leaving surrounding upstream routines intact.
# RU: Заменить проверенные тела функций, сохранив окружающие функции upstream.
def replace_body(source, head, body):
    if source.count(head + "\n{\n") != 1:
        raise ValueError(f"retained Dis writer lacks {head}")
    begin = source.index(head + "\n{\n") + len(head) + 3
    end = source.index("\n}\n", begin)
    return source[:begin] + body + source[end:]


# EN: Retain initializer/layout lowering and convert every code PC to a link-time reference.
# RU: Сохранить обработку раскладок и инициализаторов и передать все PC линкеру.
def image_writer(source):
    source = prepare(source, (
        ('#include "dis-operand.h"\n', '#include "fir_dis.h"\n'),
        ('discon(m->pc->pc);', 'limbo_fir_reference(m->pc->pc, 0);'),
        ('discon(e->pc->pc);', 'limbo_fir_reference(e->pc->pc, 0);'),
        ('discon(getpc(e->p1));', 'limbo_fir_reference(getpc(e->p1), 0);'),
        ('discon(getpc(e->p2));', 'limbo_fir_reference(getpc(e->p2), 0);'),
        ('discon(lab->inst->pc);', 'limbo_fir_reference(lab->inst->pc, 0);'),
        ('discon(c->iwild->pc);', 'limbo_fir_reference(c->iwild->pc, 0);'),
        ('disint(offset, c->labs[i].inst->pc);', 'dispcdata(offset, c->labs[i].inst->pc);'),
        ('disint(offset, c->iwild->pc);', 'dispcdata(offset, c->iwild->pc);'),
        ('/* Serialize typed initializers',
         '''/* Lower one jump-table field at its original module-data offset. */
static void
dispcdata(long offset, long label)
{
    disflush(-1, -1, 0);
    disdata(DEFW, 1);
    discon(offset);
    limbo_fir_reference(label, 1);
}

/* Serialize typed initializers'''),
    ))
    for address in ('lab->inst->pc', 'c->iwild ? c->iwild->pc : -1'):
        before = f'disint(offset, {address});'
        if source.count(before) != 3:
            raise ValueError(f"retained jump-table lowering changed for {address}")
        source = source.replace(before, before.replace('disint', 'dispcdata'))
    source = replace_body(source, 'discon(long val)', '\tlimbo_fir_operand(val);')
    source = replace_body(source, 'disword(long w)', '\tlimbo_fir_word(w);')
    # The linker owns address-mode encoding. Names and immutable layout bytes
    # use the existing initializers while all branch addresses stay symbolic.
    source = source[:source.index('static int dismode[Aend]')]
    source = source.replace('Bputc(bout,', 'limbo_fir_byte(bout,').replace('Bwrite(bout,', 'limbo_fir_write(bout,')
    source = source.replace('Bprint(bout, ".mp");', 'limbo_fir_name(".mp");')
    source = source.replace('Bprint(bout, "%s.", m->dot->sym->name);',
                            """{
            limbo_fir_name(m->dot->sym->name);
            limbo_fir_byte(bout, '.');
        }""")
    source = re.sub(r'Bprint\(bout, "%s", ([^;]+)\);', r'limbo_fir_name(\1);', source)
    if re.search(r'\bB(?:print|write|putc)\(', source):
        raise ValueError("direct output remains in the prepared NC64 writer")
    source = source.replace('\tvlong fileoff;\n', '').replace('\tfileoff = Boffset(bout);\n', '')
    source = re.sub(r"\n\tif\(debug\['s'\]\)\n\t\tprint\([^\n]+\);", '', source)
    return source.rstrip() + '''

void
disinst(Inst *instructions)
{
    limbo_fir_instructions(instructions);
}
'''


# EN: Write separately adapted copies for the normal compiler target.
# RU: Записать адаптированные копии для штатной цели компилятора.
def main():
    options = argparse.ArgumentParser(description=__doc__)
    for name in ("module", "image", "output-module", "output-image"):
        options.add_argument("--" + name, type=Path, required=True)
    args = options.parse_args()
    args.output_module.write_text(module_writer(args.module.read_text()))
    args.output_image.write_text(image_writer(args.image.read_text()))


if __name__ == "__main__":
    main()
