# Copyright (c) 2026 bhgv
# EN: Reproduce the next PBJ matrix math source candidate from verified master.
# RU: Воспроизвести следующий кандидат матричной математики PBJ из проверенного master.
from pathlib import Path
import shutil
import sys


def replace(path, before, after):
    """EN: Require one exact anchor in path; RU: требовать один точный якорь path."""
    file = Path(path)
    text = file.read_text(encoding="utf-8")
    if text.count(before) != 1:
        raise ValueError(f"{path}: expected one anchor: {before[:80]}")
    file.write_text(text.replace(before, after, 1), encoding="utf-8")


def main():
    """EN: Copy new files and amend explicit indexes.
    RU: Скопировать новые файлы и изменить явные указатели.
    """
    source = Path(sys.argv[1])
    for file in sorted(source.rglob("*")):
        if file.is_file():
            dest = file.relative_to(source)
            if dest.exists():
                raise ValueError(f"unexpected existing new source {dest}")
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(file, dest)
    # EN: Replace files only from the pinned candidate base.
    # RU: Заменить файлы только из закреплённой основы кандидата.
    for file in sorted((source.parent / "edits").rglob("*")):
        if file.is_file():
            dest = file.relative_to(source.parent / "edits")
            if not dest.is_file():
                raise ValueError(f"missing existing source {dest}")
            shutil.copyfile(file, dest)
    replace("flashVM/VERSION.txt", "0.2596\n", "0.2597\n")
    for prefix in ("", "flashVM/"):
        for suffix in ("", ".ru"):
            path = prefix + "README" + suffix + ".md"
            replace(path, "**0.2596**", "**0.2597**")
            link = "flashVM/examples/actionscript/" if prefix == "" else "examples/actionscript/"
            old = "swf10_shader_vector_math/README" + suffix + ".md)"
            new = "Матричная математика PBJ" if suffix else "PBJ matrix math"
            replace(path, old, old + " · [" + new + "](" + link + "swf10_shader_matrix/README" + suffix + ".md)")
    catalog = "flashVM/examples/README.md"
    anchor = "    - [swf10_shader_texture](#example-actionscript-swf10_shader_texture)"
    replace(catalog, anchor, "    - [swf10_shader_matrix](#example-actionscript-swf10_shader_matrix) — <small><em>Матричная математика PBJ / PBJ matrix math</em></small>\n" + anchor)
    anchor = '<a id="example-actionscript-swf10_shader_texture"></a>'
    replace(catalog, anchor, """<a id="example-actionscript-swf10_shader_matrix"></a>
#### swf10_shader_matrix

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_matrix/README.md) / [RU](actionscript/swf10_shader_matrix/README.ru.md).

Вычисляет матричные произведения PBJ через ShaderJob. Computes PBJ matrix products through ShaderJob.

[ShaderMatrixMovie.as](actionscript/swf10_shader_matrix/ShaderMatrixMovie.as) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [swf10_shader_texture — actionscript/swf10_shader_texture](#example-actionscript-swf10_shader_texture)"
    replace(catalog, anchor, "- [swf10_shader_matrix — actionscript/swf10_shader_matrix](#example-actionscript-swf10_shader_matrix)\n" + anchor)
    anchor = "    - [pbj_records](#example-embedding-pbj_records)"
    replace(catalog, anchor, "    - [pbj_matrix](#example-embedding-pbj_matrix) — <small><em>C90: матричная математика PBJ / PBJ matrix math</em></small>\n" + anchor)
    anchor = '<a id="example-embedding-pbj_records"></a>'
    replace(catalog, anchor, """<a id="example-embedding-pbj_matrix"></a>
#### pbj_matrix

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_matrix/README.md) / [RU](embedding/pbj_matrix/README.ru.md).

Вычисляет произведение матрицы на вектор PBJ. Evaluates a PBJ matrix-vector product.

