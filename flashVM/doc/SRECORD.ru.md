# Двоичные S-записи UniBus

[English](SRECORD.md) · [Публичный C89 API](../include/flashvm/srecord.h) · [План](ROADMAP_STATUS.md)

Этот раздел описывает целые числа и C API. [Спецификация формата](UNIBUS_SRECORD.ru.md) задаёт обрамление для FlashVM, DisVM и SDK C.

## Целые числа

Группы идут от старших к младшим, big endian. Бит 7 означает **последний** байт.
Бит 6 первого байта — знак, остальные шесть бит — начало модуля числа. Дальнейшие
байты несут по семь бит. Это знак/модуль, не zigzag и не LEB128. Избыточные
группы и отрицательный нуль отвергаются. Модуль допускается до 2^64-1; два
32-битных C89 поля представляют его и на платформах с 32-битным unsigned long.

| Число | Байты hex |
| --- | --- |
| 0 | `80` |
| 63 | `bf` |
| -63 | `ff` |
| 64 | `00 c0` |
| -64 | `40 c0` |
| 8191 | `3f ff` |
| 8192 | `00 40 80` |

Содержимое payload непрозрачно для обрамления. Схемы float32/float64, samples,
времени и изображений отдельно фиксируют точное big-endian представление.
Сам codec не преобразует произвольные бинарные данные.

## Обрамление и CRC

