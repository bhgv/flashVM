# Animation, input and event audio / Анимация, ввод и событийный звук

**Build:** executable files are generated from source; see [source-only builds](../../../../docs/SOURCE-ONLY.md).


Три готовых SWF8 для ручной проверки настоящего плеера, без внешнего AS-компилятора.
**Это исполняемые SWF, не эскизы.** [make_movies.py](make_movies.py) подробно
показывает самостоятельную запись RECT, MATRIX, Shape3/Sprite, PCM/ADPCM и AVM1.
Пересоздание: `python3 make_movies.py` (Python 3, только стандартная библиотека).
Файлы перезаписываются рядом с генератором. Сам генератор устройств не открывает.

Three runnable 640×360, 24 fps, 120-frame SWF8 movies. All loop every five seconds
in the default single-file player. Keyboard controls use the explicit **Key polling
subset**; pointer/buttons/counters use the documented **HostInput player extension**.
This is not complete Flash Key/Mouse/button compatibility.
[Full EN guide](../../../doc/PLAYER_TEST_BUILDS.md) /
[RU](../../../doc/PLAYER_TEST_BUILDS.ru.md).

v0.597: `--mute` now plays the three sound-bearing movies without opening an audio
device or failing at StartSound; interpreter/JIT CLI checks run 120 frames each.
`--mute` теперь запускает все три ролика без аудиоустройства и отказа на StartSound.
[EN contract](../../../doc/PLAYER_POINTER.md#muted-movie-playback) /
[RU](../../../doc/PLAYER_POINTER.ru.md#ролики-без-звука).

v0.592: SWF 02 uses Selection.setFocus("_root") after focusEnabled setup.
Root onKeyDown/onKeyUp counters are separate from the Key listener; root-focused
releases increase the blue box height. The player installs the SWF6–8 subset.
Audio assets/encoding are unchanged. [EN](../../../doc/SELECTION.md) / [RU](../../../doc/SELECTION.ru.md).

v0.592: SWF 02 сам выбирает корень через Selection; отдельные счётчики корневых
событий не смешиваются со слушателем Key. Отпускание увеличивает высоту синего
квадрата. Это не автоматический выбор мышью/Tab. Звуковые данные прежние.

v0.583: PCM подаётся отдельным worker с запасом по реальному блоку устройства;
[причина изменения и ограничения](../../../doc/PLAYER_TEST_BUILDS.ru.md#исправление-звука-android-в-v0583).

v0.588: the ADPCM encoder preserves its adapted step index at internal block
headers, avoiding overload near the end of the 880 Hz tone. Rebuild all three
SWFs together; [diagnosis and regression checks](../../../doc/PLAYER_AUDIO_DIAGNOSTICS.md#v0588-adpcm-fixture-block-restarts).

v0.588: кодировщик ADPCM сохраняет адаптивный индекс между блоками, устраняя
перегрузку кодирования ближе к концу тона 880 Гц. Пересоздавайте все три SWF;
[подробности и проверка](../../../doc/PLAYER_AUDIO_DIAGNOSTICS.ru.md#v0588-границы-блоков-тестового-adpcm-тона).

v0.589: test 02 calls `Key.isDown` for arrows/Space and `Key.getCode` for its
indicator. The host explicitly installs the polling subset before loading;
[EN](../../../doc/KEYBOARD.md) / [RU](../../../doc/KEYBOARD.ru.md).

v0.590: a movie-owned Key observer registers once across loops; presses grow the
green marker vertically and releases shift it down. Short taps update both
counters through [ordered listeners](../../../doc/KEYBOARD_LISTENERS.md) /
[RU](../../../doc/KEYBOARD_LISTENERS.ru.md). Existing arrows/Space remain polled.

## Tests / Тесты

| File | What to check / Что проверять |
| --- | --- |
| `01-animation-audio.swf` | Оранжевый квадрат движется вправо и по синусоиде; синий движется навстречу. Раз в пять секунд начинается новая последовательность трёх тонов. Не требует ввода. |
| `02-input-audio.swf` | Оранжевая анимация продолжается. Стрелки двигают синий квадрат; Space увеличивает его по X, отпускание восстанавливает размер. Розовый квадрат следует мыши/основному касанию и расширяется при удержании кнопки. Зелёный индикатор меняет X по коду последней клавиши. Жёлтый с каждым кликом смещается на 20 px. |
| `03-stop-sounds.swf` | Начальный 440 Hz тон отменяется в том же кадре; loop начинается на кадре 24 и обрывается на 30. Поздние stereo/ADPCM звучат как в 01; анимация продолжается. Проверяет StopSounds в interpreter/JIT. |

Кликните окно для фокуса клавиатуры. Зажмите стрелку примерно на полсекунды.
Короткие нажатия между кадрами сохраняются в счётчиках, но held-флаг может уже
успеть вернуться в ноль. Синий/индикаторы не ограничены краями: они могут уйти
за сцену; перезапустите тест для сброса. На Android касание заменяет основную
кнопку мыши; стрелкам нужна физическая/BT/USB клавиатура. Экранная клавиатура и
мультитач-жесты в этом тестовом APK не предоставляются.

At frame 0: quiet 440 Hz U8 mono PCM/11025 Hz. Frame 24: four loops; frame 26:
no-multiple does not add a duplicate voice; frame 36: stop-by-ID truncates the
loop. Frame 72: S16 little-endian stereo/44100 Hz, 660 Hz left and 990 Hz right.
Frame 96: four-bit SWF ADPCM mono/44100 Hz, approximately 880 Hz. Every source
has a short fade to reduce clicks. Resampling targets 48000 Hz stereo. On
headphones the stereo tone should differ between channels. Loop transitions
and queue latency are not sample-accurate synchronization acceptance.

## Launch / Запуск

Из распакованного Linux-пакета / from the Linux binary package:

```sh
chmod +x flashvm_player run-interpreter.sh run-jit.sh
./run-interpreter.sh
./run-jit.sh
./flashvm_player --no-jit --stats tests/01-animation-audio.swf
./flashvm_player --jit --stats tests/02-input-audio.swf
./flashvm_player --jit --mute --frames 120 --stats tests/02-input-audio.swf
```

Windows: двойной клик `run-interpreter.bat` / `run-jit.bat`; окно консоли сохраняет
ошибки после выхода. Или из папки пакета:

```bat
flashvm_player.exe --no-jit --stats tests\01-animation-audio.swf
flashvm_player.exe --jit --stats tests\02-input-audio.swf
```

Android: установить APK, выбрать один из шести пунктов (три теста × два режима).
Mute отключает открытие устройства. Back закрывает текущий тест. Возврат из фона
возобновляет сцену; удерживаемые кнопки сбрасываются при уходе в фон.
Используется приватная копия встроенного SWF: разрешения storage/mic/network не нужны.

## Implementation and limits / Реализация и ограничения

Каждая управляемая фигура обёрнута в DefineSprite: GetProperty/SetProperty
применяются к MovieClip, а не к сырому shape instance. Имена pointer/box/key/click
разрешаются обычным AVM1 lookup. Снимок HostInput публикуется перед advance;
AVM1 выполняет перемещение внутри interpreter/JIT. Движение оранжевого квадрата
записано timeline-тегами; его наличие само по себе не доказывает исполнение AS.
Исполняемые тела содержат AVM1, а `--stats` показывает фактические native entries.

The host owns window/input snapshots and audio queue separately from the VM.
Input and movie roots are pinned until cleanup. StartSound callbacks prepare
native mixer voices; PCM is copied into SDL, then producer/mixer/device are
closed before SDL shutdown. No tutorial assertions or hidden file/device writes
exist in the generator. The real player explicitly opens playback on launch;
`--mute` avoids it. Errors are visible, not converted to fake successful playback.

Здесь проверяются root StartSound, loops/no-multiple/stop-by-ID, PCM8/PCM16/ADPCM,
а также StopSounds в третьем тесте; MP3/AAC/video, sprite sound и AS Sound
не поддерживаются этим примером. [Контракт StopSounds](../../../doc/AUDIO_STOP_BINDINGS.ru.md). Видео-такты и PCM device clock независимы;
изменение --speed/--fps не меняет высоту звуков. Качество/кодеки/фильтры, отсутствующие
в player-jit профиле, не входят в эти пакеты. JIT может иметь fallback на других
роликах; наличие --jit не означает полную native-компиляцию любого SWF.

## Demonstrated API / Используемые API

The generator directly writes public SWF records/AVM1 bytes. The player exercises
these individual C APIs; ownership and error contracts are in the linked guides.

| API | Behavior / Где читать |
| --- | --- |
| [`fvm_movieclip_advance`](../../../include/flashvm/movieclip.h#L167) | Выполняет очередной реальный кадр и его AVM1; [desktop host](../../../doc/DESKTOP_FRONTEND.md). |
| [`fvm_movieclip_render_view`](../../../include/flashvm/movieclip.h#L186) | Растеризует сцену с отдельной viewport-проекцией; [render contract](../../../doc/DESKTOP_FRONTEND.md#new-public-vm-api). |
| [`fvm_input_set_pointer`](../../../include/flashvm/input.h#L91) | Публикует scene/world координаты без callback; [input](../../../doc/INPUT_POINTER.md). |
| [`fvm_set_global`](../../../include/flashvm/value.h#L129) | Привязывает HostInput в context; [API index](../../../doc/API_INDEX.md). |
| [`fvm_object_set`](../../../include/flashvm/value.h#L106) | Обновляет отдельные scalar-поля host-снимка перед кадром; [API index](../../../doc/API_INDEX.md). |
| [`fvm_movieclip_set_sound_callback`](../../../include/flashvm/movieclip.h#L26) | Синхронно доставляет настоящий root StartSound до DoAction; [contract](../../../doc/MOVIECLIP_SOUND.md). |
| [`fvm_swf_sound_mixer_submit`](../../../include/flashvm/swf_sound_mixer.h#L95) | Готовит независимый native voice или применяет stop/no-multiple; [mixer](../../../doc/SWF_SOUND_MIXER.md). |
| [`fvm_swf_sound_mixer_create_configured`](../../../include/flashvm/swf_sound_mixer.h#L69) | Выделяет bounded mixer и явно выбирает 48 kHz stereo conversion; [conversion](../../../doc/SWF_SOUND_CONVERSION.md). |
| [`fvm_swf_sound_output_pump`](../../../include/flashvm/swf_sound_output.h#L148) | Готовит/повторяет один PCM-блок; [output](../../../doc/SWF_SOUND_OUTPUT.md#pump-and-retry). |
| [`fvm_swf_sound_output_pause`](../../../include/flashvm/swf_sound_output.h#L174) | Управляет потреблением при воспроизведении/Android background; [pause](../../../doc/SWF_SOUND_OUTPUT.md#pause-and-copied-clock). |
| [`fvm_swf_sound_output_stop`](../../../include/flashvm/swf_sound_output.h#L184) | Удаляет очередь, pending и голоса перед закрытием; [stop](../../../doc/SWF_SOUND_OUTPUT.md#stop-and-close). |
| [`fvm_audio_sdl_queue_open`](../../../include/flashvm/swf_sound_output.h#L210) | Открывает настоящий output; host владеет device, SDK failure передаётся наружу; [SDL](../../../doc/SWF_SOUND_OUTPUT.md#sdl2-native-bridge). |
| [`fvm_audio_sdl_queue_close`](../../../include/flashvm/swf_sound_output.h#L232) | Закрывает device до SDL_Quit; [cleanup](../../../doc/SWF_SOUND_OUTPUT.md#sdl2-native-bridge). |
| [`fvm_execution_set_mode`](../../../include/flashvm/execution_mode.h#L79) | Выбирает interpreter/automatic JIT с явной проверкой доступности; [execution](../../../doc/API_INDEX.md). |
| [`fvm_execution_get_stats`](../../../include/flashvm/execution_mode.h#L92) | Возвращает фактические execution counters, не состояние CLI-флага; [API index](../../../doc/API_INDEX.md). |
| [`fvm_gc_pin`](../../../include/flashvm/gc.h#L60) / [`fvm_gc_unpin`](../../../include/flashvm/gc.h#L70) | Закрепляют/освобождают managed root и HostInput на срок host-владения; [GC](../../../doc/GC_NATIVE_ROOTS.md). |

[Каталог](../../README.md#example-player-animation_audio).


v0.584: [PCM/WAV диагностика и отправка ZIP с Android](../../../doc/PLAYER_AUDIO_DIAGNOSTICS.ru.md).


v0.585: SDL AudioTrack вместо AAudio; [диагноз, проверка и новый тестовый ключ](../../../doc/PLAYER_AUDIO_DIAGNOSTICS.ru.md#v0585-переход-на-audiotrack). Старое тестовое приложение нужно удалить перед установкой APK с новым ключом.


v0.586: [согласование фактического audio quantum](../../../doc/PLAYER_AUDIO_DIAGNOSTICS.ru.md#v0586-публикация-согласованного-блока-устройства); обновление поверх 0.585 с тем же ключом подписи.

## v0.587: release at explicit stops

The player selects [`FVM_SWF_SOUND_MIXER_DECLICK`](../../../include/flashvm/swf_sound_mixer.h#L26) and configures a 240-frame output
release. Natural source tones and SWF bytes are unchanged; no global PCM filter.
Stop-by-ID fades for five milliseconds; StopSounds uses an observed consumed
boundary. [EN](../../../doc/PLAYER_AUDIO_RELEASE.md) /
[RU](../../../doc/PLAYER_AUDIO_RELEASE.ru.md). Hardware continuity still needs listening.

| API | Individual behavior and documentation |
| --- | --- |
| [`fvm_swf_sound_output_set_release`](../../../include/flashvm/swf_sound_output.h#L188) | Optional history before worker start; [configuration/OOM](../../../doc/PLAYER_AUDIO_RELEASE.md#fvm_swf_sound_output_set_release). |
| [`fvm_swf_sound_output_stop_release`](../../../include/flashvm/swf_sound_output.h#L196) | Context stop callback clears and queues a bounded tail; [failure/retry/limits](../../../doc/PLAYER_AUDIO_RELEASE.md#fvm_swf_sound_output_stop_release). |

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_audio_sdl_queue_close` | function | [include/flashvm/swf_sound_output.h:232](../../../include/flashvm/swf_sound_output.h#L232) |
| `fvm_audio_sdl_queue_open` | function | [include/flashvm/swf_sound_output.h:210](../../../include/flashvm/swf_sound_output.h#L210) |
| `fvm_execution_get_stats` | function | [include/flashvm/execution_mode.h:92](../../../include/flashvm/execution_mode.h#L92) |
| `fvm_execution_set_mode` | function | [include/flashvm/execution_mode.h:79](../../../include/flashvm/execution_mode.h#L79) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../../../include/flashvm/gc.h#L60) |
| `fvm_gc_unpin` | function | [include/flashvm/gc.h:70](../../../include/flashvm/gc.h#L70) |
| `fvm_input_set_pointer` | function | [include/flashvm/input.h:91](../../../include/flashvm/input.h#L91) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:167](../../../include/flashvm/movieclip.h#L167) |
| `fvm_movieclip_render_view` | function | [include/flashvm/movieclip.h:186](../../../include/flashvm/movieclip.h#L186) |
| `fvm_movieclip_set_sound_callback` | function | [include/flashvm/movieclip.h:26](../../../include/flashvm/movieclip.h#L26) |
| `fvm_object_set` | function | [include/flashvm/value.h:106](../../../include/flashvm/value.h#L106) |
| `fvm_set_global` | function | [include/flashvm/value.h:129](../../../include/flashvm/value.h#L129) |
| `fvm_swf_sound_mixer_create_configured` | function | [include/flashvm/swf_sound_mixer.h:69](../../../include/flashvm/swf_sound_mixer.h#L69) |
| `FVM_SWF_SOUND_MIXER_DECLICK` | macro / define | [include/flashvm/swf_sound_mixer.h:26](../../../include/flashvm/swf_sound_mixer.h#L26) |
| `fvm_swf_sound_mixer_submit` | function | [include/flashvm/swf_sound_mixer.h:95](../../../include/flashvm/swf_sound_mixer.h#L95) |
| `fvm_swf_sound_output_pause` | function | [include/flashvm/swf_sound_output.h:174](../../../include/flashvm/swf_sound_output.h#L174) |
| `fvm_swf_sound_output_pump` | function | [include/flashvm/swf_sound_output.h:148](../../../include/flashvm/swf_sound_output.h#L148) |
| `fvm_swf_sound_output_set_release` | function | [include/flashvm/swf_sound_output.h:188](../../../include/flashvm/swf_sound_output.h#L188) |
| `fvm_swf_sound_output_stop` | function | [include/flashvm/swf_sound_output.h:184](../../../include/flashvm/swf_sound_output.h#L184) |
| `fvm_swf_sound_output_stop_release` | function | [include/flashvm/swf_sound_output.h:196](../../../include/flashvm/swf_sound_output.h#L196) |
<!-- source-links:end -->
