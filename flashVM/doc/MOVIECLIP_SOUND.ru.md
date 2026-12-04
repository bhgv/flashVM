# Доставка авторских звуковых событий MovieClip

## Поддерживаемый путь

Импортируются DefineSound (14) из словаря фильма и StartSound (15) из его
корневых и авторских дочерних шкал, включая фильмы, загруженные в дочерний
клип. Перед advance звукового
кадра зарегистрируйте [`fvm_movieclip_set_sound_callback`](../include/flashvm/movieclip.h#L26). Callback типа
[`FVM_MovieClipSoundCallback`](../include/flashvm/movieclip.h#L21) получает `(context, clip, event_index, userdata)`
при реальном входе в кадр. Аргумент clip указывает вошедший в кадр экземпляр.
Нулевой индекс подходит для [`fvm_swf_sound_event_at`](../include/flashvm/swf_sound.h#L73)
и [`fvm_swf_sound_mixer_submit`](../include/flashvm/swf_sound_mixer.h#L95) фильма, входящего в кадр. Хост выбирает микшер,
геометрию PCM и очередь устройства. Скрытых устройств/потоков нет.
[Микшер](SWF_SOUND_MIXER.ru.md), [исполняемый C89 пример](../examples/multimedia/swf_event_mixer/README.md).

## Загрузка и проверка источника

Для SWF с этими тегами сначала вызовите [`fvm_load_memory`](../include/flashvm/flashvm.h#L90), затем
[`fvm_movieclip_load_swf`](../include/flashvm/movieclip.h#L130) с тем же файлом. Эквивалентные FWS/CWS сравниваются как
canonical FWS. Отсутствующий/другой source даёт INVALID_ARGUMENT и null clip.
Проверяются определения, разрешение ресурсов и SOUNDINFO, но импорт не декодирует
и не играет PCM. Кодек может быть принят как метаданные, а затем отвергнут
микшером при исполнении. Sound ID нельзя одновременно использовать как другой
символ или помещать в display list. `loadMovie` и `MovieClipLoader.loadClip`
связывают новую шкалу с каноническими байтами её фильма. В звуковом callback
запросы событий и метаданных читают эти байты. Callback может создать нативный
голос, который владеет данными. Заимствованный указатель SoundData действует
до возврата из callback. SoundStreamHead/Block спрайтов и звук через ImportAssets
обрабатываются отдельно.
Для файлов без звука используется обычный импорт.

[GC:] Граф кадров хранит порядковые индексы и полную копию canonical source в ASCII
hex. Шкалы спрайтов получают доступ к источнику через общую библиотеку клипа.
Указатели нативных обработчиков и микшера хранятся отдельно. Перед доставкой
событий владелец сверяет байты корневого фильма с источником контекста либо
восстанавливает собственные канонические байты отдельно загруженного фильма.
Время работы зависит от длины источника. Hex занимает удвоенную длину source плюс managed/контейнерные
расходы; при импорте дополнительно есть временные decoded/string буферы. Старые
decode/graph limits действуют, нового общего memory budget этот API не обещает.
Дальнейший prepared index может уменьшить эту стоимость с сохранением проверки.

После reload другого SWF старый корневой визуальный граф остаётся, но его звук даёт
INVALID_ARGUMENT. Загрузка исходных canonical bytes позволяет повторный явный
вход в кадр. Reload во время callback запрещён. Хост должен root/pin клип.

## Контракт регистрации и callback

`fvm_movieclip_set_sound_callback(context, callback, userdata)` заимствует оба
указателя до замены/уничтожения context; не выделяет память и не освобождает
userdata. Null callback отменяет регистрацию, userdata игнорируется. Для живого
context на его владеющем потоке возвращает OK. Null/терминальная фаза GC/destroy
или регистрация внутри звукового callback дают INVALID_ARGUMENT, прежняя
регистрация сохраняется. Настройка относится к context, отдельно от графов клипов
и context audio channels.

Callback синхронный на VM-потоке под native-call GC barrier. Разрешены запросы
метаданных и submit в host mixer. Нельзя менять граф кадров/клипа, исполнять script
или уничтожать используемые runtime/host ресурсы. Context destroy уже блокируется
native barrier. Рекурсивные [`fvm_movieclip_advance`](../include/flashvm/movieclip.h#L167), смена callback и
[`fvm_load_memory`](../include/flashvm/flashvm.h#L90) во время доставки возвращают INVALID_ARGUMENT. Userdata должно
жить до возврата. C++ bad_alloc преобразуется в OUT_OF_MEMORY, прочие исключения —
ERROR, возвращённый статус передаётся без изменения. Busy снимается на любом выходе.

## Порядок исполнения и ошибки

При фактическом входе сначала применяется визуальная сцена, вход отмечается
использованным, доставляются StartSound по порядку source, затем выполняются
DoAction этого кадра. Далее сохраняется существующий порядок onEnterFrame/children.
Восстановление визуального состояния при goto/loop не запускает звуки пропущенных
кадров. Уже введённый остановленный кадр не повторяет звук на каждом host tick.
Явный seek в тот же кадр и естественный цикл создают новый вход и новую доставку.
Звуковые флаги исполняет микшер; callback сам не владеет голосами. Интерпретатор
и JIT используют общий путь доставки перед frame actions.

Если callback не установлен, звуковой вход даёт UNSUPPORTED вместо молчаливого
пропуска. Несовпадение source, OOM или ошибка callback прерывают advance до DoAction.
Уже применённая сцена и предыдущие успешные host callbacks не откатываются. Вход
уже использован: автоматический повтор мог бы продублировать голоса/внешний I/O.
Прервите playback либо явно seek/retry с восстановлением host state. Одна новая
регистрация не повторяет ошибочный кадр. Отката hardware queue, frame skipping,
resampling и hard real-time deadline нет. AVM1 StopSounds всё ещё действует на
context audio channels; очистку независимого mixer/device обеспечивает host stop bridge.

## Перенос и проверки

Frame/source данные переносятся как managed edges. Получатель регистрирует
собственный callback и микшер и загружает исходный SWF для напрямую связанного
корня. Исходный context после переноса можно уничтожить. Это проверяется
через serialization, GC, pin и явный retry после отсутствующего callback.
Также проверяются Stop, goto, повторный вход, loop, порядок событий, reload,
исключения/повторный вход, OOM импорта, duplicate ID, неверные флаги, попытка
placement звука, повреждённые звуковые события спрайта, FWS/CWS и реальные interpreter/JIT
счётчики. C89 учебник проверяет manual/timeline режимы по точным PCM-байтам.
Это software-проверки, не слышимый вывод или нативная приёмка других ОС.
[Связывание Sound и управление клипом](AVM1_SOUND.ru.md) используют
тот же словарь. Настольный тест PCM размещает спрайт со звуком и проверяет
его настройки независимо от звукового события корня. Тест также проверяет
звук отдельно загруженного фильма при тихом родителе и при одновременном
воспроизведении разных звуков с одинаковым ID. Загруженный клип сохраняет
громкость, а его команда остановки оставляет звук родителя активным.
Для отдельно загруженных звуков SyncNoMultiple проверяет активные голоса микшера.

[Снимки звуковых событий](SOUND_SNAPSHOT.ru.md) — v0.637.

Каноническая проверка всех sound-bound входов, включая пустые кадры: [v0.640](SOUND_SNAPSHOT.ru.md#канонический-кадр-v0640).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../include/flashvm/flashvm.h#L90) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:167](../include/flashvm/movieclip.h#L167) |
| `fvm_movieclip_load_swf` | function | [include/flashvm/movieclip.h:130](../include/flashvm/movieclip.h#L130) |
| `fvm_movieclip_set_sound_callback` | function | [include/flashvm/movieclip.h:26](../include/flashvm/movieclip.h#L26) |
| `FVM_MovieClipSoundCallback` | callback typedef | [include/flashvm/movieclip.h:21](../include/flashvm/movieclip.h#L21) |
| `fvm_swf_sound_event_at` | function | [include/flashvm/swf_sound.h:73](../include/flashvm/swf_sound.h#L73) |
| `fvm_swf_sound_mixer_submit` | function | [include/flashvm/swf_sound_mixer.h:95](../include/flashvm/swf_sound_mixer.h#L95) |
<!-- source-links:end -->
