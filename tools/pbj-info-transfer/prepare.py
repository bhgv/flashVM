# Copyright (c) 2026 bhgv
# EN: Reproduce the next PBJ metadata source candidate from verified master.
# RU: Воспроизвести следующий кандидат метаданных PBJ из проверенного master.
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
    # EN: Refactor the existing decoder only from the known base.
    # RU: Изменить существующий декодер только из известной базы.
    decoder = Path("flashVM/src/capi/pbj_float_decode.c")
    if "PBJF_BINARY32_SIGN" not in decoder.read_text(encoding="utf-8"):
        raise ValueError("unexpected PBJ decoder base")
    shutil.copyfile(source.parent / "decode.c", decoder)
    replace("flashVM/VERSION.txt", "0.2585\n", "0.2586\n")
    for prefix in ("", "flashVM/"):
        for suffix in ("", ".ru"):
            path = prefix + "README" + suffix + ".md"
            replace(path, "**0.2585**", "**0.2586**")
            link = "flashVM/doc/" if prefix == "" else "doc/"
            old = "PBJ_FLOAT_PLAN" + suffix + ".md)"
            new = "Типизированные метаданные Pixel Bender" if suffix else "Pixel Bender typed metadata"
            replace(path, old, old + " · [" + new + "](" + link + "PBJ_INFO" + suffix + ".md)")
    catalog = "flashVM/examples/README.md"
    anchor = "    - [pbj_records](#example-embedding-pbj_records)"
    replace(catalog, anchor, "    - [pbj_info](#example-embedding-pbj_info) — <small><em>C90: типизированные метаданные PBJ / typed PBJ metadata</em></small>\n" + anchor)
    anchor = '<a id="example-embedding-pbj_records"></a>'
    replace(catalog, anchor, """<a id="example-embedding-pbj_info"></a>
#### pbj_info

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_info/README.md) / [RU](embedding/pbj_info/README.ru.md).

Формирует PBJ с параметром gain и метаданными defaultValue, читает тип и значение через C API. Builds PBJ with gain and defaultValue metadata, reads type and value through C API.

[main.c](embedding/pbj_info/main.c), [Metadata API](../doc/PBJ_INFO.md) / [RU](../doc/PBJ_INFO.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [pbj_records — embedding/pbj_records](#example-embedding-pbj_records)"
    replace(catalog, anchor, "- [pbj_info — embedding/pbj_info](#example-embedding-pbj_info)\n" + anchor)
    for suffix in ("", ".ru"):
        path = "flashVM/doc/PBJ_RECORDS" + suffix + ".md"
        anchor = "## C ABI"
        paragraph = ("[Типизированные параметры и метаданные](PBJ_INFO.ru.md) над этим декодером.\n\n" if suffix else
                     "[Typed parameters and metadata](PBJ_INFO.md) above this decoder.\n\n")
        replace(path, anchor, paragraph + anchor)

    for suffix in ("", ".ru"):
        path = "flashVM/doc/PBJ_FLOAT_PLAN" + suffix + ".md"
        paragraph = ("Общее [преобразование binary32](FVM_PBJ_BINARY32_NUMBER.ru.md) используется и в декодере конечного float-плана, и при чтении [метаданных PBJ](PBJ_INFO.ru.md).\n\n" if suffix else
                     "The shared [binary32 conversion](FVM_PBJ_BINARY32_NUMBER.md) is used by the finite float plan decoder and [PBJ metadata](PBJ_INFO.md).\n\n")
        replace(path, "## API", paragraph + "## API")

    en = """## 0.2586 — R08 · Typed PBJ descriptors and metadata

[Metadata](PBJ_INFO.md): C90 queries for parameter/texture names, wire type, register bank and channel mask, metadata owner and typed numeric or raw text values. Preserve all sixteen wire types and exact binary32 bits (including nonfinite payloads). Share finite conversion with the CPU-plan decoder; views are borrowed from the immutable record owner. Source-generated native test and example, pinned independent shaderdata fixture. AS ShaderData and JIT access are not implemented by this layer.

[CI 51991583868](https://github.com/bhgv/flashVM/actions/runs/51991583868) passed 0.2585: four profiles, 4/4 PBJ tests/tutorials and independent float1–4 fixtures, 5/5 focused FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit and SDL 2/2 per CPU. Native 29 DeviceMetrics and 9 SpaceJustifier entries per variant, no interpreter fallback. Global help 7,955 source documents, 9,594 language views and 10,834 reachable pages. [Commit eaf9a98](https://github.com/bhgv/flashVM/commit/eaf9a98c897d7b8f2ffae69e3ffe17198be72f88) verified in master.

"""
    ru = """## 0.2586 — R08 · Типизированные дескрипторы и метаданные PBJ

[Метаданные](PBJ_INFO.ru.md): C90-запросы имён параметров/текстур, типа, банка регистров и маски каналов, владельца метаданных и типизированных числовых или текстовых значений. Все шестнадцать типов формата и точные биты binary32 (включая неконечные значения). Общее конечное преобразование с декодером CPU-плана; представления заимствуются у неизменяемого владельца записей. Нативный тест и пример из исходников, закреплённая независимая фикстура shaderdata. AS ShaderData и вызовы из JIT этот слой не реализует.

[CI 51991583868](https://github.com/bhgv/flashVM/actions/runs/51991583868) подтвердил 0.2585: четыре профиля, 4/4 PBJ-тестов/уроков и независимые фикстуры float1–4, 5/5 целевых FTE, 18/18 AVM2 (пять Flex отключены), 217/217 текста на text-jit и SDL 2/2 на архитектуру. 29 нативных входов DeviceMetrics и 9 SpaceJustifier на вариант, без fallback в интерпретатор. Справка 7 955 документов, 9 594 языковых представления, 10 834 доступные страницы. [Коммит eaf9a98](https://github.com/bhgv/flashVM/commit/eaf9a98c897d7b8f2ffae69e3ffe17198be72f88) проверен в master.

"""
    replace("flashVM/doc/SWF13_3D_PROGRESS.md", "## 0.2585 — R08", en + "## 0.2585 — R08")
    replace("flashVM/doc/SWF13_3D_PROGRESS.ru.md", "## 0.2585 — R08", ru + "## 0.2585 — R08")

    en = """| L116 / 0.2585 | [CI 51991583868](https://github.com/bhgv/flashVM/actions/runs/51991583868): preparation, four profiles, publication passed. | 4/4 PBJ, independent float1–4, 5/5 FTE, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit and SDL 2/2 per CPU. [Master commit](https://github.com/bhgv/flashVM/commit/eaf9a98c897d7b8f2ffae69e3ffe17198be72f88). |
| L117 / 0.2586 | Local executor returned environment_offline; source-only CI candidate in the existing preparation branch. | Local patch backup and local tests pending executor reconnection; CI builds independently from pinned master. No binary artifacts uploaded. |
| L118 / 0.2586 | Typed PBJ descriptors expose borrowed raw names/text and raw exact binary32 words; finite conversion explicitly rejects nonfinite. | AS ShaderData, ShaderParameter, ShaderInput, ShaderJob, ShaderFilter, texture sampling and native JIT bindings remain pending. [Contract](PBJ_INFO.md). |

"""
    ru = """| L116 / 0.2585 | [CI 51991583868](https://github.com/bhgv/flashVM/actions/runs/51991583868): подготовка, четыре профиля, публикация прошли. | 4/4 PBJ, независимые float1–4, 5/5 FTE, 18/18 AVM2 (пять Flex отключены), 217/217 текста на text-jit и SDL 2/2 на архитектуру. [Коммит master](https://github.com/bhgv/flashVM/commit/eaf9a98c897d7b8f2ffae69e3ffe17198be72f88). |
| L117 / 0.2586 | Локальный исполнитель вернул environment_offline; кандидат только из исходников в существующей подготовительной ветке. | Локальный патч и локальные тесты отложены до восстановления исполнителя; CI независимо собирает из закреплённого master. Бинарные артефакты не выгружались. |
| L118 / 0.2586 | Типизированные дескрипторы PBJ возвращают заимствованные исходные имена/строки и точные слова binary32; конечное преобразование отклоняет неконечные значения. | AS ShaderData, ShaderParameter, ShaderInput, ShaderJob, ShaderFilter, текстуры и привязки нативного JIT остаются открытыми. [Контракт](PBJ_INFO.ru.md). |

"""
    replace("flashVM/doc/SWF_HOST_LIMITS.md", "## Add an entry", en + "## Add an entry")
    replace("flashVM/doc/SWF_HOST_LIMITS.ru.md", "## Добавление записи", ru + "## Добавление записи")


if __name__ == "__main__":
    main()