[main.c](embedding/pbj_matrix/main.c) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [pbj_records — embedding/pbj_records](#example-embedding-pbj_records)"
    replace(catalog, anchor, "- [pbj_matrix — embedding/pbj_matrix](#example-embedding-pbj_matrix)\n" + anchor)

    en = """## 0.2597 — R08 · Finite PBJ matrix inputs and multiplication

The [C90 PBJ float plan](PBJ_FLOAT_PLAN.md) admits matrix2x2/3x3/4x4 inputs, packed column-major, and matrix MOV, MATMAT, MATVEC and VECMAT with explicit shape, register bounds and definite assignment. Private staged operands and finite transactional results preserve overlapping registers. ShaderJob flattens matrix uniforms in the same order. [C regression](../tests/pbj_matrix.c) · [C tutorial](../examples/embedding/pbj_matrix/README.md) · [AS3 tutorial](../examples/actionscript/swf10_shader_matrix/README.md). Historical bit-exact GPU behavior, additional matrix opcodes, int/bool and control flow remain open.

[CI 52012280200](https://github.com/bhgv/flashVM/actions/runs/52012280200) confirmed 0.2596 math and vector reductions in four profiles and publication. Commit [f887d67](https://github.com/bhgv/flashVM/commit/f887d6717b573e1ad9a49fd096e021f274dd54fa) verified in master.

"""
    ru = """## 0.2597 — R08 · Конечные матричные входы и умножение PBJ

[План PBJ C90](PBJ_FLOAT_PLAN.ru.md) принимает входы matrix2x2/3x3/4x4 по столбцам, матричные MOV, MATMAT, MATVEC, VECMAT с явными формами, границами регистров и проверкой определённой инициализации. Частные снимки операндов и конечные транзакционные результаты сохраняют пересечения регистров. ShaderJob разворачивает матричные параметры в том же порядке. [Регрессия C](../tests/pbj_matrix.c) · [Туториал C](../examples/embedding/pbj_matrix/README.ru.md) · [Туториал AS3](../examples/actionscript/swf10_shader_matrix/README.ru.md). Историческая побитовая точность GPU, другие матричные команды, int/bool и управление открыты.

[CI 52012280200](https://github.com/bhgv/flashVM/actions/runs/52012280200) подтвердил математику и векторные редукции 0.2596 в четырёх профилях и публикацию. Коммит [f887d67](https://github.com/bhgv/flashVM/commit/f887d6717b573e1ad9a49fd096e021f274dd54fa) проверен в master.

"""
    replace("flashVM/doc/SWF13_3D_PROGRESS.md", "## 0.2596 — R08", en + "## 0.2596 — R08")
    replace("flashVM/doc/SWF13_3D_PROGRESS.ru.md", "## 0.2596 — R08", ru + "## 0.2596 — R08")
    en = """| L141 / 0.2596 | [CI 52012280200](https://github.com/bhgv/flashVM/actions/runs/52012280200): four profiles and publication passed. | Master [f887d67](https://github.com/bhgv/flashVM/commit/f887d6717b573e1ad9a49fd096e021f274dd54fa). |
| L142 / 0.2597 | Finite matrix inputs, MOV and products in common PBJ plan. | Matrix output, other matrix opcodes, int/bool, control flow and historical bit-exact GPU remain open. [Contract](PBJ_FLOAT_PLAN.md). |

"""
    ru = """| L141 / 0.2596 | [CI 52012280200](https://github.com/bhgv/flashVM/actions/runs/52012280200): четыре профиля и публикация прошли. | Master [f887d67](https://github.com/bhgv/flashVM/commit/f887d6717b573e1ad9a49fd096e021f274dd54fa). |
| L142 / 0.2597 | Конечные матричные входы, MOV и произведения в общем плане PBJ. | Матричный выход, другие матричные команды, int/bool, управление и историческая побитовая точность GPU открыты. [Контракт](PBJ_FLOAT_PLAN.ru.md). |

"""
    replace("flashVM/doc/SWF_HOST_LIMITS.md", "## Add an entry", en + "## Add an entry")
    replace("flashVM/doc/SWF_HOST_LIMITS.ru.md", "## Добавление записи", ru + "## Добавление записи")


if __name__ == "__main__":
    main()
