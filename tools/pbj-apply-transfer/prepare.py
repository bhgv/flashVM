# Copyright (c) 2026 bhgv
# EN: Reproduce the next ShaderFilter raster source candidate from verified master.
# RU: Воспроизвести следующий кандидат растрового ShaderFilter из проверенного master.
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
    replace("flashVM/VERSION.txt", "0.2592\n", "0.2593\n")
    for prefix in ("", "flashVM/"):
        for suffix in ("", ".ru"):
            path = prefix + "README" + suffix + ".md"
            replace(path, "**0.2592**", "**0.2593**")
            link = "flashVM/examples/actionscript/" if prefix == "" else "examples/actionscript/"
            old = "swf10_shader_filter/README" + suffix + ".md)"
            new = "Растровый ShaderFilter" if suffix else "Raster ShaderFilter"
            replace(path, old, old + " · [" + new + "](" + link + "swf10_shader_filter_apply/README" + suffix + ".md)")
    catalog = "flashVM/examples/README.md"
    anchor = "    - [swf10_shader_job](#example-actionscript-swf10_shader_job)"
    replace(catalog, anchor, "    - [swf10_shader_filter_apply](#example-actionscript-swf10_shader_filter_apply) — <small><em>Применение ShaderFilter / ShaderFilter application</em></small>\n" + anchor)
    anchor = '<a id="example-actionscript-swf10_shader_job"></a>'
    replace(catalog, anchor, """<a id="example-actionscript-swf10_shader_filter_apply"></a>
#### swf10_shader_filter_apply

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_filter_apply/README.md) / [RU](actionscript/swf10_shader_filter_apply/README.ru.md).

Применяет фильтр PBJ к растру с обрезкой и на месте. Applies PBJ filter with clipping and in-place output.

[ShaderFilterApplyMovie.as](actionscript/swf10_shader_filter_apply/ShaderFilterApplyMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_FILTER.md) / [RU](../doc/AVM2_SWF10_SHADER_FILTER.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [swf10_shader_job — actionscript/swf10_shader_job](#example-actionscript-swf10_shader_job)"
    replace(catalog, anchor, "- [swf10_shader_filter_apply — actionscript/swf10_shader_filter_apply](#example-actionscript-swf10_shader_filter_apply)\n" + anchor)

    en = """## 0.2593 — R08 · Synchronous whole-bitmap ShaderFilter

[ShaderFilter](AVM2_SWF10_SHADER_FILTER.md) now applies a finite sampled PBJ filter to the entire source with zero extensions, integral translation and clipped destination. The first declared texture receives the source snapshot regardless of its managed input, other textures use ShaderData; outside centers return zero. In-place application is staged; common C grid, clip and RGBA functions are shared with ShaderJob where applicable. [Example](../examples/actionscript/swf10_shader_filter_apply/README.md). Subrectangles, fractional destination positions, application extensions, scene/fill and historical alpha/GPU behavior remain open.

[CI 52006296233](https://github.com/bhgv/flashVM/actions/runs/52006296233) passed 0.2592: four profiles and publication; 15/15 PBJ tests/tutorials, SWF 9 denial and SWF 10 trace with 9 real JIT entries per CPU/profile, zero in interpreter. Help 8,013 documents, 9,652 language views, 10,912 reachable, zero stale links and 27 unchanged legacy exceptions. Commit [75dc507](https://github.com/bhgv/flashVM/commit/75dc507f33798579a7ec28d9efe239e772d24f0b) verified in master.

"""
    ru = """## 0.2593 — R08 · Синхронный ShaderFilter целого растра

[ShaderFilter](AVM2_SWF10_SHADER_FILTER.ru.md) применяет конечный фильтр PBJ к целому источнику с нулевыми расширениями, целочисленным сдвигом и обрезкой назначения. Первая объявленная текстура получает снимок источника независимо от её управляемого входа, другие текстуры используют ShaderData; внешние центры дают ноль. Результат на месте подготавливается до записи; используются общие C-функции сетки, обрезки и RGBA, совместно с ShaderJob где применимо. [Пример](../examples/actionscript/swf10_shader_filter_apply/README.ru.md). Подобласти, дробные координаты назначения, расширения при применении, сцена/fill и исторические альфа/GPU открыты.

[CI 52006296233](https://github.com/bhgv/flashVM/actions/runs/52006296233) подтвердил 0.2592: четыре профиля и публикация; 15/15 PBJ-тестов/уроков, отказ SWF 9 и трасса SWF 10 с 9 реальными входами JIT на CPU/профиль, ноль в интерпретаторе. Справка 8 013 документов, 9 652 языковых представления, 10 912 достижимых страниц, ноль устаревших ссылок, 27 неизменённых исторических исключений. Коммит [75dc507](https://github.com/bhgv/flashVM/commit/75dc507f33798579a7ec28d9efe239e772d24f0b) проверен в master.

"""
    replace("flashVM/doc/SWF13_3D_PROGRESS.md", "## 0.2592 — R08", en + "## 0.2592 — R08")
    replace("flashVM/doc/SWF13_3D_PROGRESS.ru.md", "## 0.2592 — R08", ru + "## 0.2592 — R08")
    en = """| L133 / 0.2592 | [CI 52006296233](https://github.com/bhgv/flashVM/actions/runs/52006296233): four profiles and publication passed. | 15/15 PBJ tests/tutorials, 9 real JIT entries per CPU/profile for ShaderFilter SWF. Master [75dc507](https://github.com/bhgv/flashVM/commit/75dc507f33798579a7ec28d9efe239e772d24f0b). |
| L134 / 0.2593 | Finite full-source ShaderFilter CPU application with clipping and in-place targets. | Subrectangles, actual extension rendering, fractional coordinates, scene/fill and historical alpha/GPU not yet covered. [Contract](AVM2_SWF10_SHADER_FILTER.md). |

"""
    ru = """| L133 / 0.2592 | [CI 52006296233](https://github.com/bhgv/flashVM/actions/runs/52006296233): четыре профиля и публикация прошли. | 15/15 PBJ-тестов/уроков, 9 реальных входов JIT на CPU/профиль для SWF ShaderFilter. Master [75dc507](https://github.com/bhgv/flashVM/commit/75dc507f33798579a7ec28d9efe239e772d24f0b). |
| L134 / 0.2593 | Конечное CPU-применение ShaderFilter целого источника с обрезкой и целями на месте. | Подобласти, реальный вывод расширений, дробные координаты, сцена/fill и историческая альфа/GPU пока не покрыты. [Контракт](AVM2_SWF10_SHADER_FILTER.ru.md). |

"""
    replace("flashVM/doc/SWF_HOST_LIMITS.md", "## Add an entry", en + "## Add an entry")
    replace("flashVM/doc/SWF_HOST_LIMITS.ru.md", "## Добавление записи", ru + "## Добавление записи")


if __name__ == "__main__":
    main()
