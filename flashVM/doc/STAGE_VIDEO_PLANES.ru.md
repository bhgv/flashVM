# Нативные видеоплоскости StageVideo (R10)

[English](STAGE_VIDEO_PLANES.md) · [Урок C90](../examples/embedding/stage_video/README.ru.md) · [NetStream](AVM1_NET_STREAM.ru.md)

Видеоплоскость — отдельная цель вывода существующего NetStream или разрешённой Camera для хоста,
а не новый декодер и не обычный Video в списке отображения. Хост сможет
показывать видео за интерфейсом или отправлять снимок с revision удалённому
композитору. Эта серия даёт общее нативное владение и тайминг для такой
работы. CPU-композиция теперь размещает снимки под обычным display list.
[Классы событий StageVideo](AVM2_STAGE_VIDEO_EVENTS.ru.md) сообщают доступность хоста; [объекты AS3 StageVideo](AVM2_STAGE_VIDEO.ru.md) связывают скрипт с теми же плоскостями.

Декодер и часы — существующий тракт NetStream. В момент фактического
вывода (с учётом периодичности, seek и выбора дорожки) источник копирует
RGBA8 один раз, даже когда его используют несколько плоскостей.
Так хост не прочтёт более новый декодированный, но ещё не представленный
кадр. Первая привязка нового источника берёт текущий кэшированный кадр,
как Video.attachNetStream. Копии неизменны до следующей публикации.
Дополнительных кодеков или зависимостей ОС нет.

Число плоскостей начально равно нулю; хост может подключить до четырёх.
Каждая имеет прямоугольник в логических пикселях сцены и depth. Нулевой
размер запрашивает скрытие. По возрастанию depth — от задней к передней,
при равных — по индексу. Успешная замена фильма удаляет старые связи
и положения, сохраняет объявленное хостом число. Источник — сильный
корень GC до последней отвязки. Закрытый поток остаётся связанным,
но без кадра. Прежние цели Video и provenance источника неизменны.
Новых файловых, сетевых или браузерных разрешений нет.

Камера использует общую таблицу источников и бюджет памяти с NetStream.
Хост подаёт уже разрешённые RGBA кадры; mute убирает изображение, но не
привязку. Отзыв или замена камеры удаляет все её связи. Этот API не получает
разрешения и не открывает устройство. [Интеграция камеры](FVM_STAGE_VIDEO_ATTACH_CAMERA.ru.md).

## C API

Подключите [flashvm/stage_video.h](../include/flashvm/stage_video.h) и
свяжите с FlashVM. Все вызовы синхронные в потоке владельца вне завершения,
сборки и освобождения ресурсов. Без исполнения скрипта или вызовов рендера ОС.

| Справка | Назначение |
| --- | --- |
| [fvm_stage_video_configure](FVM_STAGE_VIDEO_CONFIGURE.ru.md) | Число плоскостей хоста. |
| [fvm_stage_video_count](FVM_STAGE_VIDEO_COUNT.ru.md) | Прочитать число. |
| [fvm_stage_video_attach](FVM_STAGE_VIDEO_ATTACH.ru.md) | Привязка/отвязка потока того же контекста. |
| [fvm_stage_video_attach_camera](FVM_STAGE_VIDEO_ATTACH_CAMERA.ru.md) | Привязать разрешённую камеру или отвязать. |
| [fvm_stage_video_place](FVM_STAGE_VIDEO_PLACE.ru.md) | Логическая область вывода. |
| [fvm_stage_video_set_rotation](FVM_STAGE_VIDEO_SET_ROTATION.ru.md) | Выбрать AUTO или угол по часовой стрелке. |
| [fvm_stage_video_get_rotation](FVM_STAGE_VIDEO_GET_ROTATION.ru.md) | Прочитать настройку и итоговый угол. |
| [fvm_stage_video_get_sampling](FVM_STAGE_VIDEO_GET_SAMPLING.ru.md) | Копия pan/zoom источника. |
| [fvm_stage_video_set_sampling](FVM_STAGE_VIDEO_SET_SAMPLING.ru.md) | Задать область выборки без изменения положения. |
| [fvm_stage_video_info](FVM_STAGE_VIDEO_INFO.ru.md) | Копия описателя, включая ошибку кадра и revision. |
| [fvm_stage_video_copy](FVM_STAGE_VIDEO_COPY.ru.md) | Копия пикселей текущего revision в память хоста. |
| [fvm_stage_video_composite](FVM_STAGE_VIDEO_COMPOSITE.ru.md) | Наложение на существующий растр перед обычной отрисовкой Stage. |

