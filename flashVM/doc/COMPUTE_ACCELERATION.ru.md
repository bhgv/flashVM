# Ускорение вычислений при запуске среды

[English](COMPUTE_ACCELERATION.md) · [Учебник C89](../examples/embedding/compute_acceleration/README.ru.md)

При создании среды проверяются реально доступные собранные расширения CPU,
независимо от выбора интерпретатора/JIT. Для GCC/Clang x86 до выполнения AVX2
проверяются CPUID и доступ к состоянию XMM/YMM через OSXSAVE/XGETBV.
Резерв x86 проверяет SSE2; MSVC x64 использует обязательный SSE2 ABI.
AArch64 GCC/Clang выбирает Advanced SIMD, на Linux/Android проверяется
HWCAP ASIMD; остальные сборки используют переносимый код. Атрибуты ISA
даны отдельным функциям, а не всему бинарнику. Раздел описывает аппаратный SIMD CPU. Необязательные
[GPU/DMA адаптеры](COMPUTE_PROVIDER.ru.md) проверяются независимо.

## FFT

[Разделение полос микрофона](MICROPHONE_SPECTRAL.ru.md) и
`SoundMixer.computeSpectrum` используют [общий комплексный план](../src/core/fft_plan.hpp).
План кэширует перестановки и синусы/косинусы этапов для степеней двойки
2–2048, выбирает ядро каждого этапа и нормирует IFFT.
SSE2 и NEON AArch64 считают по две FP64-бабочки, AVX2 — по четыре.
Малые и оставшиеся части используют baseline или более узкие векторы.
В FFT блока микрофона нет новых выделений; микшер создаёт план только
для спектрального запроса. Профиль AS3 и частоты захвата не меняются.

## Копирование

Нативный C89 перенос использует семантику memmove для перекрытий и
оптимизированную libc для малых/больших или невыгодных переносов.
Для непересекающихся диапазонов 256–8192 байт ядра SSE2/AVX2/NEON
выбираются только когда малый ограниченный замер на старте выигрывает
10% у libc на трёх размерах, с повтором в обратном порядке.
При проблеме с часами или неубедительном результате остаётся libc.
Это не универсальная гарантия скорости; сама libc может использовать
SIMD/ERMS. ByteArray readBytes/writeBytes используют перенос после старых
проверок диапазонов и учёта работы. Нет дополнительных чтений за границей,
асинхронных callbacks или доступа сценария к указателям.

| Backend | Значение |
| --- | ---: |
| PORTABLE (CPU fallback, либо libc для копии) | 0 |
| SSE2 | 1 |
| AVX2 | 2 |
| NEON AArch64 | 3 |

- [fvm_runtime_acceleration](FVM_RUNTIME_ACCELERATION.ru.md)
- [fvm_runtime_copy_backend](FVM_RUNTIME_COPY_BACKEND.ru.md)
- [fvm_runtime_copy_bytes](FVM_RUNTIME_COPY_BYTES.ru.md)

Нельзя считать отдельный ускоритель доступным по семейству CPU или наличию
библиотеки. [Отдельные адаптеры](COMPUTE_PROVIDER.ru.md) проверяют возможность, числа,
синхронность, владение буферами и fallback до выбора. Нельзя отдавать
произвольные виртуальные адреса DMA без доверенного драйвера или регистрации
отображений. CPU остаётся при отсутствии допущенного устройства.

Исходные синтетические тесты сравнивают все длины со scalar и независимым
DFT и проверяют комплексное обратное преобразование. Копии проверяются на
границах, смещённых буферах и перекрытиях. Linux x86-64 AVX2/SSE2 испытаны;
пути ARM64 и MSVC требуют испытаний на целевых системах.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_runtime_acceleration` | function | [include/flashvm/acceleration.h:26](../include/flashvm/acceleration.h#L26) |
| `fvm_runtime_copy_backend` | function | [include/flashvm/acceleration.h:33](../include/flashvm/acceleration.h#L33) |
| `fvm_runtime_copy_bytes` | function | [include/flashvm/acceleration.h:44](../include/flashvm/acceleration.h#L44) |
<!-- source-links:end -->
