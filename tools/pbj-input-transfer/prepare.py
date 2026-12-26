# Copyright (c) 2026 bhgv
# EN: Reproduce the next ShaderInput texture source candidate from verified master.
# RU: Воспроизвести следующий кандидат текстур ShaderInput из проверенного master.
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
    replace("flashVM/VERSION.txt", "0.2590\n", "0.2591\n")
    for prefix in ("", "flashVM/"):
        for suffix in ("", ".ru"):
            path = prefix + "README" + suffix + ".md"
            replace(path, "**0.2590**", "**0.2591**")
            link = "flashVM/examples/actionscript/" if prefix == "" else "examples/actionscript/"
            old = "PBJ_SAMPLE_PLAN" + suffix + ".md)"
            new = "Текстуры ShaderJob" if suffix else "ShaderJob textures"
            replace(path, old, old + " · [" + new + "](" + link + "swf10_shader_texture/README" + suffix + ".md)")
    catalog = "flashVM/examples/README.md"
    anchor = "    - [swf10_space_justifier](#example-actionscript-swf10_space_justifier)"
    replace(catalog, anchor, "    - [swf10_shader_texture](#example-actionscript-swf10_shader_texture) — <small><em>Текстуры ShaderJob / ShaderJob textures</em></small>\n" + anchor)
    anchor = '<a id="example-actionscript-swf10_space_justifier"></a>'
    replace(catalog, anchor, """<a id="example-actionscript-swf10_shader_texture"></a>
#### swf10_shader_texture

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_texture/README.md) / [RU](actionscript/swf10_shader_texture/README.ru.md).

Выбирает текстуры из BitmapData, ByteArray и Vector, в том числе на месте. Samples BitmapData, ByteArray and Vector textures, including in-place output.

[ShaderTextureMovie.as](actionscript/swf10_shader_texture/ShaderTextureMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_JOB.md) / [RU](../doc/AVM2_SWF10_SHADER_JOB.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [swf10_space_justifier — actionscript/swf10_space_justifier](#example-actionscript-swf10_space_justifier)"
    replace(catalog, anchor, "- [swf10_shader_texture — actionscript/swf10_shader_texture](#example-actionscript-swf10_shader_texture)\n" + anchor)

    en = """## 0.2591 — R08 · Synchronous ShaderInput texture snapshots

[ShaderJob](AVM2_SWF10_SHADER_JOB.md) now snapshots declared ShaderInput BitmapData, little-endian ByteArray and Vector.<Number> sources, including in-place target use, before executing the common sampled C plan/grid. Raw dimensions and finite cells are validated, ByteArray cursor unchanged, memory staging budget shared, nearest/linear with edge clamp. The uniform reader is split from the job runner; no second executor. [Source tutorial](../examples/actionscript/swf10_shader_texture/README.md). Historical premultiplied-alpha/rounding comparisons, async/events and filter/fill remain open.

[CI 52002914073](https://github.com/bhgv/flashVM/actions/runs/52002914073) passed 0.2590: four profiles and publication; 13/13 native PBJ tests/tutorials, all previous native SWF/JIT traces, 5/5 FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit and SDL 2/2 per CPU. Help 8,003 documents, 9,642 language views, 10,896 reachable pages, zero stale links; 27 unchanged legacy exceptions. Commit [9c5d6c1](https://github.com/bhgv/flashVM/commit/9c5d6c118f209934af683e63b0755c089fb3ad0e) verified in master.

"""
    ru = """## 0.2591 — R08 · Синхронные снимки текстур ShaderInput

[ShaderJob](AVM2_SWF10_SHADER_JOB.ru.md) снимает объявленные источники ShaderInput BitmapData, little-endian ByteArray и Vector.<Number>, включая цель на месте, до исполнения общего текстурного C-плана/сетки. Проверяются размеры сырых входов и конечность ячеек, позиция ByteArray сохраняется, бюджет подготовки общий, nearest/linear с прижатием к краю. Чтение параметров выделено из исполнителя; второго исполнителя нет. [Туториал из исходника](../examples/actionscript/swf10_shader_texture/README.ru.md). Исторические сравнения premultiplied alpha/округления, async/события и filter/fill открыты.

[CI 52002914073](https://github.com/bhgv/flashVM/actions/runs/52002914073) подтвердил 0.2590: четыре профиля и публикация; 13/13 нативных PBJ-тестов/уроков, все прежние SWF/JIT-трассы, 5/5 FTE, 18/18 AVM2 (пять Flex отключены), 217/217 текста на text-jit и SDL 2/2 на архитектуру. Справка 8 003 документа, 9 642 языковых представления, 10 896 доступных страниц, ноль устаревших ссылок; 27 неизменённых исторических исключений. Коммит [9c5d6c1](https://github.com/bhgv/flashVM/commit/9c5d6c118f209934af683e63b0755c089fb3ad0e) проверен в master.

"""
    replace("flashVM/doc/SWF13_3D_PROGRESS.md", "## 0.2590 — R08", en + "## 0.2590 — R08")
    replace("flashVM/doc/SWF13_3D_PROGRESS.ru.md", "## 0.2590 — R08", ru + "## 0.2590 — R08")
    en = """| L129 / 0.2590 | [CI 52002914073](https://github.com/bhgv/flashVM/actions/runs/52002914073): four profiles and publication passed. | 13/13 PBJ tests/tutorials; previous SWF/JIT traces, 5/5 FTE, 18/18 AVM2, 217/217 text and SDL 2/2 per CPU. Master [9c5d6c1](https://github.com/bhgv/flashVM/commit/9c5d6c118f209934af683e63b0755c089fb3ad0e). |
| L130 / 0.2591 | Finite synchronously sampled ShaderInput from BitmapData, LE ByteArray and numeric Vector. | All declared textures must bind finite source; historical alpha/rounding, async events, ShaderFilter, ShaderFill and GPU not yet implemented. [Contract](AVM2_SWF10_SHADER_JOB.md). |

"""
    ru = """| L129 / 0.2590 | [CI 52002914073](https://github.com/bhgv/flashVM/actions/runs/52002914073): четыре профиля и публикация прошли. | 13/13 PBJ-тестов/уроков; прежние SWF/JIT-трассы, 5/5 FTE, 18/18 AVM2, 217/217 текста и SDL 2/2 на архитектуру. Master [9c5d6c1](https://github.com/bhgv/flashVM/commit/9c5d6c118f209934af683e63b0755c089fb3ad0e). |
| L130 / 0.2591 | Конечная синхронная выборка ShaderInput из BitmapData, LE ByteArray и числового Vector. | Все объявленные текстуры требуют конечного источника; историческая альфа/округление, async-события, ShaderFilter, ShaderFill и GPU ещё не реализованы. [Контракт](AVM2_SWF10_SHADER_JOB.ru.md). |

"""
    replace("flashVM/doc/SWF_HOST_LIMITS.md", "## Add an entry", en + "## Add an entry")
    replace("flashVM/doc/SWF_HOST_LIMITS.ru.md", "## Добавление записи", ru + "## Добавление записи")


if __name__ == "__main__":
    main()
