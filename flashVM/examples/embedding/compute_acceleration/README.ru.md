# Ускорение вычислений CPU и копирование блоков (C89)

[English](README.md) · [Исходник](main.c) · [Устройство](../../../doc/COMPUTE_ACCELERATION.ru.md)

Собрать VM с `FVM_BUILD_EXAMPLES=ON`, затем:

```sh
cmake --build . --target flashvm_examples_embedding_compute_acceleration_main
./flashvm_examples_embedding_compute_acceleration_main
```

Пример создаёт среду без контекста, окна и аудиоустройств. Печатает
числовые backend FFT и копирования, проверяет 1024 байта раздельной копии и
перекрывающееся перемещение. Результат зависит от CPU/ОС и ограниченного
замера при старте; например FFT 2 / copy 0 у AVX2 с более быстрой libc.
Значение 0 не означает отсутствие SIMD в libc. Код выхода 0 — обе копии
совпадают; DMA/GPU этим не подтверждаются.

| Функция | Контракт |
| --- | --- |
| [fvm_runtime_acceleration](../../../doc/FVM_RUNTIME_ACCELERATION.ru.md) | Прочитать неизменный CPU backend FFT. Заимствует живую среду, пишет результат только при успехе, без выделений. |
| [fvm_runtime_copy_backend](../../../doc/FVM_RUNTIME_COPY_BACKEND.ru.md) | Прочитать выбор при запуске. Срок жизни тот же; 0 означает libc. |
| [fvm_runtime_copy_bytes](../../../doc/FVM_RUNTIME_COPY_BYTES.ru.md) | Синхронно копировать доступные диапазоны владельца как memmove; при нулевом размере допустим null, перекрытие через libc. |

Уничтожить среду после всех запросов и переносов. SDK устройств не нужен.
[Отдельные аппаратные адаптеры](../../../doc/COMPUTE_PROVIDER.ru.md): пример читает также [fvm_runtime_compute_info](../../../doc/FVM_RUNTIME_COMPUTE_INFO.ru.md), копирующую неизменные биты допуска и маску FFT. Нулевая маска не подтверждает GPU/DMA.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_runtime_acceleration` | function | [include/flashvm/acceleration.h:26](../../../include/flashvm/acceleration.h#L26) |
| `fvm_runtime_compute_info` | function | [include/flashvm/compute_provider.h:82](../../../include/flashvm/compute_provider.h#L82) |
| `fvm_runtime_copy_backend` | function | [include/flashvm/acceleration.h:33](../../../include/flashvm/acceleration.h#L33) |
| `fvm_runtime_copy_bytes` | function | [include/flashvm/acceleration.h:44](../../../include/flashvm/acceleration.h#L44) |
<!-- source-links:end -->
