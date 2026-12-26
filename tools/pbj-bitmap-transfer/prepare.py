# Copyright (c) 2026 bhgv
# EN: Reproduce the next BitmapData ShaderJob source candidate from verified master.
# RU: Воспроизвести следующий кандидат ShaderJob для BitmapData из проверенного master.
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
    replace("flashVM/VERSION.txt", "0.2588\n", "0.2589\n")
    for prefix in ("", "flashVM/"):
        for suffix in ("", ".ru"):
            path = prefix + "README" + suffix + ".md"
            replace(path, "**0.2588**", "**0.2589**")
            link = "flashVM/doc/" if prefix == "" else "doc/"
            old = "AVM2_SWF10_SHADER_JOB" + suffix + ".md)"
            new = "RGBA8 из PBJ" if suffix else "PBJ RGBA8 conversion"
            replace(path, old, old + " · [" + new + "](" + link + "FVM_PBJ_FLOAT_RGBA8" + suffix + ".md)")
    catalog = "flashVM/examples/README.md"
    anchor = "    - [swf10_shader_data](#example-actionscript-swf10_shader_data)"
    replace(catalog, anchor, "    - [swf10_shader_bitmap](#example-actionscript-swf10_shader_bitmap) — <small><em>ShaderJob в BitmapData / ShaderJob into BitmapData</em></small>\n" + anchor)
    anchor = '<a id="example-actionscript-swf10_shader_data"></a>'
    replace(catalog, anchor, """<a id="example-actionscript-swf10_shader_bitmap"></a>
#### swf10_shader_bitmap

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_bitmap/README.md) / [RU](actionscript/swf10_shader_bitmap/README.ru.md).

Формирует PBJ и выводит ShaderJob в прозрачный и непрозрачный растр. Builds PBJ and runs ShaderJob into transparent and opaque bitmaps.

[ShaderBitmapMovie.as](actionscript/swf10_shader_bitmap/ShaderBitmapMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_JOB.md) / [RU](../doc/AVM2_SWF10_SHADER_JOB.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [swf10_shader_data — actionscript/swf10_shader_data](#example-actionscript-swf10_shader_data)"
    replace(catalog, anchor, "- [swf10_shader_bitmap — actionscript/swf10_shader_bitmap](#example-actionscript-swf10_shader_bitmap)\n" + anchor)
    index = Path(catalog).read_text(encoding="utf-8")
    anchor = next(line for line in index.splitlines() if line.startswith("    - [pbj_records](#example-embedding-pbj_records)"))
    replace(catalog, anchor, anchor + "\n    - [pbj_rgba](#example-embedding-pbj_rgba) — <small><em>C90: преобразование цвета PBJ / PBJ color conversion</em></small>")
    anchor = '<a id="example-embedding-projective_paint"></a>'
    replace(catalog, anchor, """<a id="example-embedding-pbj_rgba"></a>
#### pbj_rgba

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_rgba/README.md) / [RU](embedding/pbj_rgba/README.ru.md).

Преобразует нормированные RGB-отсчёты в RGBA8. Converts normalized RGB samples to RGBA8.

