# Copyright (c) 2026 bhgv
# EN: Apply a deterministic source-only candidate to the previously verified master.
# RU: Применить детерминированный кандидат из исходников к проверенному master.
from pathlib import Path
import shutil
import sys


def replace(path, before, after):
    """EN: Replace exactly one anchor in path; RU: заменить ровно один якорь path."""
    file = Path(path)
    text = file.read_text(encoding="utf-8")
    if text.count(before) != 1:
        raise ValueError(f"{path}: expected one anchor: {before[:80]}")
    file.write_text(text.replace(before, after, 1), encoding="utf-8")


def main():
    """EN: Copy supplied source and update exact navigation anchors.
    RU: Скопировать исходники и обновить проверенные якоря навигации.
    """
    source = Path(sys.argv[1])
    for file in sorted(source.rglob("*")):
        if file.is_file():
            dest = file.relative_to(source)
            if dest.exists():
                raise ValueError(f"unexpected existing new source {dest}")
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(file, dest)
    replace("flashVM/VERSION.txt", "0.2583\n", "0.2584\n")
    for prefix in ("", "flashVM/"):
        for suffix in ("", ".ru"):
            path = prefix + "README" + suffix + ".md"
            replace(path, "**0.2583**", "**0.2584**")
            link = "flashVM/doc/" if prefix == "" else "doc/"
            old = "AVM2_FTE_SPACE_JUSTIFIER" + suffix + ".md)"
            new = "Декодер записей Pixel Bender PBJ" if suffix else "Pixel Bender PBJ record decoder"
            replace(path, old, old + "\n\n[" + new + "](" + link + "PBJ_RECORDS" + suffix + ".md)")
    catalog = "flashVM/examples/README.md"
    anchor = "    - [projective_paint](#example-embedding-projective_paint)"
    replace(catalog, anchor, "    - [pbj_records](#example-embedding-pbj_records) — <small><em>C90: каталог записей PBJ / PBJ record directory</em></small>\n" + anchor)
    anchor = '<a id="example-embedding-projective_paint"></a>'
    replace(catalog, anchor, """<a id="example-embedding-pbj_records"></a>
#### pbj_records

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_records/README.md) / [RU](embedding/pbj_records/README.ru.md).

Формирует две записи PBJ в памяти, читает неизменяемый каталог и освобождает владеющий объект. Builds two PBJ records in memory, reads their immutable directory and releases the owner. Без исполнения шейдера / no shader execution.

[main.c](embedding/pbj_records/main.c), [PBJ API](../doc/PBJ_RECORDS.md) / [RU](../doc/PBJ_RECORDS.ru.md).

[К оглавлению](#оглавление).

""" + anchor)
    anchor = "- [projective_paint — embedding/projective_paint](#example-embedding-projective_paint)"
    replace(catalog, anchor, "- [pbj_records — embedding/pbj_records](#example-embedding-pbj_records)\n" + anchor)

    en = """## 0.2584 — R08 · Bounded Pixel Bender record decoder

[Native PBJ C90](PBJ_RECORDS.md): immutable input copy, counted record directory, metadata ownership, bounded IF nesting, complete texture references, explicit unknown-opcode/type rejection. NOP framing differs between reference implementations; unsupported until independent evidence. Source-built native probes and tutorial; semantic validation, shader evaluator and AS/JIT API binding remain open. Local executor unavailable, so the reused source-only CI branch is the reproducible source candidate; no binary artifact or new branch.

[CI 51986197944](https://github.com/bhgv/flashVM/actions/runs/51986197944) verified 0.2583: four profiles, 5/5 focused, 18/18 AVM2 (five Flex disabled), 217/217 text per text-jit, two SDL probes per CPU. Both variants of SpaceJustifier 9 native JIT entries, DeviceMetricsMovie 29, zero interpreter entries. [Commit 9b329fd](https://github.com/bhgv/flashVM/commit/9b329fd55c690aebcb6e5a7269308c73c0274f55) verified in master.

"""
    ru = """## 0.2584 — R08 · Ограниченный декодер записей Pixel Bender

[Нативный PBJ C90](PBJ_RECORDS.ru.md): неизменяемая копия входа, каталог записей, владение метаданными, ограниченная вложенность IF, наличие текстур, явный отказ неизвестного кода/типа. Длина NOP различается в справочных реализациях; отказ до независимого подтверждения. Нативные проверки из исходников и туториал; семантическая проверка, исполнение шейдеров и привязка AS/JIT ещё открыты. Локальный исполнитель недоступен, поэтому существующая ветка CI содержит воспроизводимый кандидат из исходников; без бинарных артефактов и новых веток.

[CI 51986197944](https://github.com/bhgv/flashVM/actions/runs/51986197944) подтвердил 0.2583: четыре профиля, 5/5 целевых, 18/18 AVM2 (пять Flex отключены), 217/217 текстовых проверок на каждом text-jit, два SDL-теста на процессор. Оба варианта SpaceJustifier — 9 нативных входов JIT, DeviceMetricsMovie — 29, ноль в интерпретаторе. [Коммит 9b329fd](https://github.com/bhgv/flashVM/commit/9b329fd55c690aebcb6e5a7269308c73c0274f55) проверен в master.

"""
    replace("flashVM/doc/SWF13_3D_PROGRESS.md", "## 0.2583 — R08", en + "## 0.2583 — R08")
    replace("flashVM/doc/SWF13_3D_PROGRESS.ru.md", "## 0.2583 — R08", ru + "## 0.2583 — R08")

    en = """| L110 / 0.2583 | CI 51986197944: all four profiles and publication succeeded; five Flex tests disabled. | 5/5, 18/18, 217/217 per text-jit, 9 JIT entries for SpaceJustifier and 29 for DeviceMetricsMovie; [commit](https://github.com/bhgv/flashVM/commit/9b329fd55c690aebcb6e5a7269308c73c0274f55) verified. |
| L111 / 0.2584 | Local exec-server disconnected (409 environment_offline), repository/CI available. | Reuse existing source-only CI branch with reproducible candidate; local checkout, patch backup and historical Player checks pending. |
| L112 / 0.2584 | PBJ record framing only; NOP width differs between public parsers. | Explicit refusal for NOP/unknown types, 1 MiB input, 65536 record and 64 IF limits. Independent compiler corpus, semantic register validation, evaluator and AS/JIT bindings pending. [Contract](PBJ_RECORDS.md). |
| L113 / 0.2584 | Initial CI 51989330401 prepared the candidate, passed native sanitizer and global help, but a malformed CTest selection in the staging workflow stopped all four builds before regression execution; publication skipped. | Correct the workflow command and rerun all checks; no source compatibility failure inferred. |

"""
    ru = """| L110 / 0.2583 | CI 51986197944: четыре профиля и публикация прошли; пять тестов Flex отключены. | 5/5, 18/18, 217/217 на text-jit, 9 входов JIT SpaceJustifier и 29 DeviceMetricsMovie; [коммит](https://github.com/bhgv/flashVM/commit/9b329fd55c690aebcb6e5a7269308c73c0274f55) проверен. |
| L111 / 0.2584 | Локальный exec-server отключён (409 environment_offline), репозиторий/CI доступны. | Использовать прежнюю ветку CI с воспроизводимым кандидатом; локальная копия, резервный patch и исторический Player ожидают проверки. |
| L112 / 0.2584 | Только границы записей PBJ; длина NOP различается в публичных парсерах. | Явный отказ NOP/неизвестных типов, предел 1 МиБ, 65 536 записей и 64 IF. Независимый корпус компилятора, семантика регистров, исполнитель и привязки AS/JIT ожидают реализации. [Контракт](PBJ_RECORDS.ru.md). |
| L113 / 0.2584 | Начальный CI 51989330401 подготовил кандидат, прошёл санитайзеры и глобальную справку, но неверный отбор CTest в сценарии CI остановил четыре сборки до регрессий; публикация пропущена. | Исправить команду сценария и повторить все проверки; сбой совместимости исходников не установлен. |

"""
    replace("flashVM/doc/SWF_HOST_LIMITS.md", "## Add an entry", en + "## Add an entry")
    replace("flashVM/doc/SWF_HOST_LIMITS.ru.md", "## Добавление записи", ru + "## Добавление записи")


if __name__ == "__main__":
    main()
