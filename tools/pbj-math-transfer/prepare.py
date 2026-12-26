# Copyright (c) 2026 bhgv
# EN: Reproduce the next PBJ finite math source candidate from verified master.
# RU: Воспроизвести следующий кандидат конечной математики PBJ из проверенного master.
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
    replace("flashVM/VERSION.txt", "0.2594\n", "0.2595\n")
    for prefix in ("", "flashVM/"):
        for suffix in ("", ".ru"):
            path = prefix + "README" + suffix + ".md"
            replace(path, "**0.2594**", "**0.2595**")
            link = "flashVM/examples/actionscript/" if prefix == "" else "examples/actionscript/"
            old = "swf10_shader_filter_snapshot/README" + suffix + ".md)"
            new = "Математика PBJ" if suffix else "PBJ math"
            replace(path, old, old + " · [" + new + "](" + link + "swf10_shader_math/README" + suffix + ".md)")
    catalog = "flashVM/examples/README.md"
    anchor = "    - [swf10_shader_texture](#example-actionscript-swf10_shader_texture)"
    replace(catalog, anchor, "    - [swf10_shader_math](#example-actionscript-swf10_shader_math) — <small><em>Математика PBJ / PBJ math</em></small>\n" + anchor)
    anchor = '<a id="example-actionscript-swf10_shader_texture"></a>'
    replace(catalog, anchor, """<a id="example-actionscript-swf10_shader_math"></a>
#### swf10_shader_math

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_math/README.md) / [RU](actionscript/swf10_shader_math/README.ru.md).

Выполняет конечную математику PBJ через ShaderJob и проверяет откат ошибки области. Executes finite PBJ math with ShaderJob and checks domain-error rollback.

[ShaderMathMovie.as](actionscript/swf10_shader_math/ShaderMathMovie.as) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [swf10_shader_texture — actionscript/swf10_shader_texture](#example-actionscript-swf10_shader_texture)"
    replace(catalog, anchor, "- [swf10_shader_math — actionscript/swf10_shader_math](#example-actionscript-swf10_shader_math)\n" + anchor)
    anchor = "    - [pbj_records](#example-embedding-pbj_records)"
    replace(catalog, anchor, "    - [pbj_math](#example-embedding-pbj_math) — <small><em>C90: конечная математика PBJ / PBJ finite math</em></small>\n" + anchor)
    anchor = '<a id="example-embedding-pbj_records"></a>'
    replace(catalog, anchor, """<a id="example-embedding-pbj_math"></a>
#### pbj_math

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_math/README.md) / [RU](embedding/pbj_math/README.ru.md).

Вычисляет корень программой PBJ и проверяет откат. Evaluates square root with PBJ and checks rollback.

[main.c](embedding/pbj_math/main.c) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [pbj_records — embedding/pbj_records](#example-embedding-pbj_records)"
    replace(catalog, anchor, "- [pbj_math — embedding/pbj_math](#example-embedding-pbj_math)\n" + anchor)

    en = """## 0.2595 — R08 · Extended finite scalar/vector PBJ math

The common [C90 PBJ float plan](PBJ_FLOAT_PLAN.md) admits ATAN2, POW, MOD, STEP, SIN, COS, TAN, ASIN, ACOS, ATAN, EXP, EXP2, LOG, LOG2, SQRT, RSQRT, SIGN and FRACT. Decoder validates initialized lanes and exact operand counts; libm double intermediates are converted to binary32, with explicit domain/range failures and transactional output. [C regression](../tests/pbj_math.c) · [C tutorial](../examples/embedding/pbj_math/README.md) · [AS3 tutorial](../examples/actionscript/swf10_shader_math/README.md). Historical bit-exact GPU math, vector reductions, matrices, integer/bool and control flow remain open.

[CI 52009055150](https://github.com/bhgv/flashVM/actions/runs/52009055150) confirmed 0.2594 private filter snapshot and zero-origin behavior in four profiles and publication; 24 native JIT entries per CPU/profile, help 8,017 documents and zero stale links. Commit [ee688bf](https://github.com/bhgv/flashVM/commit/ee688bf35790ebb8582dd7cc143d707202a99436) verified in master.

"""
    ru = """## 0.2595 — R08 · Расширенная скалярная/векторная математика PBJ

Общий [конечный план PBJ C90](PBJ_FLOAT_PLAN.ru.md) принимает ATAN2, POW, MOD, STEP, SIN, COS, TAN, ASIN, ACOS, ATAN, EXP, EXP2, LOG, LOG2, SQRT, RSQRT, SIGN и FRACT. Декодер проверяет инициализацию каналов и точную арность операндов; промежуточный double libm приводится к binary32, ошибки области/диапазона явные, выход транзакционный. [Регрессия C](../tests/pbj_math.c) · [Туториал C](../examples/embedding/pbj_math/README.ru.md) · [Туториал AS3](../examples/actionscript/swf10_shader_math/README.ru.md). Историческая побитовая математика GPU, векторные редукции, матрицы, int/bool и управление открыты.

[CI 52009055150](https://github.com/bhgv/flashVM/actions/runs/52009055150) подтвердил 0.2594: частный снимок фильтра и нулевой origin в четырёх профилях и публикацию; 24 входа JIT на CPU/профиль, справка 8 017 документов и ноль устаревших ссылок. Коммит [ee688bf](https://github.com/bhgv/flashVM/commit/ee688bf35790ebb8582dd7cc143d707202a99436) проверен в master.

"""
    replace("flashVM/doc/SWF13_3D_PROGRESS.md", "## 0.2594 — R08", en + "## 0.2594 — R08")
    replace("flashVM/doc/SWF13_3D_PROGRESS.ru.md", "## 0.2594 — R08", ru + "## 0.2594 — R08")
    en = """| L137 / 0.2594 | [CI 52009055150](https://github.com/bhgv/flashVM/actions/runs/52009055150): four profiles and publication passed. | Master [ee688bf](https://github.com/bhgv/flashVM/commit/ee688bf35790ebb8582dd7cc143d707202a99436). |
| L138 / 0.2595 | Eighteen additional finite PBJ float math operations. | Domain failure preserves output; exact historical GPU math and vector reductions/matrices/int/bool/control flow remain open. [Contract](PBJ_FLOAT_PLAN.md). |

"""
    ru = """| L137 / 0.2594 | [CI 52009055150](https://github.com/bhgv/flashVM/actions/runs/52009055150): четыре профиля и публикация прошли. | Master [ee688bf](https://github.com/bhgv/flashVM/commit/ee688bf35790ebb8582dd7cc143d707202a99436). |
| L138 / 0.2595 | Восемнадцать дополнительных конечных математических операций float PBJ. | Ошибка области сохраняет выход; историческая точность GPU и векторные редукции/матрицы/int/bool/управление открыты. [Контракт](PBJ_FLOAT_PLAN.ru.md). |

"""
    replace("flashVM/doc/SWF_HOST_LIMITS.md", "## Add an entry", en + "## Add an entry")
    replace("flashVM/doc/SWF_HOST_LIMITS.ru.md", "## Добавление записи", ru + "## Добавление записи")


if __name__ == "__main__":
    main()