[main.c](embedding/pbj_rgba/main.c) · [C API EN](../doc/FVM_PBJ_FLOAT_RGBA8.md) / [RU](../doc/FVM_PBJ_FLOAT_RGBA8.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    replace(catalog, "- [pbj_records — embedding/pbj_records](#example-embedding-pbj_records)", "- [pbj_records — embedding/pbj_records](#example-embedding-pbj_records)\n- [pbj_rgba — embedding/pbj_rgba](#example-embedding-pbj_rgba)")

    en = """## 0.2589 — R08 · Common normalized RGBA8 and ShaderJob BitmapData

[fvm_pbj_float_rgba8](FVM_PBJ_FLOAT_RGBA8.md) converts a complete finite float3/4 grid into straight RGBA8 with clamp and half-up quantization, exact shapes and transactional validation. [ShaderJob](AVM2_SWF10_SHADER_JOB.md) now uses live BitmapData dimensions and existing alpha-rounding and presentation, while raw targets keep their numeric arities. Wrong bitmap arity raises #2162, invalid target #2004, disposed bitmap #2015. The source-built movie covers float3/4 target, dimensions, opacity and errors. Wider historical alpha/rounding comparisons are still pending.

[CI 52000305492](https://github.com/bhgv/flashVM/actions/runs/52000305492) passed 0.2588: all four profiles, 13 native JIT entries per ShaderJob variant on x86-64/ARM64, SWF9 rejected; 8/8 native PBJ tests/tutorials, pinned float1–4/shaderdata fixtures, 5/5 FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit and SDL 2/2 per CPU. Help 7,981 documents, 9,620 language views, 10,868 reachable pages and zero stale links. 27 unchanged legacy exceptions. Commit [7af2b41](https://github.com/bhgv/flashVM/commit/7af2b410862b04aa5dc96cff25a70e426ca51faf) verified in master.

"""
    ru = """## 0.2589 — R08 · Общий нормированный RGBA8 и BitmapData ShaderJob

[fvm_pbj_float_rgba8](FVM_PBJ_FLOAT_RGBA8.ru.md) преобразует завершённую конечную сетку float3/4 в прямой RGBA8 с ограничением и округлением половин вверх, точными размерами и транзакционной проверкой. [ShaderJob](AVM2_SWF10_SHADER_JOB.ru.md) использует размеры живого BitmapData и существующие правила округления по альфе и вывода; сырые цели сохраняют числовые арности. Неверная растровая арность выдаёт #2162, неверная цель #2004, освобождённый растр #2015. Фильм из исходника проверяет float3/4, размеры, прозрачность и ошибки. Широкое историческое сравнение альфы/округления ещё открыто.

[CI 52000305492](https://github.com/bhgv/flashVM/actions/runs/52000305492) подтвердил 0.2588: четыре профиля, 13 нативных входов JIT на вариант ShaderJob на x86-64/ARM64, SWF9 отклонён; 8/8 нативных PBJ-тестов/уроков, закреплённые float1–4/shaderdata, 5/5 FTE, 18/18 AVM2 (пять Flex отключены), 217/217 текста на text-jit и SDL 2/2 на архитектуру. Справка 7 981 документ, 9 620 языковых представлений, 10 868 доступных страниц, ноль устаревших ссылок. 27 неизменённых исторических исключений. Коммит [7af2b41](https://github.com/bhgv/flashVM/commit/7af2b410862b04aa5dc96cff25a70e426ca51faf) проверен в master.

"""
    replace("flashVM/doc/SWF13_3D_PROGRESS.md", "## 0.2588 — R08", en + "## 0.2588 — R08")
    replace("flashVM/doc/SWF13_3D_PROGRESS.ru.md", "## 0.2588 — R08", ru + "## 0.2588 — R08")
    en = """| L125 / 0.2588 | [CI 52000305492](https://github.com/bhgv/flashVM/actions/runs/52000305492), all profiles and publication succeeded. | 13 native entries per ShaderJob variant; eight PBJ tests/tutorials, 5/5 FTE, 18/18 AVM2, 217/217 text and SDL 2/2 per CPU. Master [7af2b41](https://github.com/bhgv/flashVM/commit/7af2b410862b04aa5dc96cff25a70e426ca51faf). |
| L126 / 0.2589 | BitmapData target with finite float3/4 CPU profile, explicit shape and error checks. | No texture sampling, shader filter/fill, async event delivery, general GPU parity or historical color-rounding agreement. [Contract](AVM2_SWF10_SHADER_JOB.md). |

"""
    ru = """| L125 / 0.2588 | [CI 52000305492](https://github.com/bhgv/flashVM/actions/runs/52000305492), четыре профиля и публикация прошли. | 13 нативных входов на вариант ShaderJob; восемь PBJ-тестов/уроков, 5/5 FTE, 18/18 AVM2, 217/217 текста и SDL 2/2 на архитектуру. Master [7af2b41](https://github.com/bhgv/flashVM/commit/7af2b410862b04aa5dc96cff25a70e426ca51faf). |
| L126 / 0.2589 | Цель BitmapData в конечном CPU-профиле float3/4, явная проверка размеров и ошибок. | Нет отсчётов текстуры, shader filter/fill, async-событий, общей точности GPU или исторического совпадения округления цветов. [Контракт](AVM2_SWF10_SHADER_JOB.ru.md). |

"""
    replace("flashVM/doc/SWF_HOST_LIMITS.md", "## Add an entry", en + "## Add an entry")
    replace("flashVM/doc/SWF_HOST_LIMITS.ru.md", "## Добавление записи", ru + "## Добавление записи")


if __name__ == "__main__":
    main()
