# Трассирующий сборщик мусора FlashVM

## Принцип работы

Каждый [`FVM_Context`](../src/core/runtime.hpp#L343) владеет собственными объектами. Полный проход mark-and-sweep начинается с глобального объекта VM и объектов, закреплённых через [`fvm_gc_pin`](../include/flashvm/gc.h#L60). Обходятся именованные и числовые поля, прототипы и метатаблицы. **Циклические ссылки** между недостижимыми объектами не препятствуют их освобождению.

Автоматическая сборка использует два нативных потока для обхода копии графа
и физического освобождения памяти. Владелец контекста публикует корни и
принимает результат в безопасных точках. Нативный код удерживает объекты
через временные корни или `pin`. [Фоновая сборка](GC_BACKGROUND.ru.md) · [Контракты GC](GC_COMPLETION.ru.md)

## Методы

- [`fvm_gc_pin`](../include/flashvm/gc.h#L60) / [`fvm_gc_unpin`](../include/flashvm/gc.h#L70): удержание внешних ссылок, допускается несколько закреплений.
- [`fvm_gc_collect`](../include/flashvm/gc.h#L54): полный проход, даже если установлен `suspended`.
- [`fvm_gc_mode`](../include/flashvm/gc.h#L43): число от -100 до 100, [`FVM_GC_SUSPENDED`](../include/flashvm/gc.h#L23) или [`FVM_GC_FULL`](../include/flashvm/gc.h#L26) (один полный проход без смены режима).
- [`fvm_gc_state`](../include/flashvm/gc.h#L48): получение сохранённого режима, 0 — normal/default.
- [`fvm_gc_step`](../include/flashvm/gc.h#L116): проверка порога и возможная сборка, не выполняется в suspended.
- [`fvm_gc_object_count`](../include/flashvm/gc.h#L75): количество объектов для диагностики.

Порог равен `1000 - 9*mode` выделений. При `-100` это 1900, при 0 — 1000,
при `100` — 100. Завершившийся фоновый проход списывает долг, зафиксированный
в его начале. Выделения за время прохода учитываются в следующем.

## Метаметод `__gc`

Перед освобождением недостижимого объекта вызывается его нативный обработчик `__gc`, которому передаются `(объект, метатаблица, объект)` и контекст. Обработчик может восстановить достижимость, записав объект в глобальную таблицу. Перед удалением выполняется повторная маркировка. Повторный вызов `__gc` для того же объекта не допускается.

**Ограничения:** Именованные AVM1-финализаторы, release userdata и объект `gc` доступны; см. `GC_COMPLETION.ru.md` и `ACTIONSCRIPT_EXTENSIONS.ru.md`. Указатели C на объекты без `pin` не считаются корнями, после удаления они недействительны.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:343](../src/core/runtime.hpp#L343) |
| `fvm_gc_collect` | function | [include/flashvm/gc.h:54](../include/flashvm/gc.h#L54) |
| `FVM_GC_FULL` | macro / define | [include/flashvm/gc.h:26](../include/flashvm/gc.h#L26) |
| `fvm_gc_mode` | function | [include/flashvm/gc.h:43](../include/flashvm/gc.h#L43) |
| `fvm_gc_object_count` | function | [include/flashvm/gc.h:75](../include/flashvm/gc.h#L75) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../include/flashvm/gc.h#L60) |
| `fvm_gc_state` | function | [include/flashvm/gc.h:48](../include/flashvm/gc.h#L48) |
| `fvm_gc_step` | function | [include/flashvm/gc.h:116](../include/flashvm/gc.h#L116) |
| `FVM_GC_SUSPENDED` | macro / define | [include/flashvm/gc.h:23](../include/flashvm/gc.h#L23) |
| `fvm_gc_unpin` | function | [include/flashvm/gc.h:70](../include/flashvm/gc.h#L70) |
<!-- source-links:end -->
