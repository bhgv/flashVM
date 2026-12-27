# Дополнительные аппаратные адаптеры FFT и DMA

[English](COMPUTE_PROVIDER.md) · [Резерв CPU](COMPUTE_ACCELERATION.ru.md) · [Пример C89](../examples/embedding/compute_acceleration/README.ru.md)

Обычная среда после выбора CPU автоматически проверяет системный загрузчик
OpenCL. Наличие библиотеки не означает наличие устройства. Адаптер перебирает
до восьми платформ и шестнадцати GPU/accelerator на платформу (без CPU),
проверяет доступность компилятора, аппаратный FP64, local memory и ограничения
группы, создаёт контекст/очередь, компилирует исходное radix-2 ядро и выделяет
четыре приватных буфера устройства. Допускаются только длины FFT, прошедшие
сравнение прямого и обратного преобразования с CPU. Нет загрузчика/GPU, FP64,
ошибка сборки/драйвера или числовая ошибка сохраняют CPU FFT. Среда показывает
маску допущенных длин, не гарантирует каждый последующий вызов устройства.

## Сборка и запуск

Адаптер собирается при `FVM_ENABLE_OPENCL_COMPUTE=ON` (по умолчанию).
[Фиксированные исходные объявления Khronos](../external/opencl/README.ru.md)
уже входят в репозиторий; отдельная установка SDK не требуется.
Для явного выбора другого SDK:
```sh
cmake -S . -B build -DFVM_OPENCL_HEADERS=/path/to/OpenCL-Headers
cmake --build build
```
Нужны только заголовки; линковка с OpenCL не требуется. Загрузчик открывается
динамически: Linux libOpenCL.so.1, Android libOpenCL.so (если доступен в
пространстве имён), Windows системный OpenCL.dll, macOS системный framework.
Драйвер и разрешения зависят от платформы. Без заголовков или при OFF
сохраняется реализация без устройства. Независимо от FFmpeg.

Ядро использует одну группу из 64 work-items и комплексы в local memory,
с барьером на каждом этапе, IFFT нормирован. Постоянные буферы GPU принадлежат
среде. Вызовы синхронны; при занятом try-lock или ошибке драйвера срабатывает
CPU. Неисправное устройство отключается до новой среды. Указатели хоста FFT
не отображаются постоянно и не сохраняются после возврата. На малых длинах
отправка задач GPU и компиляция драйвера могут стоить дороже SIMD, гарантии
быстродействия или жёсткого real-time нет. Измерять на целевом устройстве.

## Доверенные адаптеры хоста (DSP и DMA)

Хост вместо обычного create может вызвать [fvm_runtime_create_with_compute](FVM_RUNTIME_CREATE_WITH_COMPUTE.ru.md).
Таблица C89 [`FVM_ComputeProvider`](../include/flashvm/compute_provider.h#L52) копируется, содержит стартовую проверку и
необязательные FFT/DMA. Хост владеет userdata, отвечает за синхронность и
параллельное использование callback, без повторного входа в VM.

- HOST_FFT: комплексное FP64 FFT с неизменными раздельными входами, выходами,
  обратной нормировкой и степенями двойки 2..2048. Допускаются проверенные
  длины. План выделяет отдельный временный выход при конфигурации;
  ошибочный/неполный результат отбрасывается, CPU преобразует исходный вход.
- HOST_DMA: провайдер проверяет драйвер, отображения и когерентность кэша,
  обязан завершить **все** обращения DMA до возврата даже при ошибке.
  Только непересекающиеся диапазоны не менее заданного порога
  (минимум 65536 байт). Стартовый тест проверяет реальный перенос в
  невыравненные буферы кучи, все входные и выходные байты и защитные байты.
  Если провайдер не может зарегистрировать/отобразить обычные указатели,
  он должен отказаться. При ошибке CPU повторяет целую копию, при
  перекрытиях/малых объёмах/отсутствии адаптера сразу CPU/libc. Не имитируется
  доступ к физическим адресам, регистрам DMA, привилегированному устройству
  или драйверу ядра.

VM не отдаёт нативные указатели ActionScript. Доверенный адаптер может
использовать системный DSP/NPU/драйвер или SDK производителя; callback не
является универсальным эмулятором DMA. Отсутствие устройства или разрешений —
CPU fallback, а не ошибка сценария. Тестовый адаптер реализован на CPU и
проверяет только контракт, не доказывает физический DMA или DSP.

| Бит допуска | Значение |
| --- | --- |
| 1 | HOST_FFT |
| 2 | HOST_DMA |
| 4 | OPENCL_FFT |

[fvm_runtime_compute_info](FVM_RUNTIME_COMPUTE_INFO.ru.md) сообщает маску и
длины FFT (бит log2(length)); остаются [выбор CPU](FVM_RUNTIME_ACCELERATION.ru.md)
и [выбор копирования](FVM_RUNTIME_COPY_BACKEND.ru.md) для резерва.

[compute_provider.cpp](../tests/compute_provider.cpp) показывает исполняемые
тесты допуска, отказа, неверной таблицы, FFT и повторения копии.
GPU и DMA требуют реального устройства. Справочник:
[перечисление устройств Khronos](https://registry.khronos.org/OpenCL/specs/unified/refpages/man/html/clGetDeviceIDs.html),
[отправка рабочей группы](https://registry.khronos.org/OpenCL/specs/unified/refpages/man/html/clEnqueueNDRangeKernel.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ComputeProvider` | struct | [include/flashvm/compute_provider.h:52](../include/flashvm/compute_provider.h#L52) |
| `fvm_runtime_compute_info` | function | [include/flashvm/compute_provider.h:82](../include/flashvm/compute_provider.h#L82) |
| `fvm_runtime_create_with_compute` | function | [include/flashvm/compute_provider.h:72](../include/flashvm/compute_provider.h#L72) |
<!-- source-links:end -->
