# Автономные фильмы AIR

[English](AIR_RUNTIME.md) · [Роадмап](AIR_COMPATIBILITY_ROADMAP.ru.md) · [Player](SWF43_SUBSET.ru.md)

<a id="roots"></a>
## v0.2854 — Явные корни AIR для SWF44, SWF50 и SWF51

Хост выбирает одно семейство среды для одного корня приложения. Обычный загрузчик Player по-прежнему отвергает все три версии. Использованы авторские фильмы SWF с ABC 46.16, независимые от пакетов поставщика. Сборка SDK, дескриптор приложения и разрешения остаются отдельными входами хоста. Заголовок не предоставляет доступа к файлам, сети или устройствам.

| Селектор | Требуемый SWF | Предел общих API |
| --- | --- | --- |
| [FVM_AIR_33_1](../include/flashvm/air.h#L19) | 44 | FP32 |
| [FVM_AIR_50](../include/flashvm/air.h#L20) | 50 | FP32 |
| [FVM_AIR_51](../include/flashvm/air.h#L21) | 51 | FP32 |

### Пример C89

Подключите `flashvm/air.h` и обычные заголовки standard и movieclip. В новом контексте владельца передайте заимствованные data длиной size и выбранный хостом [FVM_AIRProfile](../include/flashvm/air.h#L17) profile. Пример проверяет данные и устанавливает фильм.

```c
FVM_SWFInfo info;
FVM_Object *root = NULL;
FVM_Result status;
info.struct_size = sizeof(info);
status = fvm_air_inspect(profile, data, size, FVM_SWF_DEFAULT_LIMIT, &info);
if (status == FVM_OK) {
    status = fvm_air_load_memory(context, profile, data, size);
}
if (status == FVM_OK) {
    status = fvm_standard_install(context);
}
if (status == FVM_OK) {
    status = fvm_swf_root(context, &root);
}
if (status == FVM_OK) {
    status = fvm_movieclip_advance(context, root, 1);
}
```

Предварительная проверка необязательна. Она проверяет длины, теги, ABC и связывание без запуска фильма. Лимит должен быть положительным и не больше [FVM_SWF_DEFAULT_LIMIT](../include/flashvm/swf.h#L15). Загрузчик независимо применяет бюджет среды. Оба проверяют длину ввода и распакованных данных. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) обозначает неверный селектор, параметры или структуру. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) означает нехватку бюджета. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) означает несовпадение профиля, неизвестную оболочку или неподдерживаемый ABC. Сохраняйте вход до возврата. Ошибка проверки не меняет info. Отказ загрузки сохраняет прежний корень.

Домен и клип сохраняют настоящую версию. Хост может понизить общий предел API Player перед загрузкой. Обычная загрузка дочерних фильмов остаётся в рамках Player. Для SWF45–49 соответствия нет. Отложены распаковка пакетов AIR, дескрипторы приложений, зашифрованные оболочки, допуск AIR для дочерних фильмов и потоков, а также float в ABC 47.16. В `tests/air_profiles.cpp` есть примеры без сжатия, с zlib и LZMA, а также обратная замена на SWF43.

<a id="binary-text"></a>
## v0.2855 — Base64 и hex для ByteArray AIR 51

Вызывающий домен SWF51, загруженный через [fvm_air_load_memory](../include/flashvm/air.h#L45), получает шесть методов [ByteArray](https://airsdk.dev/reference/actionscript/3.0/flash/utils/ByteArray.html). Общий предел API Player действует отдельно. Заимствование экземпляра, класса или связанного метода не даёт старому фильму доступа к этим преобразованиям.

```as3
var bytes:ByteArray = ByteArray.createFromHexString("00FF8041");
trace(bytes.toBase64());            // AP+AQQ==
bytes.position = 1;
trace(bytes.writeBase64("AQI="));   // 2
trace(bytes.toHexString());         // 00010241
```

- Статические createFromBase64(text) и createFromHexString(text) создают пустой ByteArray с текущей кодировкой объектов по умолчанию и записывают результат декодирования. Позиция становится равной длине.
- writeBase64(text) и writeHexString(text) перезаписывают с текущей позиции, сохраняют хвост и при непустой записи заполняют промежуток нулями. Возвращают число записанных байтов. Пустая строка даёт ноль.
- toBase64() и toHexString() преобразуют весь буфер без изменения позиции. Для общей памяти используется неизменный снимок. Курсоры представлений независимы.

[Кодек C](BINARY_TEXT.ru.md) принимает канонический Base64 с дополнением и чётное количество шестнадцатеричных цифр любого регистра. На выходе hex используется верхний регистр. При неверном тексте, включая внутренний ноль, возникает ArgumentError до изменения буфера. При null возникает TypeError. Учитываются лимиты памяти ByteArray и нативной работы. В `tests/avm2_air_binary_text.cpp` проверяются рефлексия, запись в общую память и разные домены. Авторские примеры ABC 46.16 проверяют службы независимо от компилятора AIR.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AIR_33_1` | enum constant | [include/flashvm/air.h:19](../include/flashvm/air.h#L19) |
| `FVM_AIR_50` | enum constant | [include/flashvm/air.h:20](../include/flashvm/air.h#L20) |
| `FVM_AIR_51` | enum constant | [include/flashvm/air.h:21](../include/flashvm/air.h#L21) |
| `fvm_air_inspect` | function | [include/flashvm/air.h:33](../include/flashvm/air.h#L33) |
| `fvm_air_load_memory` | function | [include/flashvm/air.h:45](../include/flashvm/air.h#L45) |
| `FVM_AIRProfile` | enum | [include/flashvm/air.h:17](../include/flashvm/air.h#L17) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:167](../include/flashvm/movieclip.h#L167) |
| `FVM_Object` | struct | [src/core/runtime.hpp:233](../src/core/runtime.hpp#L233) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_standard_install` | function | [include/flashvm/standard.h:23](../include/flashvm/standard.h#L23) |
| `FVM_SWF_DEFAULT_LIMIT` | macro / define | [include/flashvm/swf.h:15](../include/flashvm/swf.h#L15) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../include/flashvm/swf.h#L146) |
| `FVM_SWFInfo` | struct | [include/flashvm/swf.h:19](../include/flashvm/swf.h#L19) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
