# Режимы GC

- `0`: обычный порог — 1000 выделений.
- `-100`: порог 1900; `100`: порог 100.
- `101` ([`FVM_GC_SUSPENDED`](../include/flashvm/gc.h#L23)): автоматические шаги не выполняются.
- `102` ([`FVM_GC_FULL`](../include/flashvm/gc.h#L26)): один принудительный проход без смены режима.

При достижении порога безопасные точки AVM1, JIT и плеера запускают
[фоновую сборку](GC_BACKGROUND.ru.md). Явный
[`fvm_gc_step`](../include/flashvm/gc.h#L116) проверяет порог и выполняет
синхронный проход, если он достигнут. Он возвращает число собранных за этот
вызов объектов. Полная сборка (включая приостановленный режим)
ждёт сигнал своего пакета нативного освобождения; проверка живых ссылок
и произвольные колбэки остаются у владельца. Отказ запуска потоков или
выделения пакета возвращает OUT_OF_MEMORY.
[Ручное освобождение](GC_BACKGROUND.ru.md#ручное-освобождение-03183).
Выделения включают объекты и буферы трассируемых строк.
Тот же порог сравнивается с отдельным счётчиком возможных потерь ссылок на
объекты; ни один счётчик не является периодом таймера.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GC_FULL` | macro / define | [include/flashvm/gc.h:26](../include/flashvm/gc.h#L26) |
| `fvm_gc_step` | function | [include/flashvm/gc.h:116](../include/flashvm/gc.h#L116) |
| `FVM_GC_SUSPENDED` | macro / define | [include/flashvm/gc.h:23](../include/flashvm/gc.h#L23) |
<!-- source-links:end -->