Порядок чтения: запросить описатель, пропустить отвязанные/скрытые/пустые,
выделить frame_bytes и копировать с revision. Выборка pan/zoom влияет на композицию, но не удаляет пиксели из копии кадра; изменение выборки обновляет revision. Проверять каждый результат.
Если revision устарел — запросить заново. Копирование — API презентации
доверенного нативного хоста, не чтение пикселей из AS3.

Переносимая граница — 64 МиБ удерживаемых RGBA для всех отдельных связанных
источников контекста (или меньший ненулевой лимит конфигурации). При смене
размера временно выделяется новый кадр до удаления старого. При превышении
или отказе выделения плоскость сообщает [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) и освобождает
старый кадр; обычные Video продолжают работу. Некорректный результат
декодера — [FVM_ERROR](../include/flashvm/flashvm.h#L45). Запросы перерисовки объединяет прежний флаг Stage.

## CPU-композиция сцены

Владелец очищает растр цветом фона Stage, вызывает
[fvm_stage_video_composite](FVM_STAGE_VIDEO_COMPOSITE.ru.md) с той же
матрицей viewport, затем рисует обычный display list поверх плоскостей.
Таков порядок в общем desktop player. Плоскость показывает последний
представленный снимок: ближайшая выборка по центрам пикселей,
source-over с прямой альфой, устойчивый порядок по depth/индексу.
Перенос, изменение размера, поворот, скос и отсечение не изменяют сохранённое
положение. Отсутствующие и ошибочные кадры пропускаются. Функция не очищает
и не выделяет растр и не исполняет гостевой код. Аппаратные плоскости и воспроизведение detached recording пока не входят в контракт. Desktop player объявляет одну CPU-плоскость для SWF 11+; контекст встраивания задаёт число явно.

## Проверка

Соберите вне дерева исходников с тестами и примерами:

```sh
cmake --build . --target flashvm_tests_stage_video_planes flashvm_tests_stage_video_composite
cmake --build . --target flashvm_examples_embedding_stage_video_main
ctest -R '^(flashvm_tests_stage_video_planes|flashvm_tests_stage_video_composite|flashvm_examples_embedding_stage_video_main)$' -V
```

Регрессия сама генерирует FLV ScreenVideo, проверяет штатный транспорт,
точные декодированные пиксели без цели Video, независимые контексты,
общую память, GC, устаревшие revision, скрытие/включение дорожки,
закрытие и успешную замену фильма. [Тест AVC](FLV_AVC_PLAYBACK.ru.md)
дополнительно читает итоговый реальный кадр H.264 в интерпретаторе
и JIT AS3 при MEDIA.

Тест композиции проверяет два детерминированных нативных снимка, альфу, порядок,
масштаб, скос, поворот, padding, атомарность ошибок и передний display list.
Тест ScreenVideo также накладывает реально декодированный кадр.

Реализация: [состояние](../src/core/stage_video.hpp),
[граница показа](../src/core/stage_video.cpp),
[C API](../src/capi/stage_video_c.cpp),
[корни GC](../src/gc/common/edges.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `fvm_stage_video_attach` | function | [include/flashvm/stage_video.h:82](../include/flashvm/stage_video.h#L82) |
| `fvm_stage_video_attach_camera` | function | [include/flashvm/stage_video.h:93](../include/flashvm/stage_video.h#L93) |
| `fvm_stage_video_composite` | function | [include/flashvm/stage_video.h:173](../include/flashvm/stage_video.h#L173) |
| `fvm_stage_video_configure` | function | [include/flashvm/stage_video.h:68](../include/flashvm/stage_video.h#L68) |
| `fvm_stage_video_copy` | function | [include/flashvm/stage_video.h:155](../include/flashvm/stage_video.h#L155) |
| `fvm_stage_video_count` | function | [include/flashvm/stage_video.h:73](../include/flashvm/stage_video.h#L73) |
| `fvm_stage_video_get_rotation` | function | [include/flashvm/stage_video.h:120](../include/flashvm/stage_video.h#L120) |
| `fvm_stage_video_get_sampling` | function | [include/flashvm/stage_video.h:128](../include/flashvm/stage_video.h#L128) |
| `fvm_stage_video_info` | function | [include/flashvm/stage_video.h:144](../include/flashvm/stage_video.h#L144) |
| `fvm_stage_video_place` | function | [include/flashvm/stage_video.h:100](../include/flashvm/stage_video.h#L100) |
| `fvm_stage_video_set_rotation` | function | [include/flashvm/stage_video.h:113](../include/flashvm/stage_video.h#L113) |
| `fvm_stage_video_set_sampling` | function | [include/flashvm/stage_video.h:136](../include/flashvm/stage_video.h#L136) |
<!-- source-links:end -->
