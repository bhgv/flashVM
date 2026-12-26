# Copyright (c) 2026 bhgv
# EN: Reproduce the next ShaderFilter geometry source candidate from verified master.
# RU: Воспроизвести следующий кандидат геометрии ShaderFilter из проверенного master.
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
    replace("flashVM/VERSION.txt", "0.2591\n", "0.2592\n")
    for prefix in ("", "flashVM/"):
        for suffix in ("", ".ru"):
            path = prefix + "README" + suffix + ".md"
            replace(path, "**0.2591**", "**0.2592**")
            link = "flashVM/examples/actionscript/" if prefix == "" else "examples/actionscript/"
            old = "swf10_shader_texture/README" + suffix + ".md)"
            new = "Геометрия ShaderFilter" if suffix else "ShaderFilter geometry"
            replace(path, old, old + " · [" + new + "](" + link + "swf10_shader_filter/README" + suffix + ".md)")
    catalog = "flashVM/examples/README.md"
    anchor = "    - [swf10_shader_job](#example-actionscript-swf10_shader_job)"
    replace(catalog, anchor, "    - [swf10_shader_filter](#example-actionscript-swf10_shader_filter) — <small><em>Геометрия ShaderFilter / ShaderFilter geometry</em></small>\n" + anchor)
    anchor = '<a id="example-actionscript-swf10_shader_job"></a>'
    replace(catalog, anchor, """<a id="example-actionscript-swf10_shader_filter"></a>
#### swf10_shader_filter

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_filter/README.md) / [RU](actionscript/swf10_shader_filter/README.ru.md).

Проверяет свойства и границы ShaderFilter. Checks ShaderFilter properties and bounds.

[ShaderFilterMovie.as](actionscript/swf10_shader_filter/ShaderFilterMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_FILTER.md) / [RU](../doc/AVM2_SWF10_SHADER_FILTER.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [swf10_shader_job — actionscript/swf10_shader_job](#example-actionscript-swf10_shader_job)"
    replace(catalog, anchor, "- [swf10_shader_filter — actionscript/swf10_shader_filter](#example-actionscript-swf10_shader_filter)\n" + anchor)
    anchor = "    - [pbj_float](#example-embedding-pbj_float)"
    replace(catalog, anchor, "    - [pbj_filter](#example-embedding-pbj_filter) — <small><em>C90: геометрия фильтра PBJ / PBJ filter geometry</em></small>\n" + anchor)
    anchor = '<a id="example-embedding-pbj_float"></a>'
    replace(catalog, anchor, """<a id="example-embedding-pbj_filter"></a>
#### pbj_filter

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_filter/README.md) / [RU](embedding/pbj_filter/README.ru.md).

Вычисляет расширенный прямоугольник фильтра без растра. Computes extended filter rectangle without a bitmap.

[main.c](embedding/pbj_filter/main.c) · [API EN](../doc/PBJ_FILTER_BOUNDS.md) / [RU](../doc/PBJ_FILTER_BOUNDS.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [pbj_float — embedding/pbj_float](#example-embedding-pbj_float)"
    replace(catalog, anchor, "- [pbj_filter — embedding/pbj_filter](#example-embedding-pbj_filter)\n" + anchor)

    en = """## 0.2592 — R08 · ShaderFilter descriptor and bounds

[ShaderFilter](AVM2_SWF10_SHADER_FILTER.md) is admitted from SWF 10 with managed Shader references and signed extensions. BitmapData.generateFilterRect uses the whole bitmap and the common [C geometry](PBJ_FILTER_BOUNDS.md). [Example](../examples/actionscript/swf10_shader_filter/README.md). Raster and scene application explicitly reject until actual integration; historical extreme wrap remains unverified.

[CI 52004059458](https://github.com/bhgv/flashVM/actions/runs/52004059458) passed 0.2591: four profiles and publication; native SWF 10 texture trace had 14 JIT entries on each CPU/profile and zero interpreter JIT entries. Help 8,005 documents, 9,644 language views, 10,900 reachable pages, zero stale links; 27 unchanged legacy exceptions. Commit [d96c5c3](https://github.com/bhgv/flashVM/commit/d96c5c39178cf2fa160cf05170f15a8a9eba900f) verified in master.

"""
    ru = """## 0.2592 — R08 · Дескриптор и границы ShaderFilter

[ShaderFilter](AVM2_SWF10_SHADER_FILTER.ru.md) доступен с SWF 10, хранит управляемые ссылки Shader и знаковые расширения. BitmapData.generateFilterRect использует размер целого растра и общую [геометрию C](PBJ_FILTER_BOUNDS.ru.md). [Пример](../examples/actionscript/swf10_shader_filter/README.ru.md). Растровое и сценическое применение явно отклоняются до реальной интеграции; исторический wrap крайних значений не проверен.

[CI 52004059458](https://github.com/bhgv/flashVM/actions/runs/52004059458) подтвердил 0.2591: четыре профиля и публикация; нативная SWF 10 трасса текстур имела 14 входов JIT на CPU/профиль и ноль входов JIT в интерпретаторе. Справка 8 005 документов, 9 644 языковых представления, 10 900 доступных страниц, ноль устаревших ссылок; 27 неизменённых исторических исключений. Коммит [d96c5c3](https://github.com/bhgv/flashVM/commit/d96c5c39178cf2fa160cf05170f15a8a9eba900f) проверен в master.

"""
    replace("flashVM/doc/SWF13_3D_PROGRESS.md", "## 0.2591 — R08", en + "## 0.2591 — R08")
    replace("flashVM/doc/SWF13_3D_PROGRESS.ru.md", "## 0.2591 — R08", ru + "## 0.2591 — R08")
    en = """| L131 / 0.2591 | [CI 52004059458](https://github.com/bhgv/flashVM/actions/runs/52004059458): four profiles and publication passed. | 14 real JIT entries in texture SWF per CPU/profile, zero in interpreter. Master [d96c5c3](https://github.com/bhgv/flashVM/commit/d96c5c39178cf2fa160cf05170f15a8a9eba900f). |
| L132 / 0.2592 | ShaderFilter descriptor and generateFilterRect geometry. | Raster and scene shader application explicitly unavailable; historical extreme wrapping unverified. [Contract](AVM2_SWF10_SHADER_FILTER.md). |

"""
    ru = """| L131 / 0.2591 | [CI 52004059458](https://github.com/bhgv/flashVM/actions/runs/52004059458): четыре профиля и публикация прошли. | 14 реальных входов JIT в SWF текстур на CPU/профиль, ноль в интерпретаторе. Master [d96c5c3](https://github.com/bhgv/flashVM/commit/d96c5c39178cf2fa160cf05170f15a8a9eba900f). |
| L132 / 0.2592 | Дескриптор ShaderFilter и геометрия generateFilterRect. | Растровое и сценическое применение шейдера явно недоступно; исторический wrap крайних значений не проверен. [Контракт](AVM2_SWF10_SHADER_FILTER.ru.md). |

"""
    replace("flashVM/doc/SWF_HOST_LIMITS.md", "## Add an entry", en + "## Add an entry")
    replace("flashVM/doc/SWF_HOST_LIMITS.ru.md", "## Добавление записи", ru + "## Добавление записи")


if __name__ == "__main__":
    main()
