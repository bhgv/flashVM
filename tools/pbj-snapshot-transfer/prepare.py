# Copyright (c) 2026 bhgv
# EN: Reproduce the next ShaderFilter assignment snapshot source candidate from verified master.
# RU: Воспроизвести следующий кандидат снимка ShaderFilter из проверенного master.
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
    replace("flashVM/VERSION.txt", "0.2593\n", "0.2594\n")
    for prefix in ("", "flashVM/"):
        for suffix in ("", ".ru"):
            path = prefix + "README" + suffix + ".md"
            replace(path, "**0.2593**", "**0.2594**")
            link = "flashVM/examples/actionscript/" if prefix == "" else "examples/actionscript/"
            old = "swf10_shader_filter_apply/README" + suffix + ".md)"
            new = "Снимок ShaderFilter" if suffix else "ShaderFilter snapshot"
            replace(path, old, old + " · [" + new + "](" + link + "swf10_shader_filter_snapshot/README" + suffix + ".md)")
    catalog = "flashVM/examples/README.md"
    anchor = "    - [swf10_shader_job](#example-actionscript-swf10_shader_job)"
    replace(catalog, anchor, "    - [swf10_shader_filter_snapshot](#example-actionscript-swf10_shader_filter_snapshot) — <small><em>Снимок ShaderFilter / ShaderFilter snapshot</em></small>\n" + anchor)
    anchor = '<a id="example-actionscript-swf10_shader_job"></a>'
    replace(catalog, anchor, """<a id="example-actionscript-swf10_shader_filter_snapshot"></a>
#### swf10_shader_filter_snapshot

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_filter_snapshot/README.md) / [RU](actionscript/swf10_shader_filter_snapshot/README.ru.md).

Проверяет частный снимок программы, параметров и привязок ShaderFilter. Checks the private program, parameter and input-binding snapshot.

[ShaderFilterSnapshotMovie.as](actionscript/swf10_shader_filter_snapshot/ShaderFilterSnapshotMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_FILTER.md) / [RU](../doc/AVM2_SWF10_SHADER_FILTER.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [swf10_shader_job — actionscript/swf10_shader_job](#example-actionscript-swf10_shader_job)"
    replace(catalog, anchor, "- [swf10_shader_filter_snapshot — actionscript/swf10_shader_filter_snapshot](#example-actionscript-swf10_shader_filter_snapshot)\n" + anchor)

    en = """## 0.2594 — R08 · ShaderFilter private assignment snapshot

[ShaderFilter](AVM2_SWF10_SHADER_FILTER.md) preserves the public Shader identity but captures private program state, numeric parameter arrays and image input bindings at assignment, as documented by Adobe. Zero-origin sourceRect uses the whole source regardless of finite rectangle size; destination converts to AS3 signed word. First implicit input is image4. [Source regression](../examples/actionscript/swf10_shader_filter_snapshot/README.md). Nonzero origin, actual extension rendering, display/fill and historical alpha/GPU behavior remain open.

[CI 52007456821](https://github.com/bhgv/flashVM/actions/runs/52007456821) initially rejected 0.2593 due to missing native exception and library slot header includes; no master publication occurred. Corrected [CI 52008041535](https://github.com/bhgv/flashVM/actions/runs/52008041535) passed all four profiles and publication; 15/15 PBJ, 26 native JIT entries in filter SWF per CPU/profile, help 8,015 documents and zero stale links. Commit [5818b9e](https://github.com/bhgv/flashVM/commit/5818b9e370acc2fd3a230fb7dfee25f5bb4d0fcf) verified in master.

"""
    ru = """## 0.2594 — R08 · Частный снимок присваивания ShaderFilter

[ShaderFilter](AVM2_SWF10_SHADER_FILTER.ru.md) сохраняет публичную идентичность Shader, но при присваивании снимает частное состояние программы, массивы численных параметров и привязки изображений, как описано Adobe. sourceRect с нулевым origin использует целый источник независимо от конечного размера прямоугольника; назначение приводится к знаковому слову AS3. Первый неявный вход — image4. [Регрессия из исходника](../examples/actionscript/swf10_shader_filter_snapshot/README.ru.md). Ненулевой origin, реальный вывод расширений, сцена/fill и исторические альфа/GPU открыты.

[CI 52007456821](https://github.com/bhgv/flashVM/actions/runs/52007456821) сначала отклонил 0.2593 из-за недостающих заголовков нативного исключения и ячейки библиотеки; публикации в master не было. Исправленный [CI 52008041535](https://github.com/bhgv/flashVM/actions/runs/52008041535) прошёл все четыре профиля и публикацию; 15/15 PBJ, 26 входов JIT в SWF фильтра на CPU/профиль, справка 8 015 документов и ноль устаревших ссылок. Коммит [5818b9e](https://github.com/bhgv/flashVM/commit/5818b9e370acc2fd3a230fb7dfee25f5bb4d0fcf) проверен в master.

"""
    replace("flashVM/doc/SWF13_3D_PROGRESS.md", "## 0.2593 — R08", en + "## 0.2593 — R08")
    replace("flashVM/doc/SWF13_3D_PROGRESS.ru.md", "## 0.2593 — R08", ru + "## 0.2593 — R08")
    en = """| L135 / 0.2593 | [CI 52007456821](https://github.com/bhgv/flashVM/actions/runs/52007456821) rejected missing includes; corrected [CI 52008041535](https://github.com/bhgv/flashVM/actions/runs/52008041535) passed all four profiles and publication. | No partial publication. Master [5818b9e](https://github.com/bhgv/flashVM/commit/5818b9e370acc2fd3a230fb7dfee25f5bb4d0fcf). |
| L136 / 0.2594 | Private ShaderFilter assignment snapshot and zero-origin whole-source/destination coercion. | First image4 bound implicitly; nonzero origin, raster extensions, scene/fill and historical alpha/GPU remain open. [Contract](AVM2_SWF10_SHADER_FILTER.md). |

"""
    ru = """| L135 / 0.2593 | [CI 52007456821](https://github.com/bhgv/flashVM/actions/runs/52007456821) отклонил недостающие includes; исправленный [CI 52008041535](https://github.com/bhgv/flashVM/actions/runs/52008041535) прошёл четыре профиля и публикацию. | Частичной публикации не было. Master [5818b9e](https://github.com/bhgv/flashVM/commit/5818b9e370acc2fd3a230fb7dfee25f5bb4d0fcf). |
| L136 / 0.2594 | Частный снимок присваивания ShaderFilter, целый источник с нулевым origin и приведение назначения. | Первый image4 привязан неявно; ненулевой origin, растровые расширения, сцена/fill и исторические альфа/GPU открыты. [Контракт](AVM2_SWF10_SHADER_FILTER.ru.md). |

"""
    replace("flashVM/doc/SWF_HOST_LIMITS.md", "## Add an entry", en + "## Add an entry")
    replace("flashVM/doc/SWF_HOST_LIMITS.ru.md", "## Добавление записи", ru + "## Добавление записи")


if __name__ == "__main__":
    main()
