# fvm_runtime_create_with_compute

[English](FVM_RUNTIME_CREATE_WITH_COMPUTE.md) · [Устройство адаптера](COMPUTE_PROVIDER.ru.md)

```c
#include "flashvm/compute_provider.h"
FVM_Result fvm_runtime_create_with_compute(const FVM_Config *config,
    const FVM_ComputeProvider *provider, FVM_Runtime **out_runtime);
```

Создать среду с обычной настройкой и необязательными доверенными callbacks
ускорителя хоста. config и out_runtime обязательны. provider указывает на
таблицу точного struct_size, биты HOST_FFT/HOST_DMA, обязательный probe,
соответствующий callback и порог 0..1048576 байт (ниже 65536 применяется
65536). Неизвестные биты, отсутствующий обязательный callback, неверный
размер возвращают [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Как в обычном create, неподдержанные
config features — [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48); нехватка памяти среды — [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46).
При отказе всех ускорителей рабочая среда может быть возвращена.
При ошибке out_runtime обнуляется. При успехе среда принадлежит вызывающему,
уничтожить после контекстов.

Таблица копируется; userdata заимствуется у хоста на срок жизни среды.
Probe исполняется до возврата среды; FFT и копии могут выполняться на разных
потоках владельцев. Callbacks синхронны, потокобезопасны или явно отказывают,
без повторного входа VM или исключений, буферы не сохраняют. Стартовые
числовые и память-тесты исполняют реальные callbacks до допуска;
при отказе fallback, не ошибка сценария. Из одного утверждения хоста
не следует наличие аппаратуры или прав.

[Контракты таблицы/FFT/DMA](COMPUTE_PROVIDER.ru.md) и
[compute_provider.cpp](../tests/compute_provider.cpp). Объявление:
[compute_provider.h](../include/flashvm/compute_provider.h).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ComputeProvider` | struct | [include/flashvm/compute_provider.h:52](../include/flashvm/compute_provider.h#L52) |
| `FVM_Config` | struct | [include/flashvm/flashvm.h:55](../include/flashvm/flashvm.h#L55) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Runtime` | struct | [src/core/runtime.hpp:286](../src/core/runtime.hpp#L286) |
| `fvm_runtime_create_with_compute` | function | [include/flashvm/compute_provider.h:72](../include/flashvm/compute_provider.h#L72) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
