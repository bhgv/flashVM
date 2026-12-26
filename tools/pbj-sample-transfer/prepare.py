# Copyright (c) 2026 bhgv
# EN: Reproduce the next sampled PBJ source candidate from verified master.
# RU: Воспроизвести следующий кандидат текстурного PBJ из проверенного master.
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
    replace("flashVM/VERSION.txt", "0.2589\n", "0.2590\n")
    for prefix in ("", "flashVM/"):
        for suffix in ("", ".ru"):
            path = prefix + "README" + suffix + ".md"
            replace(path, "**0.2589**", "**0.2590**")
            link = "flashVM/doc/" if prefix == "" else "doc/"
            old = "FVM_PBJ_FLOAT_RGBA8" + suffix + ".md)"
            new = "Текстурный план PBJ" if suffix else "Sampled PBJ plan"
            replace(path, old, old + " · [" + new + "](" + link + "PBJ_SAMPLE_PLAN" + suffix + ".md)")
    catalog = "flashVM/examples/README.md"
    anchor = "    - [pbj_rgba](#example-embedding-pbj_rgba)"
    replace(catalog, anchor, anchor) # EN/RU: Require previous catalog entry / Проверить прежнюю запись.
    index = Path(catalog).read_text(encoding="utf-8")
    anchor = next(line for line in index.splitlines() if line.startswith("    - [pbj_rgba](#example-embedding-pbj_rgba)"))
    replace(catalog, anchor, anchor + "\n    - [pbj_sample_plan](#example-embedding-pbj_sample_plan) — <small><em>C90: текстурный план PBJ / Sampled PBJ plan</em></small>")
    anchor = '<a id="example-embedding-projective_paint"></a>'
    replace(catalog, anchor, """<a id="example-embedding-pbj_sample_plan"></a>
#### pbj_sample_plan

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_sample_plan/README.md) / [RU](embedding/pbj_sample_plan/README.ru.md).

Формирует PBJ с текстурой, выполняет сетку через функцию выборки. Builds a textured PBJ and runs a grid using a sampling callback.

[main.c](embedding/pbj_sample_plan/main.c) · [API EN](../doc/PBJ_SAMPLE_PLAN.md) / [RU](../doc/PBJ_SAMPLE_PLAN.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    replace(catalog, "- [pbj_rgba — embedding/pbj_rgba](#example-embedding-pbj_rgba)", "- [pbj_rgba — embedding/pbj_rgba](#example-embedding-pbj_rgba)\n- [pbj_sample_plan — embedding/pbj_sample_plan](#example-embedding-pbj_sample_plan)")
    for stem in ("PBJ_FLOAT_PLAN", "PBJ_GRID"):
        for suffix in ("", ".ru"):
            path = Path("flashVM/doc/" + stem + suffix + ".md")
            label = "Текстурное расширение" if suffix else "Sampled extension"
            text = path.read_text(encoding="utf-8")
            path.write_text(text + "\n[" + label + "](PBJ_SAMPLE_PLAN" + suffix + ".md).\n", encoding="utf-8")

    en = """## 0.2590 — R08 · Common sampled PBJ plan and finite texture lookup

[Sampled plan](PBJ_SAMPLE_PLAN.md) admits texture declarations, sampleNearest/sampleLinear and two initialized coordinates, requiring the destination arity to match declared channels. The original constructor and runner remain texture-free. The same IR executor calls a host sampling function; the C texture view provides nearest/linear and explicit clamp/zero policies. Grid sampling propagates errors before the failing sample is published. AS ShaderInput execution remains a separate integration step.

[CI 52001352311](https://github.com/bhgv/flashVM/actions/runs/52001352311) passed 0.2589: four profiles and publication, 11 native JIT entries per ShaderBitmap variant on x86-64/ARM64, SWF9 rejected; 10/10 PBJ tests/tutorials, 5/5 FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit and SDL 2/2 per CPU. Help 7,987 documents, 9,626 language views, 10,878 reachable pages, zero stale source links; 27 unchanged legacy exceptions. [Commit 438f6a8](https://github.com/bhgv/flashVM/commit/438f6a8273f30bbe866ca6b4535271c9d36691f1) verified in master.

"""
    ru = """## 0.2590 — R08 · Общий текстурный план PBJ и конечная выборка

[Текстурный план](PBJ_SAMPLE_PLAN.ru.md) допускает объявления текстур, sampleNearest/sampleLinear и две инициализированные координаты, требует совпадения арности назначения с объявленными каналами. Исходный конструктор и исполнитель сохраняют профиль без текстур. Тот же IR-исполнитель вызывает функцию выборки хоста; C-представление текстуры даёт nearest/linear и явные clamp/zero. Сетка передаёт ошибку до публикации неудачного отсчёта. Исполнение AS ShaderInput — отдельный следующий шаг.

[CI 52001352311](https://github.com/bhgv/flashVM/actions/runs/52001352311) подтвердил 0.2589: четыре профиля и публикация, 11 нативных входов JIT на вариант ShaderBitmap на x86-64/ARM64, SWF9 отклонён; 10/10 PBJ-тестов/уроков, 5/5 FTE, 18/18 AVM2 (пять Flex отключены), 217/217 текста на text-jit и SDL 2/2 на архитектуру. Справка 7 987 документов, 9 626 языковых представлений, 10 878 доступных страниц, ноль устаревших ссылок; 27 неизменённых исторических исключений. [Коммит 438f6a8](https://github.com/bhgv/flashVM/commit/438f6a8273f30bbe866ca6b4535271c9d36691f1) проверен в master.

"""
    replace("flashVM/doc/SWF13_3D_PROGRESS.md", "## 0.2589 — R08", en + "## 0.2589 — R08")
    replace("flashVM/doc/SWF13_3D_PROGRESS.ru.md", "## 0.2589 — R08", ru + "## 0.2589 — R08")
    en = """| L127 / 0.2589 | [CI 52001352311](https://github.com/bhgv/flashVM/actions/runs/52001352311): four profiles and publication passed. | 11 native JIT entries per BitmapData variant on both CPUs, 10/10 native PBJ tests/tutorials, 5/5 FTE, 18/18 AVM2, 217/217 text per text-jit and SDL 2/2 per CPU. [Master 438f6a8](https://github.com/bhgv/flashVM/commit/438f6a8273f30bbe866ca6b4535271c9d36691f1). |
| L128 / 0.2590 | Portable sampled C plan and grid with nearest/linear callback and counted float texture. | AS ShaderInput binding not yet integrated; historical filtering, alpha/rounding, control flow, async/events and GPU remain open. [Contract](PBJ_SAMPLE_PLAN.md). |

"""
    ru = """| L127 / 0.2589 | [CI 52001352311](https://github.com/bhgv/flashVM/actions/runs/52001352311): четыре профиля и публикация прошли. | 11 нативных входов JIT на вариант BitmapData на обеих архитектурах, 10/10 нативных PBJ-тестов/уроков, 5/5 FTE, 18/18 AVM2, 217/217 текста на text-jit и SDL 2/2 на архитектуру. [Master 438f6a8](https://github.com/bhgv/flashVM/commit/438f6a8273f30bbe866ca6b4535271c9d36691f1). |
| L128 / 0.2590 | Переносимый текстурный C-план и сетка с выборкой nearest/linear и float-текстурой с длиной. | Связывание AS ShaderInput ещё не интегрировано; исторические фильтрация, альфа/округление, управление, async/события и GPU открыты. [Контракт](PBJ_SAMPLE_PLAN.ru.md). |

"""
    replace("flashVM/doc/SWF_HOST_LIMITS.md", "## Add an entry", en + "## Add an entry")
    replace("flashVM/doc/SWF_HOST_LIMITS.ru.md", "## Добавление записи", ru + "## Добавление записи")


if __name__ == "__main__":
    main()
