# fvm_sound_sample_data_pcm

[English](FVM_SOUND_SAMPLE_DATA_PCM.md) · [Динамический Sound](AVM2_SWF10_DYNAMIC_SOUND.ru.md) · [Объявление](../include/flashvm/sound_sample_data.h) · [Реализация](../src/swf/sound_sample_data.cpp)

## Синтаксис

    #include <flashvm/sound_sample_data.h>
    FVM_Result fvm_sound_sample_data_pcm(const unsigned char *data,
        size_t bytes, int little, short *destination, size_t capacity,
        size_t *frames, int *stream_open);

Доступна в переносимой библиотеке FlashVM с C89 ABI, независимо от VM, микшера и устройства. Декодирует целый стереоблок float32 с частотой 44 100 кадров/с, определяя необходимость продолжения. Используются битовые операции binary32, а не вещественное преобразование или режим округления хоста.

| Параметр | Контракт |
|---|---|
| data | Заимствованные входные байты, левый float32, затем правый float32 в каждом кадре; null только при нулевой длине. Допускается невыровненный вход. |
| bytes | Точная длина в байтах, кратная 8, от 0 до 65536 включительно (0..8192 стереокадров). |
| little | 0 = big-endian, 1 = little-endian. |
| destination | Выровненный доступный для записи S16-массив, либо null при capacity=0 для запроса геометрии. |
| capacity | Число значений signed short, не менее 2 × frames, **не байты**. |
| frames | Обязательный выход size_t: число целых стереокадров. |
| stream_open | Обязательный выход int: 1 для 2048..8192 кадров, иначе 0 для последнего короткого или пустого блока. |

## Результаты и время жизни

- [FVM_OK](../include/flashvm/flashvm.h#L44): значения масштабируются на 32768, округляются к ближайшему целому (половины от нуля), насыщаются до -32768..32767. NaN превращается в ноль; бесконечности насыщаются. Нули и субнормальные значения меньше половины LSB превращаются в ноль. Запрос геометрии не читает значения.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): недопустимый размер, endian, сочетание null/ёмкости либо отсутствующий указатель результата. Все переданные счётчики обнуляются, destination не меняется.
- [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48): у платформы нет восьмибитных байтов или знакового 16-битного short требуемого диапазона. Destination не меняется.
- Буферы и оба счётчика не пересекаются и действительны до завершения вызова. Без передачи владения, выделений, ввода-вывода, callback, глобального состояния или блокировок. Независимые буферы можно обрабатывать в разных потоках. Нет неявной отмены; максимум работы — 8192 пары.

Этот C API **не** планирует события и не разрешает доступ к звуковому устройству. Нативные хосты (в том числе будущие адаптеры DisVM/Limbo) могут независимо декодировать те же блоки и передать собственную копию разрешённому микшеру.

## Пример

[Рабочий пример C89](../examples/embedding/sound_sample_data/main.c) декодирует big-endian байты +0,25 и -0,25 как один кадр (8192, -8192); stream_open=0. [Сборка и запуск](../examples/embedding/sound_sample_data/README.ru.md). Обратное преобразование: [fvm_sound_pcm_extract](FVM_SOUND_PCM_EXTRACT.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_sound_pcm_extract` | function | [include/flashvm/sound_pcm_extract.h:40](../include/flashvm/sound_pcm_extract.h#L40) |
| `fvm_sound_sample_data_pcm` | function | [include/flashvm/sound_sample_data.h:39](../include/flashvm/sound_sample_data.h#L39) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
