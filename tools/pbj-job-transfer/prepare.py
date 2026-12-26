# Copyright (c) 2026 bhgv
# EN: Reproduce the next finite ShaderJob source candidate from verified master.
# RU: Воспроизвести следующий кандидат конечного ShaderJob из проверенного master.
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
    replace("flashVM/VERSION.txt", "0.2587\n", "0.2588\n")
    for prefix in ("", "flashVM/"):
        for suffix in ("", ".ru"):
            path = prefix + "README" + suffix + ".md"
            replace(path, "**0.2587**", "**0.2588**")
            link = "flashVM/doc/" if prefix == "" else "doc/"
            old = "AVM2_SWF10_SHADER_DATA" + suffix + ".md)"
            new = "Синхронный ShaderJob SWF 10" if suffix else "SWF 10 synchronous ShaderJob"
            replace(path, old, old + " · [" + new + "](" + link + "AVM2_SWF10_SHADER_JOB" + suffix + ".md)")
    catalog = "flashVM/examples/README.md"
    anchor = "    - [swf10_space_justifier](#example-actionscript-swf10_space_justifier)"
    replace(catalog, anchor, "    - [swf10_shader_job](#example-actionscript-swf10_shader_job) — <small><em>Синхронная сетка PBJ / Synchronous PBJ grid</em></small>\n" + anchor)
    anchor = '<a id="example-actionscript-swf10_space_justifier"></a>'
    replace(catalog, anchor, """<a id="example-actionscript-swf10_shader_job"></a>
#### swf10_shader_job

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_job/README.md) / [RU](actionscript/swf10_shader_job/README.ru.md).

Формирует PBJ и выполняет ShaderJob в ByteArray и Vector чисел. Builds PBJ and runs ShaderJob into ByteArray and numeric Vector.

[ShaderJobMovie.as](actionscript/swf10_shader_job/ShaderJobMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_JOB.md) / [RU](../doc/AVM2_SWF10_SHADER_JOB.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [swf10_space_justifier — actionscript/swf10_space_justifier](#example-actionscript-swf10_space_justifier)"
    replace(catalog, anchor, "- [swf10_shader_job — actionscript/swf10_shader_job](#example-actionscript-swf10_shader_job)\n" + anchor)
    anchor = "    - [pbj_info](#example-embedding-pbj_info)"
    replace(catalog, anchor, "    - [pbj_grid](#example-embedding-pbj_grid) — <small><em>C90: исполнение сетки PBJ / PBJ grid execution</em></small>\n" + anchor)
    anchor = '<a id="example-embedding-pbj_info"></a>'
    replace(catalog, anchor, """<a id="example-embedding-pbj_grid"></a>
#### pbj_grid

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_grid/README.md) / [RU](embedding/pbj_grid/README.ru.md).

Собирает константный PBJ и вычисляет сетку 2 × 2. Builds constant PBJ and evaluates a 2 × 2 grid.

