# Copyright (c) 2026 bhgv
# EN: Reproduce the next AVM2 Shader descriptor source candidate from verified master.
# RU: Воспроизвести следующий кандидат описаний Shader из проверенного master.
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
    replace("flashVM/VERSION.txt", "0.2586\n", "0.2587\n")
    for prefix in ("", "flashVM/"):
        for suffix in ("", ".ru"):
            path = prefix + "README" + suffix + ".md"
            replace(path, "**0.2586**", "**0.2587**")
            link = "flashVM/doc/" if prefix == "" else "doc/"
            old = "PBJ_INFO" + suffix + ".md)"
            new = "Описания Shader SWF 10" if suffix else "SWF 10 Shader descriptors"
            replace(path, old, old + " · [" + new + "](" + link + "AVM2_SWF10_SHADER_DATA" + suffix + ".md)")
    catalog = "flashVM/examples/README.md"
    anchor = "    - [swf10_space_justifier](#example-actionscript-swf10_space_justifier)"
    replace(catalog, anchor, "    - [swf10_shader_data](#example-actionscript-swf10_shader_data) — <small><em>Описания PBJ в AS3 / PBJ descriptors in AS3</em></small>\n" + anchor)
    anchor = '<a id="example-actionscript-swf10_space_justifier"></a>'
    replace(catalog, anchor, """<a id="example-actionscript-swf10_shader_data"></a>
#### swf10_shader_data

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_data/README.md) / [RU](actionscript/swf10_shader_data/README.ru.md).

Формирует PBJ в ByteArray и читает управляемые параметры и текстуры. Builds PBJ in ByteArray and reads managed register and texture descriptors.

[ShaderDataMovie.as](actionscript/swf10_shader_data/ShaderDataMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_DATA.md) / [RU](../doc/AVM2_SWF10_SHADER_DATA.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [swf10_space_justifier — actionscript/swf10_space_justifier](#example-actionscript-swf10_space_justifier)"
    replace(catalog, anchor, "- [swf10_shader_data — actionscript/swf10_shader_data](#example-actionscript-swf10_shader_data)\n" + anchor)
    for suffix in ("", ".ru"):
        path = "flashVM/doc/PBJ_INFO" + suffix + ".md"
        paragraph = ("Над этим C API работает [слой описаний AS3 ShaderData](AVM2_SWF10_SHADER_DATA.ru.md).\n\n" if suffix else
                     "The [AS3 ShaderData descriptor layer](AVM2_SWF10_SHADER_DATA.md) uses this C API.\n\n")
        replace(path, "## Declarations" if not suffix else "## Объявления", paragraph + ("## Declarations" if not suffix else "## Объявления"))

    en = """## 0.2587 — R08 · AVM2 Shader data and parameter objects

[Shader descriptors](AVM2_SWF10_SHADER_DATA.md): native SWF 10 Shader, ShaderData, ShaderParameter, ShaderInput and parameter type/precision constants. Common C decoder, managed metadata and values, private byte snapshot, separate public parameter/texture ordinals and transactional byteCode replacement. Real source-built SWF, dynamic names, readonly access, GC and version admission. No ShaderJob/filter/fill execution yet.

[CI 51994440042](https://github.com/bhgv/flashVM/actions/runs/51994440042) passed 0.2586: standalone strict C90 ASan/UBSan, C++98 header, six PBJ native tests/tutorials, pinned float1–4 and shaderdata fixtures, four profiles; 5/5 focused FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit and SDL 2/2 per CPU. Global help 7,967 documents, 9,606 language views, 10,848 reachable pages. Source-only guard: 27 unchanged legacy exceptions. [Commit 5ffa4ba](https://github.com/bhgv/flashVM/commit/5ffa4ba8fa1be87b7d9d17cd436ca100ffcf093b) verified in master.

"""
    ru = """## 0.2587 — R08 · Объекты Shader и параметров AVM2

[Описания Shader](AVM2_SWF10_SHADER_DATA.ru.md): нативные Shader, ShaderData, ShaderParameter, ShaderInput SWF 10 и константы типа/точности. Общий C-декодер, управляемые метаданные и значения, частный снимок байтов, раздельные открытые индексы параметров/текстур, транзакционная замена byteCode. Реальный SWF из исходника, динамические имена, неизменяемые поля, GC и проверка версии. Исполнения ShaderJob/фильтра/заливки пока нет.

[CI 51994440042](https://github.com/bhgv/flashVM/actions/runs/51994440042) подтвердил 0.2586: отдельные строгие C90 ASan/UBSan, заголовок C++98, шесть нативных тестов/уроков PBJ, закреплённые float1–4 и shaderdata, четыре профиля; 5/5 целевых FTE, 18/18 AVM2 (пять Flex отключены), 217/217 текста на text-jit и SDL 2/2 на архитектуру. Справка 7 967 документов, 9 606 языковых представлений, 10 848 доступных страниц. Контроль исходников: 27 неизменённых исторических исключений. [Коммит 5ffa4ba](https://github.com/bhgv/flashVM/commit/5ffa4ba8fa1be87b7d9d17cd436ca100ffcf093b) проверен в master.

"""
    replace("flashVM/doc/SWF13_3D_PROGRESS.md", "## 0.2586 — R08", en + "## 0.2586 — R08")
    replace("flashVM/doc/SWF13_3D_PROGRESS.ru.md", "## 0.2586 — R08", ru + "## 0.2586 — R08")

    en = """| L119 / 0.2586 | [CI 51994440042](https://github.com/bhgv/flashVM/actions/runs/51994440042): preparation, four profiles and publication succeeded. | Six PBJ tests/tutorials and independent float1–4/shaderdata fixtures, 5/5 FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit, SDL 2/2 per CPU. [Master commit](https://github.com/bhgv/flashVM/commit/5ffa4ba8fa1be87b7d9d17cd436ca100ffcf093b). |
| L120 / 0.2587 | Descriptor-only AS3 layer: finite metadata materialization, dynamic descriptors, managed byte snapshot. | No ShaderJob, ShaderFilter, texture sampling, GPU execution, actual precision behavior, nonfinite AS metadata, texture-owned metadata or complete historical reflection/prototypes. [Contract](AVM2_SWF10_SHADER_DATA.md). |

"""
    ru = """| L119 / 0.2586 | [CI 51994440042](https://github.com/bhgv/flashVM/actions/runs/51994440042): подготовка, четыре профиля и публикация прошли. | Шесть тестов/уроков PBJ и независимые float1–4/shaderdata, 5/5 FTE, 18/18 AVM2 (пять Flex отключены), 217/217 текста на text-jit, SDL 2/2 на архитектуру. [Коммит master](https://github.com/bhgv/flashVM/commit/5ffa4ba8fa1be87b7d9d17cd436ca100ffcf093b). |
| L120 / 0.2587 | Слой AS3 только для описаний: конечные метаданные, динамические параметры, управляемый снимок байтов. | Нет ShaderJob, ShaderFilter, отсчётов текстур, исполнения GPU, поведения точности, неконечных AS-метаданных, метаданных владельца-текстуры и полной исторической рефлексии/прототипов. [Контракт](AVM2_SWF10_SHADER_DATA.ru.md). |

"""
    replace("flashVM/doc/SWF_HOST_LIMITS.md", "## Add an entry", en + "## Add an entry")
    replace("flashVM/doc/SWF_HOST_LIMITS.ru.md", "## Добавление записи", ru + "## Добавление записи")


if __name__ == "__main__":
    main()
