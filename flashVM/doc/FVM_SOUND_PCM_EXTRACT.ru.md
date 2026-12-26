# fvm_sound_pcm_extract

[English](FVM_SOUND_PCM_EXTRACT.md) · [Извлечение Sound](AVM2_SWF10_SOUND_EXTRACT.ru.md) ·
[Объявление](../include/flashvm/sound_pcm_extract.h) · [Реализация](../src/swf/sound_pcm_extract.cpp)

## Синтаксис

    #include <flashvm/sound_pcm_extract.h>
    FVM_Result fvm_sound_pcm_extract(const short *pcm, size_t frames,
        unsigned int rate, unsigned int channels, size_t first,
        size_t length, int little, unsigned char *destination,
        size_t capacity, size_t *written);

Доступна в переносимой библиотеке FlashVM C89 (контекст, кодек и рендерер не нужны). Преобразует уже разрешённый интервал S16 в stereo float32 с частотой 44 100 кадров/с. Функция не получает данные у хоста и не выдаёт разрешения.

| Аргумент | Назначение |
|---|---|
| pcm | Принадлежащие вызывающему читаемые выровненные S16, frames × channels; null только при нуле кадров. |
| frames | Число исходных кадров, а не отдельных каналов или байтов. |
| rate | Исходная частота Гц, 1..192000. |
| channels | 1 (дублирование моно) или 2 (чередование левого/правого). |
| first | Номер выходного кадра от нуля в частоте 44,1 кГц. |
| length | Максимум запрошенных выходных кадров; ограничивается EOF. Ноль допустим. |
| little | 0 = big-endian, 1 = little-endian для байтов float. |
| destination | Буфер вызывающего (выравнивание не нужно); null с capacity=0 запрашивает фактическое число кадров. |
| capacity | Ёмкость в байтах, не менее возвращённых кадров × 8 при ненулевом destination. |
| written | Обязательный независимый выход size_t, обнуляется до проверки. Результат в стереопарах. |

## Результаты, арифметика и время жизни

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): запрос возвращает доступное число кадров; запись даёт ровно возвращённое число кадров, в том числе ноль на EOF. Байты после диапазона не меняются.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): нет указателя результата, неверная геометрия, непредставимый интервал источника/выхода, неверный endian, сочетание null/ёмкости или недостаточный выходной буфер. Выходной буфер не меняется; written обнулён, если указатель задан.
- [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48): несовместимое нативное представление S16 или float. Поддерживаемые цели имеют 8-битный байт, знаковый 16-битный short и IEEE binary32.
- Длина преобразованного источника ceil(frames × 44100 / rate). Выходная позиция соответствует целому исходному кадру и точной рациональной фазе; линейная интерполяция использует следующий отсчёт либо удерживает последний на EOF. Деление S16 на 32768 даёт -1 для -32768 и меньше +1 для +32767.
- Нет выделения памяти, блокировок, ввода-вывода, VM или callback. Источник, выход и written не пересекаются; принадлежат вызывающему, живы и защищены от конкурентной модификации на время вызова. Независимые буферы можно обрабатывать в разных потоках. Нет неявной отмены: ограничивайте запросы снаружи или учитывайте работу через адаптер VM до вызова. Запрос длины имеет постоянную сложность, преобразование линейно по числу возвратных кадров.

## Пример

[Полная C89-программа](../examples/embedding/sound_pcm_extract/main.c) использует два собственных отсчёта частотой 22050 Гц. Сначала запросить число, затем записать четыре стереопары; первые байты float big-endian — BF 80 00 00. В [уроке](../examples/embedding/sound_pcm_extract/README.ru.md) команды сборки, запуска и обработка ошибок. См. также [AS3 Sound.extract](AVM2_SOUND_EXTRACT.ru.md).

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
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