[main.c](embedding/pbj_grid/main.c) · [C API EN](../doc/FVM_PBJ_FLOAT_GRID_RUN.md) / [RU](../doc/FVM_PBJ_FLOAT_GRID_RUN.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [pbj_info — embedding/pbj_info](#example-embedding-pbj_info)"
    replace(catalog, anchor, "- [pbj_grid — embedding/pbj_grid](#example-embedding-pbj_grid)\n" + anchor)

    replace("flashVM/doc/PBJ_FLOAT_PLAN.md", "backend for a future ShaderJob, not a second ABC interpreter and not yet\nexposed to ActionScript or JIT.", "backend for [ShaderJob](AVM2_SWF10_SHADER_JOB.md) via the [C grid API](PBJ_GRID.md), not a second ABC interpreter.")
    replace("flashVM/doc/PBJ_FLOAT_PLAN.ru.md", "будущего ShaderJob, а не второй интерпретатор ABC; привязка к AS/JIT ещё не\nреализована.", "[ShaderJob](AVM2_SWF10_SHADER_JOB.ru.md) через [C API сетки](PBJ_GRID.ru.md), а не второй интерпретатор ABC.")
    replace("flashVM/doc/AVM2_SWF10_SHADER_DATA.md", "This is descriptor access, not execution through ShaderJob,", "This layer provides descriptor access. See the [synchronous ShaderJob adapter](AVM2_SWF10_SHADER_JOB.md); it does not itself execute")
    replace("flashVM/doc/AVM2_SWF10_SHADER_DATA.ru.md", "Это доступ к описаниям, не исполнение через ShaderJob,", "Этот слой — доступ к описаниям. См. [синхронный адаптер ShaderJob](AVM2_SWF10_SHADER_JOB.ru.md); сам слой не исполняет")

    en = """## 0.2588 — R08 · Common PBJ grid and synchronous raw ShaderJob

[Grid](PBJ_GRID.md) traverses finite float plans in row-major order, with optional coordinate lanes, exact dimensions, snapshot uniforms and a cancellation/work poll. Each sample is transactional, the caller stages the whole target. [ShaderJob](AVM2_SWF10_SHADER_JOB.md) synchronously gathers AS input arrays, uses the shared C executor and publishes packed LE float ByteArray or numeric Vector only on success. No textures, BitmapData target, async events, filters or graphics fills.

[CI 51996753459](https://github.com/bhgv/flashVM/actions/runs/51996753459) passed 0.2587: four profiles, 39 native JIT entries per ShaderData variant and 5 for the GC movie, SWF 9 correctly rejected in both modes. Six native PBJ tests/tutorials, pinned float1–4/shaderdata fixtures, 5/5 FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit and SDL 2/2 per CPU. Help 7,971 documents, 9,610 language views, 10,854 reachable pages, zero stale source links; 27 unchanged legacy exceptions. [Commit 49249dc](https://github.com/bhgv/flashVM/commit/49249dcae4f4a3e37ca922d7011d9b3b3e0179d3) verified in master.

"""
    ru = """## 0.2588 — R08 · Общая сетка PBJ и синхронный сырой ShaderJob

[Сетка](PBJ_GRID.ru.md) выполняет конечный float-план по строкам с необязательными координатами, точными размерами, снимком постоянных входов и опросом отмены/бюджета. Каждый отсчёт транзакционен, вся цель подготавливается вызывающим. [ShaderJob](AVM2_SWF10_SHADER_JOB.ru.md) синхронно собирает массивы входов AS, использует общий C-исполнитель и только при успехе публикует упакованный LE float ByteArray либо числовой Vector. Нет текстур, BitmapData-цели, async-событий, фильтров и заливок Graphics.

[CI 51996753459](https://github.com/bhgv/flashVM/actions/runs/51996753459) подтвердил 0.2587: четыре профиля, 39 нативных входов JIT на вариант ShaderData и 5 для GC-фильма, SWF 9 верно отклонён в обоих режимах. Шесть нативных PBJ-тестов/уроков, закреплённые float1–4/shaderdata, 5/5 FTE, 18/18 AVM2 (пять Flex отключены), 217/217 текста на text-jit и SDL 2/2 на архитектуру. Справка 7 971 документ, 9 610 языковых представлений, 10 854 доступных страницы, ноль устаревших ссылок; 27 неизменённых исторических исключений. [Коммит 49249dc](https://github.com/bhgv/flashVM/commit/49249dcae4f4a3e37ca922d7011d9b3b3e0179d3) проверен в master.

"""
    replace("flashVM/doc/SWF13_3D_PROGRESS.md", "## 0.2587 — R08", en + "## 0.2587 — R08")
    replace("flashVM/doc/SWF13_3D_PROGRESS.ru.md", "## 0.2587 — R08", ru + "## 0.2587 — R08")
    en = """| L121 / 0.2587 | [CI 51996753459](https://github.com/bhgv/flashVM/actions/runs/51996753459): four profiles and publication succeeded. | 39 native JIT entries per ShaderData variant, 5 per GC variant, SWF9 rejected; six PBJ native tests/tutorials, 5/5 FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit, SDL 2/2 per CPU. [Master commit](https://github.com/bhgv/flashVM/commit/49249dcae4f4a3e37ca922d7011d9b3b3e0179d3). |
| L124 / 0.2588 candidate | [Second CI](https://github.com/bhgv/flashVM/actions/runs/51999705161) compiled and exercised both engines; byte trace detected swapped byte-word helper arguments, Vector trace matched. | Corrected little-endian flag and bits argument order; keep the exact regression trace. |
| L123 / 0.2588 candidate | [First CI](https://github.com/bhgv/flashVM/actions/runs/51999164765) passed standalone C and help but native C++ compilation lacked the explicit error-channel declaration. | Added host_bindings.hpp to both ShaderJob translation units; repeat all profiles. |
| L122 / 0.2588 | Synchronous finite raw ShaderJob, ByteArray and Vector.<Number>, coordinate centers and exact numeric arrays. | No BitmapData target, async start/events, filter/fill, textures, matrix, int/bool, nonfinite execution or complete historical target/rounding comparisons. [Contract](AVM2_SWF10_SHADER_JOB.md). |

"""
    ru = """| L121 / 0.2587 | [CI 51996753459](https://github.com/bhgv/flashVM/actions/runs/51996753459): четыре профиля и публикация прошли. | 39 нативных входов JIT на вариант ShaderData, 5 на GC-вариант, SWF9 отклонён; шесть нативных тестов/уроков PBJ, 5/5 FTE, 18/18 AVM2 (пять Flex отключены), 217/217 текста на text-jit, SDL 2/2 на архитектуру. [Коммит master](https://github.com/bhgv/flashVM/commit/49249dcae4f4a3e37ca922d7011d9b3b3e0179d3). |
| L124 / 0.2588 кандидат | [Второй CI](https://github.com/bhgv/flashVM/actions/runs/51999705161) собрал и запустил оба движка; трасса байтов обнаружила перестановку аргументов помощника, трасса Vector совпала. | Исправлен порядок флага LE и bits; точная регрессионная трасса сохранена. |
| L123 / 0.2588 кандидат | [Первый CI](https://github.com/bhgv/flashVM/actions/runs/51999164765) прошёл отдельный C и справку, но нативная сборка C++ не нашла объявление канала ошибок. | В обе единицы ShaderJob добавлен host_bindings.hpp; повтор всех профилей. |
| L122 / 0.2588 | Синхронный конечный сырой ShaderJob, ByteArray и Vector.<Number>, центры координат и числовые массивы точной арности. | Нет BitmapData-цели, async start/событий, фильтра/заливки, текстур, матриц, int/bool, неконечных вычислений и полного исторического сравнения целей/округления. [Контракт](AVM2_SWF10_SHADER_JOB.ru.md). |

"""
    replace("flashVM/doc/SWF_HOST_LIMITS.md", "## Add an entry", en + "## Add an entry")
    replace("flashVM/doc/SWF_HOST_LIMITS.ru.md", "## Добавление записи", ru + "## Добавление записи")


if __name__ == "__main__":
    main()
