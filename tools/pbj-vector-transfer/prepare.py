# Copyright (c) 2026 bhgv
# EN: Reproduce the next PBJ vector math source candidate from verified master.
# RU: Воспроизвести следующий кандидат векторной математики PBJ из проверенного master.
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
    replace("flashVM/VERSION.txt", "0.2595\n", "0.2596\n")
    for prefix in ("", "flashVM/"):
        for suffix in ("", ".ru"):
            path = prefix + "README" + suffix + ".md"
            replace(path, "**0.2595**", "**0.2596**")
            link = "flashVM/examples/actionscript/" if prefix == "" else "examples/actionscript/"
            old = "swf10_shader_math/README" + suffix + ".md)"
            new = "Векторная математика PBJ" if suffix else "PBJ vector math"
            replace(path, old, old + " · [" + new + "](" + link + "swf10_shader_vector_math/README" + suffix + ".md)")
    catalog = "flashVM/examples/README.md"
    anchor = "    - [swf10_space_justifier](#example-actionscript-swf10_space_justifier)"
    replace(catalog, anchor, "    - [swf10_shader_vector_math](#example-actionscript-swf10_shader_vector_math) — <small><em>Векторная математика PBJ / PBJ vector math</em></small>\n" + anchor)
    anchor = '<a id="example-actionscript-swf10_space_justifier"></a>'
    replace(catalog, anchor, """<a id="example-actionscript-swf10_shader_vector_math"></a>
#### swf10_shader_vector_math

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_vector_math/README.md) / [RU](actionscript/swf10_shader_vector_math/README.ru.md).

Выполняет векторные редукции и произведения PBJ через ShaderJob. Executes PBJ vector reductions/products through ShaderJob.

[ShaderVectorMathMovie.as](actionscript/swf10_shader_vector_math/ShaderVectorMathMovie.as) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [swf10_space_justifier — actionscript/swf10_space_justifier](#example-actionscript-swf10_space_justifier)"
    replace(catalog, anchor, "- [swf10_shader_vector_math — actionscript/swf10_shader_vector_math](#example-actionscript-swf10_shader_vector_math)\n" + anchor)
    anchor = "    - [projective_paint](#example-embedding-projective_paint)"
    replace(catalog, anchor, "    - [pbj_vector](#example-embedding-pbj_vector) — <small><em>C90: векторная математика PBJ / PBJ vector math</em></small>\n" + anchor)
    anchor = '<a id="example-embedding-projective_paint"></a>'
    replace(catalog, anchor, """<a id="example-embedding-pbj_vector"></a>
#### pbj_vector

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_vector/README.md) / [RU](embedding/pbj_vector/README.ru.md).

Вычисляет длину вектора с разными арностями программы PBJ. Computes vector length with different PBJ program arities.

[main.c](embedding/pbj_vector/main.c) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [projective_paint — embedding/projective_paint](#example-embedding-projective_paint)"
    replace(catalog, anchor, "- [pbj_vector — embedding/pbj_vector](#example-embedding-pbj_vector)\n" + anchor)

    en = """## 0.2596 — R08 · Finite PBJ vector reductions and products

The common [C90 PBJ float plan](PBJ_FLOAT_PLAN.md) adds NORMALIZE, LENGTH, DISTANCE, DOT and CROSS, with independent length source/destination arities, broadcast reduction results, and exactly three cross-product lanes. Source and old destination lanes are detached before publication even for self-swizzle. Double intermediates, explicit degenerate normalization/range failure, transactional output. [C regression](../tests/pbj_vector.c) · [C tutorial](../examples/embedding/pbj_vector/README.md) · [AS3 tutorial](../examples/actionscript/swf10_shader_vector_math/README.md). Historical bit-exact GPU math, matrices, integer/bool and control flow remain open.

[CI 52010181167](https://github.com/bhgv/flashVM/actions/runs/52010181167) passed all four math build profiles; publication stopped because master advanced independently. The first combined run [52011538879](https://github.com/bhgv/flashVM/actions/runs/52011538879) passed C90 sanitizers and rejected the AS3 helper name colliding with DisplayObject.mask; renamed before publication. The math and vector changes are now tested together on the updated base [6f05dc4](https://github.com/bhgv/flashVM/commit/6f05dc48efad657f9f47dc3ddfc398e6a026b699).

"""
    ru = """## 0.2596 — R08 · Конечные векторные редукции и произведения PBJ

Общий [план PBJ C90](PBJ_FLOAT_PLAN.ru.md) добавляет NORMALIZE, LENGTH, DISTANCE, DOT и CROSS с независимыми арностями источника/назначения LENGTH, размножением результатов редукций и ровно тремя каналами CROSS. Каналы источника и прежнего назначения снимаются до записи даже при самоперестановке. Промежуточный double, явная ошибка вырожденной нормализации/диапазона, транзакционный выход. [Регрессия C](../tests/pbj_vector.c) · [Туториал C](../examples/embedding/pbj_vector/README.ru.md) · [Туториал AS3](../examples/actionscript/swf10_shader_vector_math/README.ru.md). Историческая побитовая математика GPU, матрицы, int/bool и управление открыты.

[CI 52010181167](https://github.com/bhgv/flashVM/actions/runs/52010181167) прошёл четыре профиля сборки математики; публикация остановлена, так как master независимо продвинулся. Первый общий прогон [52011538879](https://github.com/bhgv/flashVM/actions/runs/52011538879) прошёл санитайзеры C90, но выявил конфликт имени функции AS3 с DisplayObject.mask; переименовано до публикации. Математические и векторные изменения теперь проверяются вместе на актуальной основе [6f05dc4](https://github.com/bhgv/flashVM/commit/6f05dc48efad657f9f47dc3ddfc398e6a026b699).

"""
    replace("flashVM/doc/SWF13_3D_PROGRESS.md", "## 0.2595 — R08", en + "## 0.2595 — R08")
    replace("flashVM/doc/SWF13_3D_PROGRESS.ru.md", "## 0.2595 — R08", ru + "## 0.2595 — R08")
    en = """| L139 / 0.2595 | [CI 52010181167](https://github.com/bhgv/flashVM/actions/runs/52010181167): four profiles passed; publication stopped by master lease. | Revalidate math and vector together on updated master. |
| L140 / 0.2596 | Finite PBJ vector reductions/products with separate source/dest arity for LENGTH. | Zero normalization and nonfinite result reject transactionally. Matrices, int/bool, control flow and historical bit-exact GPU remain open. [Contract](PBJ_FLOAT_PLAN.md). |

"""
    ru = """| L139 / 0.2595 | [CI 52010181167](https://github.com/bhgv/flashVM/actions/runs/52010181167): четыре профиля прошли; публикация остановлена проверкой master. | Повторная общая проверка математики и векторов на актуальном master. |
| L140 / 0.2596 | Конечные векторные редукции/произведения PBJ с раздельной арностью LENGTH. | Нулевая нормализация и неконечный результат отклоняются транзакционно. Матрицы, int/bool, управление и историческая побитовая точность GPU открыты. [Контракт](PBJ_FLOAT_PLAN.ru.md). |

"""
    replace("flashVM/doc/SWF_HOST_LIMITS.md", "## Add an entry", en + "## Add an entry")
    replace("flashVM/doc/SWF_HOST_LIMITS.ru.md", "## Добавление записи", ru + "## Добавление записи")


if __name__ == "__main__":
    main()