На проводе идут байт CRC5 с шириной длины, длина `L` от старшего
байта к младшему, CRC записи, тег и тело. Поле `L` включает CRC записи,
кодированный тег и тело. Ширина CRC равна 1, 2 или 4 байтам и выводится из
`L`. CRC записи покрывает тег и тело. [Точные параметры и примеры](UNIBUS_SRECORD.ru.md#размер-crc-тег-и-тело)

C API [`fvm_srecord_read`](../include/flashvm/srecord.h#L90) ограничивает длину тега и тела. Лимит
[`fvm_sunified_read`](../include/flashvm/sunified.h#L46) ограничивает поле `L`. Оба читателя проверяют CRC5
до обработки тела, затем проверяют CRC записи и только после этого
возвращают тег и заимствованное представление. Писатели и потоковый
читатель используют то же обрамление. Тег 0 служит метаданным привязок
в пределах направления. Тело может быть пустым, содержать произвольные
байты или последовательность вложенных записей по схеме тега.

## C API: владение и ошибки

| API | Контракт |
| --- | --- |
| [`fvm_sinteger_write`](../include/flashvm/srecord.h#L61) | Заимствует число и output хоста, проверяет limbs/знак и ёмкость до записи. Used публикуется только при OK; ошибка сохраняет bytes/used. |
| [`fvm_sinteger_read`](../include/flashvm/srecord.h#L65) | Заимствует префикс, value/used обязательны. Публикация только при OK. При MORE вызывающий сохраняет и дополняет префикс. |
| [`fvm_srecord_write`](../include/flashvm/srecord.h#L72) | Заимствует tag/payload, пишет лишь после полной проверки. Payload не пересекается с output. Без выделений памяти, VM и транспорта. |
| [`fvm_srecord_read`](../include/flashvm/srecord.h#L90) | Возвращает одну проверенную заимствованную view и consumed. Limit считает body. При MORE/ошибке выходы прежние; следующие записи не потребляются. |

Независимое хранение делает вызовы реентерабельными. Глобального изменяемого
состояния, входа в VM/GC/SDL/device нет. Общие буферы синхронизирует хост.
Все указатели должны обозначать доступную память; выходы не перекрывают входы
и друг друга. Доступность произвольного адреса не проверяется. [FVM_S_OK](../include/flashvm/srecord.h#L29)/MORE/
INVALID/LIMIT/CHECKSUM различают полный результат, ожидание, неверные данные,
лимит и повреждение. Исключения через C не проходят. Native view не передаётся
копированием sizeof(struct).

## Сборка и проверка

Из корня workspace, с C89/C++98 компилятором, CMake и Python 3:

```sh
cmake -S flashVM -B build-srecord -DFVM_BUILD_TESTS=ON \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/minimal.defs"
cmake --build build-srecord --target flashvm_srecord flashvm_srecord_oracle --parallel
ctest --test-dir build-srecord -R '^flashvm_srecord_' --output-on-failure
```

Отдельная статическая цель flashvm_srecord содержит лишь C-исходники протокола.
Те же файлы входят в обычный VM SDK; хост выбирает один способ линковки.
SDL/сеть/startup VM для codec не нужны. Тестовая shared-библиотека проверяется
независимыми векторами целых чисел, CRC5 и CRC записи. Cross задаёт target toolchain file;
тесты исполняются на target. Native foreign OS и интеграция 9P/Inferno ФС пока
не реализованы; формат не зависит от endian/native ABI.
## Независимые привязки направлений, тег 0 (v0.723)

[sbindings.h](../include/flashvm/sbindings.h) добавляет ограниченную таблицу хоста.
Для каждого направления каждого сеанса нужна отдельная таблица: исходящие
декларации A заполняют входящую таблицу B и наоборот. Поэтому тег 3 может быть
ieee754.f64.be в A→B и boolean в B→A. Глобального числового соответствия нет.
Нуль перепривязать нельзя. Неизвестный ненулевой тег остаётся неизвестным;
сырой codec может вернуть байты, но dispatcher не должен угадывать их тип.

Двоичный payload тега 0, схема 1:

```text
unsigned версия_схемы_payload = 1
unsigned число_привязок
повторить число_привязок раз:
    unsigned ненулевой_тег
    unsigned ненулевая_версия_схемы_типа
    unsigned длина_идентификатора
    байты_идентификатора
```

Все числа записаны тем же каноническим способом. Идентификатор — 1..63
печатных ASCII-байта без пробелов; он называет схему, не предоставляет кодек
или полномочия. Ограничение не касается пользовательских строк/UTF-16/UTF-8/
бинарных данных. В первой таблице максимум 256 привязок; декларация с count=0
допустима. Вложенные записи требуют объявленной прикладной схемы sequence.

Привязка неизменна внутри направления/сеанса. Точный повтор идемпотентен;
повтор тега внутри одной декларации недопустим даже при одинаковой схеме.
Конфликт, повреждение/truncation/checksum, лишние байты и нехватка slots
оставляют всю таблицу прежней. Сброс — явная переинициализация после остановки
старого сеанса и удаления его queued records. Уже отправленные теги нельзя
внезапно переинтерпретировать новой схемой.

| API | Контракт |
| --- | --- |
| [`fvm_sbindings_init`](../include/flashvm/sbindings.h#L37) | Заполняет descriptor/capacity, не меняя slots. Без выделений/VM/GC; reinit создаёт пустую таблицу направления. |
| [`fvm_sbindings_lookup`](../include/flashvm/sbindings.h#L43) | Копирует metadata в output; UNKNOWN для нуля/неизвестного тега. Ошибка сохраняет output. Указатель объекта или полномочия не выдаёт. |
| [`fvm_sbindings_payload_write`](../include/flashvm/sbindings.h#L51) | Проверяет весь список и ёмкость, пишет только двоичный payload декларации. Его оборачивают record_write с тегом 0 в отдельный буфер. |
| [`fvm_sbindings_apply`](../include/flashvm/sbindings.h#L59) | Проверяет целую запись тега 0/checksum и все элементы до атомарного добавления. Идентификаторы копируются; вход нужен лишь на время вызова. Used меняется только при OK. |

Descriptor/slots/input/output не перекрываются. Скрытых выделений/блокировок
нет; общий доступ lookup/apply/reset синхронизирует хост. Двухпроходная проверка
ограничена числом элементов и не выделяет стек размером с запись. Это пока
декларации схем: float/objects/audio/video требуют собственных реализаций схем
и dispatcher с полномочиями/исполнением у владельца. Native-ресурсы и живые
VM-объекты автоматически не сериализуются и не перемещаются.
## Поступление порциями (v0.724)

[sstream.h](../include/flashvm/sstream.h) добавляет необязательный потоковый reader.
Он заимствует буфер хоста, без I/O/выделений. До принятия длины body проверяются
ограниченные канонические заголовки. Порции payload копируются один раз;
полный CRC проверяется до публикации view. Допустимы любые фрагменты сокета/
файла/канала. Если в одном буфере две записи, reader останавливается перед второй.

| API | Контракт |
| --- | --- |
| [`fvm_sstream_init`](../include/flashvm/sstream.h#L26) | Заполняет state и параметры буфера, не меняя байты. Capacity >=3, body limit 1..BODY_MAX. Меньший буфер задаёт дополнительное ограничение всей записи. |
| [`fvm_sstream_push`](../include/flashvm/sstream.h#L37) | Used сообщает потреблённый вход при MORE/OK/ошибке данных; view меняется только при OK и живёт до reset/disposal. После завершения push возвращает INVALID/used=0. Ошибка данных сохраняется до reset. |
| [`fvm_sstream_reset`](../include/flashvm/sstream.h#L44) | Явно сбрасывает префикс/ошибку/заимствование без очистки байтов. Сначала остановить пользователей view. Reset не синхронизирует поток и не отменяет удалённые команды. |

В отличие от полного record_read, MORE здесь уже сохраняет потреблённые байты.
Повторно подаются только непотреблённые. При OK обработать view, сбросить state,
подать остаток входа. Буфер нельзя подавать самому себе; state/storage/input/
output не пересекаются. Общий доступ push/reset/view синхронизируется хостом.
Нулевой вход для незавершённой записи даёт MORE, не EOF. Транспорт решает,
считать ли EOF с неполной записью ошибкой truncation. Скрытого чтения/таймера нет.
Resource/filesystem architecture / Принятый план ресурсов и ФС: [EN](RESOURCE_NAMESPACE.md) / [RU](RESOURCE_NAMESPACE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_S_OK` | enum constant | [include/flashvm/srecord.h:29](../include/flashvm/srecord.h#L29) |
| `fvm_sbindings_apply` | function | [include/flashvm/sbindings.h:59](../include/flashvm/sbindings.h#L59) |
| `fvm_sbindings_init` | function | [include/flashvm/sbindings.h:37](../include/flashvm/sbindings.h#L37) |
| `fvm_sbindings_lookup` | function | [include/flashvm/sbindings.h:43](../include/flashvm/sbindings.h#L43) |
| `fvm_sbindings_payload_write` | function | [include/flashvm/sbindings.h:51](../include/flashvm/sbindings.h#L51) |
| `fvm_sinteger_read` | function | [include/flashvm/srecord.h:65](../include/flashvm/srecord.h#L65) |
| `fvm_sinteger_write` | function | [include/flashvm/srecord.h:61](../include/flashvm/srecord.h#L61) |
| `fvm_srecord_read` | function | [include/flashvm/srecord.h:90](../include/flashvm/srecord.h#L90) |
| `fvm_srecord_write` | function | [include/flashvm/srecord.h:72](../include/flashvm/srecord.h#L72) |
| `fvm_sstream_init` | function | [include/flashvm/sstream.h:26](../include/flashvm/sstream.h#L26) |
| `fvm_sstream_push` | function | [include/flashvm/sstream.h:37](../include/flashvm/sstream.h#L37) |
| `fvm_sstream_reset` | function | [include/flashvm/sstream.h:44](../include/flashvm/sstream.h#L44) |
| `fvm_sunified_read` | function | [include/flashvm/sunified.h:46](../include/flashvm/sunified.h#L46) |
<!-- source-links:end -->
