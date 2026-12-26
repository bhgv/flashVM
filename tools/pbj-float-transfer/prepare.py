# Copyright (c) 2026 bhgv
# EN: Reproduce the next PBJ plan source candidate from verified master.
# RU: Воспроизвести следующий кандидат PBJ-плана из проверенного master.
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
    replace("flashVM/VERSION.txt", "0.2584\n", "0.2585\n")
    for prefix in ("", "flashVM/"):
        for suffix in ("", ".ru"):
            path = prefix + "README" + suffix + ".md"
            replace(path, "**0.2584**", "**0.2585**")
            link = "flashVM/doc/" if prefix == "" else "doc/"
            old = "PBJ_RECORDS" + suffix + ".md)"
            new = "Исполнение float-плана Pixel Bender" if suffix else "Pixel Bender float plan execution"
            replace(path, old, old + " · [" + new + "](" + link + "PBJ_FLOAT_PLAN" + suffix + ".md)")
    catalog = "flashVM/examples/README.md"
    anchor = "    - [pbj_records](#example-embedding-pbj_records)"
    replace(catalog, anchor, "    - [pbj_float](#example-embedding-pbj_float) — <small><em>C90: выполнение float-плана PBJ / PBJ float execution</em></small>\n" + anchor)
    anchor = '<a id="example-embedding-pbj_records"></a>'
    replace(catalog, anchor, """<a id="example-embedding-pbj_float"></a>
#### pbj_float

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_float/README.md) / [RU](embedding/pbj_float/README.ru.md).

Формирует PBJ с константой 2.0, компилирует собственный float-план и вычисляет сырой отсчёт. Builds PBJ with constant 2.0, compiles an independent float plan and evaluates a raw sample.

[main.c](embedding/pbj_float/main.c), [Plan API](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [pbj_records — embedding/pbj_records](#example-embedding-pbj_records)"
    replace(catalog, anchor, "- [pbj_float — embedding/pbj_float](#example-embedding-pbj_float)\n" + anchor)
    for suffix in ("", ".ru"):
        path = "flashVM/doc/PBJ_RECORDS" + suffix + ".md"
        anchor = "## C ABI"
        paragraph = ("Следующий слой: [исполнение конечного float-плана](PBJ_FLOAT_PLAN.ru.md). Отдельно проверяет семантику ограниченного подмножества; эта страница описывает только структурный декодер.\n\n" if suffix else
                     "Next layer: [finite float plan execution](PBJ_FLOAT_PLAN.md). It separately validates a restricted semantic subset; this page describes the structural decoder only.\n\n")
        replace(path, anchor, paragraph + anchor)

    en = """## 0.2585 — R08 · Bounded finite-float CPU plan for PBJ

[Plan](PBJ_FLOAT_PLAN.md): compile independent typed channel maps and operations, require initialized reads and output, support finite LOAD/MOV, binary arithmetic, reciprocal, ABS, FLOOR and CEIL. Capture swizzle before destination writes, allocate only during plan creation, transactional one-sample output. Native source-built regression plus pinned independent external PBJ output arities, without adding binary fixtures. ShaderData, target handling, filter and native JIT bindings remain open.

[CI 51990578490](https://github.com/bhgv/flashVM/actions/runs/51990578490) passed 0.2584: standalone C90 ASan/UBSan, C++98 header, 2/2 PBJ tests/tutorial, 5/5 focused FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit; SDL 2/2 both CPUs. Global help 7,945 documents, 9,584 language views, 10,822 reachable pages; zero stale source links. [Commit 924bde4](https://github.com/bhgv/flashVM/commit/924bde434bd2e78040bdb9589d1c90d09f98a30c) verified in master.

"""
    ru = """## 0.2585 — R08 · Ограниченный float-план CPU для PBJ

[План](PBJ_FLOAT_PLAN.ru.md): компиляция независимых типизированных карт каналов и команд, проверка инициализации чтений/выхода, конечные LOAD/MOV, арифметика, обратное, ABS, FLOOR и CEIL. Снимок swizzle до записи назначения, выделение только при создании плана, транзакционный выход одного отсчёта. Нативная регрессия из исходников и закреплённые независимые внешние PBJ с разной арностью, без добавления бинарных фикстур. ShaderData, обработка целей, фильтр и привязка нативного JIT остаются открытыми.

[CI 51990578490](https://github.com/bhgv/flashVM/actions/runs/51990578490) подтвердил 0.2584: отдельные C90 ASan/UBSan, C++98 заголовок, 2/2 PBJ-тестов/уроков, 5/5 целевых FTE, 18/18 AVM2 (пять Flex отключены), 217/217 текстовых проверок на text-jit; SDL 2/2 обеих архитектур. Справка 7 945 документов, 9 584 языковых представления, 10 822 доступные страницы; ноль устаревших ссылок. [Коммит 924bde4](https://github.com/bhgv/flashVM/commit/924bde434bd2e78040bdb9589d1c90d09f98a30c) проверен в master.

"""
    replace("flashVM/doc/SWF13_3D_PROGRESS.md", "## 0.2584 — R08", en + "## 0.2584 — R08")
    replace("flashVM/doc/SWF13_3D_PROGRESS.ru.md", "## 0.2584 — R08", ru + "## 0.2584 — R08")

    en = """| L114 / 0.2584 | Retried CI 51990578490: candidate, all four profiles and publication succeeded. | 2/2 PBJ, 5/5 FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit and 2/2 SDL per CPU. [Commit](https://github.com/bhgv/flashVM/commit/924bde434bd2e78040bdb9589d1c90d09f98a30c) verified. Local executor still disconnected. |
| L115 / 0.2585 | Finite float CPU subset only (version 1, 256 registers/input cells, 4096 ops), exact lane counts, explicit inputs and initialized reads/output. | No full historical rounding, nonfinite behavior, textures, matrix, int/bool, control flow, ShaderData/Job/Filter or AS/JIT execution. [Contract](PBJ_FLOAT_PLAN.md). |

"""
    ru = """| L114 / 0.2584 | Повторный CI 51990578490: кандидат, четыре профиля и публикация прошли. | 2/2 PBJ, 5/5 FTE, 18/18 AVM2 (пять Flex отключены), 217/217 текста на text-jit и 2/2 SDL на архитектуру. [Коммит](https://github.com/bhgv/flashVM/commit/924bde434bd2e78040bdb9589d1c90d09f98a30c) проверен. Локальный исполнитель по-прежнему отключён. |
| L115 / 0.2585 | Только конечное float-подмножество CPU (версия 1, 256 регистров/входных ячеек, 4096 команд), точные числа каналов, явные входы и инициализированные чтения/выход. | Нет полной исторической точности округления, неконечных значений, текстур, матриц, int/bool, управления, ShaderData/Job/Filter и исполнения AS/JIT. [Контракт](PBJ_FLOAT_PLAN.ru.md). |

"""
    replace("flashVM/doc/SWF_HOST_LIMITS.md", "## Add an entry", en + "## Add an entry")
    replace("flashVM/doc/SWF_HOST_LIMITS.ru.md", "## Добавление записи", ru + "## Добавление записи")


if __name__ == "__main__":
    main()
