# Реестр выполнения / Compatibility status

## v0.2450

The IDE writes compound SVG fills with the nonzero winding rule for both AS2 and AS3
movies. The linker emits a SWF 10 DefineShape4 record for that rule. The player
accepts SWF 10 scenes with this extension under its existing tag and script
profiles. [Scene linker](../../linker/swl_link_scene.md)

IDE сохраняет ненулевое правило составных заливок SVG в роликах AS2 и AS3. Линкер
записывает для этого DefineShape4 в SWF 10. Плеер принимает сцены SWF 10 с
этим расширением в пределах действующих профилей тегов и сценариев.
[Линкер сцен](../../linker/swl_link_scene.ru.md)

## v0.1971

The optional host layer profile retains local MovieClip images for Clutter3D
composition. A transform or host opacity change reuses the texture. Ordinary
full-frame rasterization remains available for scene structures that require it.
[Host layers](HOST_LAYERS.md)

Необязательный профиль хранит локальные изображения MovieClip для композиции
Clutter3D. Сдвиг, масштаб и прозрачность хоста переиспользуют текстуру. Для
сложной структуры сцены доступна растеризация полного кадра.
[Слои хоста](HOST_LAYERS.ru.md)

## v0.1960

The host can grant one SDL microphone to a local SWF. `NetStream.attachAudio`
publishes gain-adjusted mono PCM with timestamps from the same clock as
camera video. Detachment clears pending audio and leaves video active.
The SDL file-input fixture verifies samples, timestamps, detachment and a
rate change. A Linux vivid guest publishes both tracks in the interpreter
and JIT. Physical output latency still needs measurement.
[Microphone](AVM1_MICROPHONE.md)

Хост разрешает локальному SWF один микрофон SDL. `NetStream.attachAudio`
публикует PCM моно с учётом усиления и с метками тех же часов, что и видео
камеры. Отсоединение отменяет ожидающий звук и сохраняет видео. Тест SDL
с файловым входом проверяет отсчёты, метки, отсоединение и смену частоты.
В гостевом Linux драйвер vivid проверен при публикации обеих дорожек в
интерпретаторе и JIT. Задержку физического вывода ещё предстоит измерить.
[Microphone](AVM1_MICROPHONE.ru.md)

## v0.1959

Persistent RTMP sessions send AMF0 calls with correlated success and error
responses, and deliver FCSubscribe and FCUnsubscribe notices. NetStream
publishes camera video and AMF0 data with live, record or append requests.
Loopback tests cover IPv6, a trusted TLS connection, an unknown certificate
and a certificate with the wrong name. The V4L2 vivid test receives and
decodes camera frames published by both the interpreter and JIT.
[RTMP](AVM1_NET_STREAM.md)

Mixed-face RTL HTML retains first-line indentation and tab positions during
justification. The layout test checks the tab stop and wrapped line extent
with tracking and two font sizes. [Authored text](SWF_AUTHORED_TEXT.md)

Постоянные сессии RTMP передают вызовы AMF0, сопоставляют ответы и ошибки
и доставляют уведомления FCSubscribe и FCUnsubscribe. NetStream публикует
видео камеры и данные AMF0 с режимами live, record и append. Тесты loopback
охватывают IPv6, доверенное TLS-соединение, неизвестный сертификат и
сертификат с чужим именем. Тест V4L2 vivid принимает и декодирует кадры,
опубликованные интерпретатором и JIT. [RTMP](AVM1_NET_STREAM.ru.md)

HTML справа налево с разными шрифтами сохраняет отступ первой строки и
позиции табуляции при выравнивании. Тест проверяет позицию табуляции и
ширину перенесённой строки с межбуквенным интервалом и двумя размерами
шрифта. [Текст из SWF](SWF_AUTHORED_TEXT.ru.md)

## v0.1958

Mixed-face HTML uses the paragraph's bidirectional order through wrapping.
Tests cover Hebrew and Latin in the same paragraph, and Arabic joining
across a font size boundary. The layout retains a common baseline on each
line. [Authored text](SWF_AUTHORED_TEXT.md)

The Linux desktop has an optional persistent RTMP receiver. The loopback
test plays two streams and releases each stream ID over one TCP connection
in the interpreter and JIT. The FLV mixer appends submitted PCM without
resetting the resampler. Four PCM markers 400 ms apart retained their
spacing in FlashVM and Macromedia Flash Player 8.0.22 under Wine, with a
paced PCM capture. [FLV and RTMP](AVM1_NET_STREAM.md)

HTML с разными шрифтами сохраняет двунаправленный порядок абзаца при
переносе. Тесты охватывают иврит и латиницу в одном абзаце и соединения
арабских букв при смене размера. У каждой строки общая базовая линия.
[Текст в SWF](SWF_AUTHORED_TEXT.ru.md)

Настольная сборка Linux поддерживает постоянный приём RTMP. Тест loopback
проигрывает два потока и освобождает их идентификаторы через одно
TCP-соединение в интерпретаторе и JIT. Микшер FLV дополняет PCM с сохранением
фазы преобразования частоты. Четыре PCM-метки с шагом 400 мс сохранили
интервалы в FlashVM и Macromedia Flash Player 8.0.22 под Wine при записи
PCM с заданной частотой. [FLV и RTMP](AVM1_NET_STREAM.ru.md)

## v0.1957

MP3 DefineSound honors signed SeekSamples. Independent FFmpeg PCM comparisons
cover event mixing in the interpreter and JIT. HTML now retains font families
and local variants through edits and graph transfer. Multiline LTR text can
wrap with mixed fonts and sizes. Tests cover registered faces and embedded
catalogs with the same family name in different SWFs.
[MP3](MP3_AUDIO.md) · [HTML](SWF_AUTHORED_TEXT.md)

Progressive FLV with two decoded tracks buffers against their shared lead.
The desktop test holds HTTP while checking the playhead and SDL PCM. Camera
cadence is measured from V4L2 timestamps, including after a mode change in
the Linux vivid driver. Replacing an active RTMP play reports its close
before a new request. The transport tests include stale responses and a
replacement requested inside the callback.
[FLV and RTMP](AVM1_NET_STREAM.md) · [Camera](AVM1_CAMERA.md)

MP3 DefineSound учитывает знаковый SeekSamples. Смешанный PCM событий
сверен с FFmpeg в интерпретаторе и JIT. HTML сохраняет семейства и
начертания шрифтов после редактирования и переноса графа. Многострочные
поля слева направо переносят текст с разными шрифтами и размерами.
Тесты охватывают системные шрифты и каталоги с одинаковым именем
семейства в разных SWF.
[MP3](MP3_AUDIO.ru.md) · [HTML](SWF_AUTHORED_TEXT.ru.md)

При загрузке FLV с двумя декодируемыми дорожками используется общий
интервал буфера. Настольный тест задерживает HTTP и проверяет позицию
воспроизведения и PCM в SDL. Частота кадров измеряется по меткам V4L2
в том числе после смены режима в драйвере vivid. Повторный запуск
активного RTMP-потока сообщает о закрытии до нового запроса. Тесты
проверяют просроченные ответы и замену потока из обработчика закрытия.
[FLV и RTMP](AVM1_NET_STREAM.ru.md) · [Камера](AVM1_CAMERA.ru.md)

## v0.1956

The root and sprite MP3 decoders apply signed header latency once and share
the normalized seek map. A negative value adds leading silent PCM. Sound
controls on enclosing MovieClips combine their stereo routing with descendant
event and stream voices, including voices already playing.
[MP3](MP3_AUDIO.md) · [Child sound](MOVIECLIP_SOUND.md)

Unwrapped HTML text keeps mixed sizes across hard line breaks. Linux can list
eligible V4L2 devices and change the mode of an explicitly granted camera.
An opt-in RTMP build can grant a single application to a local SWF by exact
address. The direct receive path is also exercised with a named host.
[Text](SWF_AUTHORED_TEXT.md) · [Camera](AVM1_CAMERA.md) · [RTMP](AVM1_NET_STREAM.md)

Декодеры MP3 для корня и спрайтов однократно применяют знаковую задержку и
используют общую карту перемотки. Отрицательное значение добавляет тишину
перед первым сэмплом. Настройки Sound родительского MovieClip объединяются
с матрицей дочернего клипа, в том числе у уже играющих звуков.
[MP3](MP3_AUDIO.ru.md) · [Дочерний звук](MOVIECLIP_SOUND.ru.md)

HTML сохраняет размеры шрифта в строках с явными разрывами. В Linux можно
показать список подходящих устройств V4L2 и сменить режим разрешённой
камеры. Сборка с RTMP позволяет указать точный адрес одного приложения
для локального SWF. Приём проверяется и по имени узла.
[Текст](SWF_AUTHORED_TEXT.ru.md) · [Камера](AVM1_CAMERA.ru.md) · [RTMP](AVM1_NET_STREAM.ru.md)

## v0.1955

Child MP3 timeline jumps apply the signed sample position from the root stream
resolver. Backward starts can use the earlier prepared audio and forward skips
wait for each authored block. FFmpeg sample comparisons cover child sprites and
loaded SWFs in both execution modes. [Child audio](MOVIECLIP_SOUND.md)

SWF 8 `getBounds()` and `getRect()` project the local envelope of a clip,
including children, into the requested coordinates. Direct `Push` in SWF 8
retains overlong-encoded interior zero units. HTML sizes support relative
changes and the legacy decimal and clamp rules. Device-only movies can create
their first TextField without an embedded font catalog. Flash Player 7 and 8 traces
cover these version-dependent cases.
[Bounds](STROKE_BOUNDS.md) · [AVM1 probes](SWF_REFERENCE_RUNNER.md) · [HTML](SWF_AUTHORED_TEXT.md)

При переходе по дочерней шкале MP3 применяется знаковая точка из общего
расчёта для корневого потока. Переход назад может использовать подготовленный
звук предыдущего блока, а переход вперёд дожидается входа в нужный кадр.
Сэмплы спрайтов и загруженных SWF сверены с FFmpeg в обоих режимах.
[Дочерний звук](MOVIECLIP_SOUND.ru.md)

В SWF 8 `getBounds()` и `getRect()` преобразуют локальный прямоугольник клипа
с дочерними элементами в запрошенную систему координат. Прямой `Push`
сохраняет внутренние нули с длинной кодировкой. В HTML поддержаны относительные
размеры, десятичные префиксы и ограничения диапазона Flash. Фильм с системным
шрифтом может создать первое поле без каталога встроенных шрифтов. Проверены
зависимые от версии сценарии в Flash Player 7 и 8.
[Границы](STROKE_BOUNDS.ru.md) · [Пробы AVM1](SWF_REFERENCE_RUNNER.md) · [HTML](SWF_AUTHORED_TEXT.ru.md)

## v0.1954

The desktop mixer decodes ADPCM and MP3 streams in sprites and loaded child
SWFs. Desktop sessions that allow later child loads prepare the root mixer at
startup. This lets a child stream join the device queue during playback.
[Child audio streams](MOVIECLIP_SOUND.md)

The Linux player accepts `--camera /dev/videoN` for an explicitly trusted
local movie. It obtains progressive YUYV frames through V4L2 and presents them
through the existing host Camera binding. An optional libcurl transport
receives RTMP from a numeric loopback address for a directly loaded local
SWF 8 with UseNetwork. [Camera](AVM1_CAMERA.md) · [RTMP](AVM1_NET_STREAM.md#receive-from-a-local-rtmp-application)

The Linux GTK 3 picker also supports confirmed FileReference uploads
and downloads to the movie origin over HTTP(S). Downloads publish the
selected file atomically without replacing an existing entry.
[Host services](AVM1_HOST_SERVICES.md)

AVM1 applies SWF 5 byte rules to `String.fromCharCode` and historical UTF-8
recovery to `Push` and `ConstantPool` string literals in SWF 6–8. Stroke
pixel hinting works in AS2, Shape4 and MorphShape2. HTML text supports mixed
sizes on an unwrapped left-to-right line with a shared baseline.
[AVM1 strings](SWF_REFERENCE_RUNNER.md) · [Stroke styles](SCRIPT_STROKE_STYLES.md) · [Text](SWF_AUTHORED_TEXT.md)

Настольный микшер декодирует ADPCM и MP3 в спрайтах и загруженных дочерних
SWF. Плеер заранее готовит корневой микшер при разрешённой дальнейшей
загрузке клипов. Дочерний поток может подключиться к очереди устройства
во время воспроизведения. [Дочерние потоки](MOVIECLIP_SOUND.ru.md)

Плеер Linux принимает `--camera /dev/videoN` для явно доверенного локального
фильма. Он получает прогрессивные кадры YUYV через V4L2 и показывает их
через Camera хоста. Опциональный транспорт libcurl принимает RTMP с
адреса loopback для локального SWF 8 с UseNetwork.
[Камера](AVM1_CAMERA.ru.md) · [RTMP](AVM1_NET_STREAM.ru.md)

Диалог GTK 3 в Linux поддерживает подтверждаемые операции FileReference
по HTTP(S) в пределах источника фильма. Загрузка публикует выбранный
файл атомарно и сохраняет уже существующие записи.
[Сервисы контейнера](AVM1_HOST_SERVICES.ru.md)

`String.fromCharCode` применяет байтовые правила SWF 5. Для строковых
литералов `Push` и `ConstantPool` в SWF 6–8 действует историческая обработка
ошибок UTF-8. AS2, Shape4 и MorphShape2 поддерживают привязку штрихов к
пиксельной сетке. HTML-текст поддерживает смешанные размеры в одной строке
слева направо без переноса с общей базовой линией.
[Строки AVM1](SWF_REFERENCE_RUNNER.md) · [Штрихи](SCRIPT_STROKE_STYLES.ru.md) · [Текст](SWF_AUTHORED_TEXT.ru.md)

## v0.1953

The desktop mixer plays uncompressed PCM SoundStreamHead2/Block in authored
sprites and separately loaded child SWFs. Timeline playback authorizes each
block, and the stream preserves resampling phase across adjacent blocks.
Clip gain, stop/play, seek and unload have exact-sample regressions.
[Child audio streams](MOVIECLIP_SOUND.md)

The host can register a Camera and copy live RGBA frames into placed
Video instances. Camera.names and Camera.get expose the authorized source.
Mute, detach and revocation clear the displayed picture and release removed
targets. [Host Camera](AVM1_CAMERA.md)

Linux desktop builds can opt into a GTK 3 native chooser for FileReference
and FileReferenceList. Browsing uses a user input event, with results and
metadata delivered by the player owner loop. [Container services](AVM1_HOST_SERVICES.md)

Line strokes support normal, none, horizontal and vertical scaling from
ActionScript and authored Shape4 or MorphShape2 styles. DefineText and
DefineText2 resolve imported DefineFont2/3 resources, including re-exports
under remapped IDs. [Shared fonts and authored text](SWF_AUTHORED_TEXT.md)

AVM1 string actions apply early byte rules and preserve lone UTF-16 units
in the later profiles. ActionCall resolves qualified clip paths and named
frame labels while preserving playback position. The original Flash 7/8
probes match the interpreter and native JIT. [AVM1 reference runner](SWF_REFERENCE_RUNNER.md)

Настольный микшер играет несжатые PCM-потоки SoundStreamHead2/Block в
авторских спрайтах и отдельно загруженных дочерних SWF. Шкала разрешает
вывод каждого блока. Между соседними блоками сохраняется фаза изменения
частоты. Громкость клипа, остановка, продолжение, перемотка и выгрузка
проверены по отсчётам. [Дочерние потоки](MOVIECLIP_SOUND.ru.md)

Хост может зарегистрировать Camera и передавать кадры RGBA в размещённый
Video. Camera.names и Camera.get показывают разрешённый источник.
Отключение, отсоединение и отзыв доступа очищают кадр и освобождают
удалённые со сцены объекты. [Камера хоста](AVM1_CAMERA.ru.md)

В настольных сборках Linux можно включить системный диалог GTK 3 для
FileReference и FileReferenceList. Выбор начинается из события пользователя.
Результаты и метаданные доставляются в потоке-владельце плеера.
[Сервисы контейнера](AVM1_HOST_SERVICES.ru.md)

Штрихи поддерживают масштабирование normal, none, horizontal и vertical
в ActionScript, Shape4 и MorphShape2. DefineText и DefineText2 используют
импортированные DefineFont2/3, включая повторный экспорт с другими ID.
[Общие шрифты и текст из SWF](SWF_AUTHORED_TEXT.ru.md)

Строковые команды AVM1 учитывают правила байтов ранних версий и сохраняют
одиночные единицы UTF-16 в поздних профилях. ActionCall разрешает пути
клипов и метки кадров, сохраняя позицию воспроизведения. Пробы оригинальных
Flash 7 и 8 совпали с интерпретатором и машинным JIT.
[Сверка AVM1](SWF_REFERENCE_RUNNER.md)

## v0.1952

Legacy SWF and variable requests use the method encoded by GetURL2. The
desktop player snapshots the selected timeline's form fields for explicit
GET or POST, including numbered levels and replacement of level zero.
[Level actions](FVM_AVM1_MOVIE_LEVEL_ACTION.md) · [Data loading](AVM1_XML_DATA.md)

Sound.attachSound can use audio exports from a separately loaded SWF.
The mixer distinguishes identical asset IDs from different dictionaries.
An attached sound retains its source across unload and can complete or stop
independently. [AVM1 Sound](AVM1_SOUND.md)

Open Shape4 and MorphShape2 strokes keep distinct start and end caps through
draw, hit testing and bitmap caching. DefineFont2/3 exports load through
ImportAssets and ImportAssets2. Editable text uses the importing movie's
font ID and can select a shared family. TextFormat.font also resolves
linkage names in the Flash 8 profile. [Authored text](SWF_AUTHORED_TEXT.md)

AVM1 for-in follows insertion chronology across numeric and named Array
keys. Decoded graph snapshots retain the existing grouped order. Writes to
legacy display properties follow the target-sensitive coercion observed
in Flash Player 7 and 8. The focus rectangle and streaming buffer setting
are available as legacy script properties. SWF4 applies its original numeric
input rules to these settings and to _highquality.

SharedObject can select Adobe AMF0 SOL reference numbering for a host store.
The desktop Adobe profile uses its own filename prefix. The codec preserves
nested aliases and XML identity, and reads the original Flash Player fixture.
[Local SharedObject](AVM1_SHARED_OBJECT.md)

Старые команды загрузки SWF и переменных учитывают метод GetURL2. При
явном GET или POST настольный плеер берёт поля формы с выбранной шкалы,
включая номерные уровни и замену нулевого уровня.
[Команды уровней](FVM_AVM1_MOVIE_LEVEL_ACTION.ru.md) · [Загрузка данных](AVM1_XML_DATA.ru.md)

Sound.attachSound использует экспорт звука из отдельно загруженного SWF.
Микшер различает одинаковые ID из разных словарей. Привязанный звук
сохраняет источник при выгрузке и может завершиться или остановиться
самостоятельно. [Звук AVM1](AVM1_SOUND.ru.md)

Открытые штрихи Shape4 и MorphShape2 сохраняют разные начальный и конечный
торцы при отрисовке, проверке попаданий и растровом кэшировании.
ImportAssets и ImportAssets2 загружают экспортированные DefineFont2/3.
Редактируемое поле использует ID шрифта в импортирующем фильме, скрипт может
выбрать общее семейство. В профиле Flash 8 TextFormat.font принимает имена
связи. [Текст из SWF](SWF_AUTHORED_TEXT.ru.md)

Перебор AVM1 for-in учитывает порядок вставки числовых и именованных
ключей Array. При чтении снимка графа сохраняется прежний порядок по
группам. Преобразования в старых командах записи свойств шкалы
зависят от цели, как во Flash Player 7 и 8. Рамка фокуса и настройка
звукового буфера доступны в виде свойств скрипта. В SWF4 эти настройки и
_highquality применяют исходные правила числового ввода.

Для хоста SharedObject можно выбрать нумерацию ссылок Adobe SOL с AMF0.
Настольный профиль Adobe использует отдельный префикс файлов. Кодек
сохраняет вложенные ссылки и идентичность XML и читает запись оригинального
Flash Player. [Локальный SharedObject](AVM1_SHARED_OBJECT.ru.md)

## v0.1951

Legacy loadMovieNum, unloadMovieNum and GetURL/GetURL2 targeting secondary
levels use the desktop request queue. SWF and variable loads, initial query
variables and same-turn replacement and unload run in interpreter and JIT.
[Level actions](FVM_AVM1_MOVIE_LEVEL_ACTION.md) · [Unloading](MOVIE_UNLOAD.md)

Authored StartSound from separately loaded SWF files resolves in the child
dictionary. The desktop mixer opens on the first child event, keeps target
volume and separates equal numeric sound IDs from different movies.
[MovieClip sound](MOVIECLIP_SOUND.md)

Shape4, MorphShape2 and script lineStyle retain the miter limit. Sharp joins
clip at that limit for direct and cached rendering, with matching hit
testing and conservative bounds. TextField keeps color and underline
through range edits and exposes getDepth and removeTextField under the
legacy creation and depth rules. [Authored text](SWF_AUTHORED_TEXT.md)

FileReferenceList returns an Array of independent FileReference objects
from a native chooser callback. The host can report file creator and dates
and use a separate token for each selection. [Container services](AVM1_HOST_SERVICES.md)

AVM1 reference checks cover corrected try/finally branch ranges, resolver
fallback, qualified declarations, native Math dispatch and early SWF
literal decoding, coercion and scope. The trace runner can open a device
font for fixtures that create TextFields.
[AVM1 reference runner](SWF_REFERENCE_RUNNER.md)

Старые loadMovieNum, unloadMovieNum и GetURL/GetURL2 с дополнительным
уровнем работают через очередь настольного плеера. Загрузка SWF и
переменных, начальные параметры запроса, замена и отмена за один кадр
проверены в интерпретаторе и JIT.
[Команды уровней](FVM_AVM1_MOVIE_LEVEL_ACTION.ru.md) · [Выгрузка](MOVIE_UNLOAD.ru.md)

Авторский StartSound в отдельно загруженном SWF обращается к его словарю.
Настольный микшер открывается по первому звуковому событию, сохраняет
громкость клипа и различает одинаковые ID из разных фильмов.
[Звук MovieClip](MOVIECLIP_SOUND.ru.md)

Shape4, MorphShape2 и lineStyle сохраняют предел углового стыка. Острые
стыки срезаются по этому пределу при прямой отрисовке и через растровый кэш.
Проверка попаданий учитывает этот контур, а границы охватывают его. TextField
сохраняет цвет и подчёркивание при правках диапазона. getDepth и
removeTextField учитывают способ создания поля и его глубину.
[Текст из SWF](SWF_AUTHORED_TEXT.ru.md)

FileReferenceList возвращает массив самостоятельных FileReference из
диалога хоста. Хост передаёт автора, даты и отдельную метку каждого файла.
[Сервисы контейнера](AVM1_HOST_SERVICES.ru.md)

При сверке AVM1 исправлены переходы try/finally, поиск __resolve,
объявления с путём, нативные вызовы Math, а также строки, преобразования
и правила видимости ранних версий SWF. Утилита трасс может открыть
системный шрифт для фильмов с TextField.
[Сверка AVM1](SWF_REFERENCE_RUNNER.md)

## v0.1950

The host can bind explicitly authorized ExternalInterface calls and callbacks
and supply a FileReference chooser and transport. File operations retain a
host-issued selection token and fence stale updates by request serial.
[Container services](AVM1_HOST_SERVICES.md)

MovieClipLoader accepts numbered secondary levels. Child sprite StartSound
events reach the desktop mixer, and Sound targeting a clip controls its voices.
NetStream plays FLV ADPCM and supports mono Nellymoser when the MEDIA SDK
provides the decoder. [MovieClipLoader](AVM1_MOVIE_LOADER.md) ·
[Sound](AVM1_SOUND.md) · [NetStream](AVM1_NET_STREAM.md)

SWF 8 bitmap-cached masks can apply alpha coverage. TextField supports
compound HTML color and underline ranges and versioned condenseWhite
processing. [Scene controls](SWF_SCENE_CONTROLS.md) ·
[Authored text](SWF_AUTHORED_TEXT.md)

Classic MovieClip fields accept mixed-case reads and writes in SWF 7 and 8.
AVM1 literal imports handle four-byte UTF-8 and preserved CESU-8 units as
observed in the original 7.0.19 and 8.0.22 projectors. The same fixture runs
in interpreter and JIT modes. [AVM1 reference runner](SWF_REFERENCE_RUNNER.md)

Хост может разрешать вызовы и регистрации ExternalInterface и предоставлять
обработчики выбора и передачи файлов FileReference. Файловые операции
используют метку хоста, а номера запросов защищают от устаревших событий.
[Сервисы контейнера](AVM1_HOST_SERVICES.ru.md)

MovieClipLoader загружает на дополнительные номерные уровни. StartSound
дочерних спрайтов поступает в настольный микшер. Sound с указанным клипом
управляет его голосами. NetStream воспроизводит ADPCM в FLV и монофонический
Nellymoser при наличии декодера в SDK MEDIA. [MovieClipLoader](AVM1_MOVIE_LOADER.ru.md) ·
[Sound](AVM1_SOUND.ru.md) · [NetStream](AVM1_NET_STREAM.ru.md)

Растровые маски SWF 8 могут брать покрытие из альфа-канала. TextField
поддерживает совместные диапазоны цвета и подчёркивания в HTML и
обрабатывает condenseWhite по версии SWF. [Команды сцены](SWF_SCENE_CONTROLS.ru.md) ·
[Текст из SWF](SWF_AUTHORED_TEXT.ru.md)

Чтение и запись классических полей MovieClip поддерживают смешанный регистр
в SWF 7 и 8. Импорт литералов AVM1 обрабатывает четырёхбайтовый UTF-8 и
сохраняет единицы CESU-8 по поведению оригинальных плееров 7.0.19 и 8.0.22.
Та же проба запускается в интерпретаторе и JIT.
[Сверка AVM1](SWF_REFERENCE_RUNNER.md)

## v0.1949

NetStream compatibility is checked with new loopback HTTP traces from the
original Windows projectors 7.0.19.0 and 8.0.22.0. The checks cover a
complete response, a clip shorter than the configured buffer, paused
seeks and rewinds before and after initial buffering, a seek during
playback and starvation with refills.
FlashVM uses the caller's SWF version for the
notification profile. It samples buffer events separately from playback,
delivers metadata when playback can start and reports the SWF 8 seek
before committing the preceding keyframe. Final buffer events follow
Play.Stop. [NetStream](AVM1_NET_STREAM.md)

Совместимость NetStream проверена по свежим трассам HTTP на loopback
в оригинальных Windows-плеерах 7.0.19.0 и 8.0.22.0. Проверены полный
ответ, клип короче запаса буфера, перемотки на паузе и возвраты в начало
до и после начального заполнения, перемотка при проигрывании и остановки
с пополнением.
FlashVM выбирает профиль уведомлений по версии вызывающего SWF.
События буфера формируются отдельно от проигрывания, метаданные
поступают при готовности данных, а в SWF 8 событие перемотки приходит
до вывода предыдущего ключевого кадра. Итоговые события буфера следуют
за Play.Stop. [NetStream](AVM1_NET_STREAM.ru.md)

## v0.1948

Sound.loadSound(url, true) begins playing external MP3 after receiving complete
MPEG frames. Playback keeps its source position through buffer stalls. Tests
hold the HTTP response open during audible playback and compare the PCM from
a split HTTP response with the same file loaded as an event sound.
[Sound](AVM1_SOUND.md)

NetStream publishes Seek.Notify after presenting the requested picture and
reports Buffer.Flush, Play.Stop and Buffer.Empty in order at natural
completion. The pinned SWF 8 playback transcript matches in interpreter and
JIT, both from a local file and over loopback HTTP. Seek notification order
matches the fixture. Metadata remains available before playback advances, as
in the original seek transcript. The pinned seek harness moved Buffer.Full
relative to that transcript. [NetStream](AVM1_NET_STREAM.md)

Sound.loadSound(url, true) начинает проигрывать внешний MP3 после получения
полных кадров MPEG. При ожидании новых данных сохраняется позиция звука.
Тесты удерживают HTTP-ответ открытым во время проигрывания и сверяют PCM из
разделённого HTTP-ответа с тем же файлом, загруженным как событийный звук.
[Sound](AVM1_SOUND.ru.md)

NetStream передаёт Seek.Notify после вывода кадра и при естественном
окончании соблюдает порядок Buffer.Flush, Play.Stop и Buffer.Empty.
Закреплённая трасса проигрывания SWF 8 совпала в интерпретаторе и JIT из
файла и по HTTP на loopback. Уведомления о перемотке идут в эталонном
порядке. Метаданные поступают до продвижения позиции воспроизведения
согласно исходной трассе перемотки. В закреплённой версии теста момент
Buffer.Full был изменён под особенности стенда. [NetStream](AVM1_NET_STREAM.ru.md)

## v0.1947

SWF 6–8 Sound loads external MP3. The host can start the decoded sound
manually or automatically after the body completes. Desktop tests compare
the PCM sent to SDL across local and HTTP loads in interpreter and JIT modes.
[Sound](AVM1_SOUND.md)

NetConnection sends bounded AMF0 calls to HTTP(S) endpoints, including
coalesced calls from the same owner turn. XMLSocket can discover the master
policy or the policy at the application port. The desktop data transport
checks the HTTP master policy before a cross-origin request, including
redirects and custom headers. [Connections](AVM1_CONNECTIONS.md) · [AMF0](AVM1_NET_REMOTING.md)

NetStream delivers FLV metadata and buffer events. It plays PCM and MP3
and adds AAC in MEDIA builds. MEDIA also decodes Sorenson Spark, VP6, VP6 with
alpha and ScreenVideo v2. Decode checks use synthetic buffers and FFmpeg
samples. Desktop playback uses SDL's dummy drivers for test output.
[NetStream](AVM1_NET_STREAM.md)

AS2 subclasses retain the original native receiver through super constructor
calls and borrowed NetConnection methods. The Rectangle fixture agrees with
all 630 reference trace lines in interpreter and native JIT after adapting
only the SWF version byte from 15 to 8. [Rectangle](RECTANGLE.md) The
NetConnection subclass fixture, adapted the same way, matches all 27
reference trace lines and the four HTTP request bodies in both modes.

Sound в SWF 6–8 загружает внешний MP3. Декодированный звук запускается
вручную или автоматически после получения полного ответа. Тесты настольного
плеера сверяют PCM для SDL при загрузке из файла и по HTTP в интерпретаторе и JIT.
[Sound](AVM1_SOUND.ru.md)

NetConnection отправляет ограниченные пакеты вызовов AMF0 по HTTP(S),
объединяя вызовы за один проход потока-владельца. XMLSocket ищет основную
политику или политику на порту приложения. Настольный транспорт проверяет
корневую политику HTTP перед междоменным запросом с учётом переадресации
и пользовательских заголовков. [Соединения](AVM1_CONNECTIONS.ru.md) · [AMF0](AVM1_NET_REMOTING.ru.md)

NetStream передаёт метаданные FLV и события буфера, воспроизводит PCM и MP3.
В сборке MEDIA также доступны AAC, Sorenson Spark, VP6, VP6 с альфа-каналом
и ScreenVideo v2. Декодирование проверено на синтетических и FFmpeg-образцах.
При проверке вывода использованы тестовые драйверы SDL. [NetStream](AVM1_NET_STREAM.ru.md)

Подклассы AS2 сохраняют исходного нативного получателя при вызове конструктора
через super и заимствованных методов NetConnection. У Rectangle совпали все
630 строк эталонной трассы в интерпретаторе и нативном JIT после изменения
только байта версии с SWF 15 на SWF 8. [Rectangle](RECTANGLE.md) У
эталонного файла с подклассом NetConnection после такой же правки совпали
все 27 строк трассы и четыре тела HTTP-запросов в обоих режимах.

## v0.1946

NetStream begins ScreenVideo playback from complete FLV tags during a background
HTTP response. Filtered raster layers can reuse a cached result when their
nested effects and copied inputs match. Loaded AVM1 enumeration visits inherited
names first and returns names newest-first within each stored property group.
[NetStream](AVM1_NET_STREAM.md) · [Display filters](AVM1_DISPLAY_FILTERS.md)

NetStream начинает воспроизведение ScreenVideo из готовых записей FLV во время
фоновой загрузки HTTP. Слои с фильтрами используют кэш при совпадении вложенных
эффектов и скопированных параметров. В загруженном AVM1 сначала перечисляются
унаследованные имена, а в каждой группе хранения первыми идут более новые имена.
[NetStream](AVM1_NET_STREAM.ru.md) · [Фильтры](AVM1_DISPLAY_FILTERS.ru.md)

On Linux x86-64, 15 targeted regressions pass with the native socket backend.
The desktop FLV fixture holds the HTTP response open and observes a decoded
picture in interpreter and JIT modes. The core fixture checks stalling at the
buffered edge and continuing after terminal delivery.
[Desktop fixture](../frontend/tests/progressive_flv.py) · [Core fixture](../tests/avm1_net_stream.cpp)

На Linux x86-64 прошли 15 целевых проверок с нативным транспортом сокетов.
Тест настольного плеера удерживает HTTP-ответ открытым и проверяет декодированный
кадр в интерпретаторе и JIT. Тест ядра проверяет ожидание у границы буфера
и продолжение после получения всего ответа.
[Тест плеера](../frontend/tests/progressive_flv.py) · [Тест ядра](../tests/avm1_net_stream.cpp)


## v0.1945

A local NetConnection and NetStream play ScreenVideo v1 FLV from a complete
file or HTTP response and display it through Video.attachVideo().
Linked Sound calls onSoundComplete on the owner after the accepted PCM leaves
the native queue and supports per-instance stereo transforms.
[NetStream](AVM1_NET_STREAM.md) · [Sound](AVM1_SOUND.md)

TextField can select an embedded font family from its own source movie and
use authored pair kerning. Eligible display layers reuse bounded raster cache
entries after their recorded content and clip conditions match. The local
SOL codec writes registered AMF0 class aliases and restores prototypes and
constructors after validating and caching a complete record.
[Text](SWF_AUTHORED_TEXT.md) · [Display cache](AVM1_DISPLAY_FILTERS.md) · [SharedObject](AVM1_SHARED_OBJECT.md)

SWF 7–8 can register explicit socket policies with
System.security.loadPolicyFile(). The background worker checks source domain
and destination port before connecting. Rectangle handles the loaded-SWF
coercion and operand cases reached in the reference geometry trace.
[Connections](AVM1_CONNECTIONS.md) · [Rectangle](RECTANGLE.md)

On Linux x86-64, 84 selected socket/TLS tests, 38 CURL tests, twelve
NO_OS_PORTS tests and five SDL audio tests pass. The named Unix socket case
is skipped in the restricted environment. The original SWF 8 typed-object
fixture matches its trace and all 383 SOL bytes in both execution modes.
NetStream displays a generated SWF 8 demo over local file and loopback HTTP
in both modes. Eight SWF 7–8 socket-policy cases pass with the native worker.
The SDL test compares 14,400 stereo PCM frames across completion and restart.
The unmodified SWF 8 edittext_default_format fixture matches all 222 trace lines.
Rectangle matches 623 of 630 reference lines in each mode. The remaining
differences are property enumeration. [Open work](SWF8_ROADMAP.md)


Локальный NetConnection и NetStream воспроизводят ScreenVideo v1 FLV
из полного файла или ответа HTTP и выводят его через Video.attachVideo().
Sound вызывает onSoundComplete в потоке-владельце после выхода звука из
нативной очереди и применяет матрицу громкости экземпляра.
[NetStream](AVM1_NET_STREAM.ru.md) · [Sound](AVM1_SOUND.ru.md)

TextField выбирает встроенное семейство из своего фильма и использует
авторский парный кернинг. Подходящие слои повторно используют ограниченный
растр при совпадении команд рисования и условий отсечения. Кодек SOL
записывает зарегистрированные классы AMF0 и восстанавливает их прототипы
и конструкторы после проверки и кэширования полной записи.
[Текст](SWF_AUTHORED_TEXT.ru.md) · [Кэш растра](AVM1_DISPLAY_FILTERS.ru.md) · [SharedObject](AVM1_SHARED_OBJECT.ru.md)

В SWF 7–8 System.security.loadPolicyFile() регистрирует явную политику
сокета. Рабочий поток сверяет домен источника и порт назначения до
подключения. Rectangle обрабатывает преобразования и операнды
загруженных SWF, проверенные в эталонной трассе геометрии.
[Соединения](AVM1_CONNECTIONS.ru.md) · [Rectangle](RECTANGLE.md)

На Linux x86-64 прошли 84 выбранных теста с SOCKET_HTTP и TLS, 38 с CURL,
двенадцать с NO_OS_PORTS и пять с SDL audio. Проверка именованного Unix-сокета
пропущена в среде с ограничениями. Исходный фильм SWF 8 для типизированного SOL
даёт ту же трассу и все 383 байта файла в обоих режимах.
NetStream выводит тестовый SWF 8 с видео из файла и по HTTP на loopback
в интерпретаторе и JIT. Восемь проверок политики сокетов SWF 7–8 прошли
с нативным потоком. Тест SDL сверяет 14400 стереокадров со срабатыванием
завершения и повторным запуском. У исходного SWF 8 edittext_default_format
совпали все 222 строки трассы. Для Rectangle совпали 623 из 630 строк
в каждом режиме. Остальные различия относятся к перечислению свойств.
[Оставшиеся возможности](SWF8_ROADMAP.ru.md)


## v0.1944

AVM1 Sound resolves exported root sounds and controls native PCM voices.
Placed Video instances expose their image dimensions and support clear and
sampling controls. Core builds decode embedded ScreenVideo v1. Authored
dynamic TextField instances retain embedded outlines and reuse them for
layout, editing, rendering and graph transfer.
[Sound](AVM1_SOUND.md) · [Video](AVM1_VIDEO.md) · [Text](SWF_AUTHORED_TEXT.md)

On Linux, same-user desktop processes exchange LocalConnection arguments and
receipts. Desktop HTTP redirects switch POST to GET on 301, 302 and 303 and
preserve POST on same-origin 307 and 308. Display displacement samples beyond
the viewport when the raster region fits its budget. The graph reader
preserves Rectangle callbacks whose IDs overlap MovieClip accessors.
[Connections](AVM1_CONNECTIONS.md) · [Redirects](HTTP_REDIRECTS.md) · [Filters](AVM1_DISPLAY_FILTERS.md) · [Rectangle](RECTANGLE.md)

On Linux x86-64, 82 selected socket/TLS tests, 36 CURL tests, ten
NO_OS_PORTS tests and five SDL audio tests pass. The named Unix socket case
is skipped in the restricted environment. The two-process VM exchange with
inherited Unix packet sockets passes for admitted, denied and replaced routes.
The SDL audio test compares 9,600 stereo frames in the interpreter and JIT.
Three ScreenVideo frames match the RGBA bytes decoded by FFmpeg.

AVM1 Sound находит экспортированные ресурсы корня и управляет голосами
микшера PCM. Размещённые Video возвращают размеры изображения и поддерживают
очистку и настройки выборки. Базовые сборки декодируют встроенный
ScreenVideo v1. Авторские динамические TextField сохраняют встроенные контуры
для раскладки текста, редактирования, отрисовки и переноса графа.
[Sound](AVM1_SOUND.ru.md) · [Video](AVM1_VIDEO.ru.md) · [Текст](SWF_AUTHORED_TEXT.ru.md)

В Linux настольные процессы с одним UID обмениваются аргументами
LocalConnection и ответами. При переадресации HTTP с кодами 301, 302 и 303
плеер заменяет POST на GET. Коды 307 и 308 сохраняют POST в пределах
исходного origin. Фильтр смещения берёт пиксели за границами области
просмотра, если область укладывается в бюджет растра. Декодер графа
сохраняет методы Rectangle при совпадении их ID с аксессорами MovieClip.
[Соединения](AVM1_CONNECTIONS.ru.md) · [Переадресация](HTTP_REDIRECTS.ru.md) · [Фильтры](AVM1_DISPLAY_FILTERS.ru.md) · [Rectangle](RECTANGLE.md)

На Linux x86-64 прошли 82 выбранных теста с SOCKET_HTTP и TLS, 36 с CURL,
десять с NO_OS_PORTS и пять с SDL audio. Проверка регистрации именованного
Unix-сокета пропущена в среде с ограничениями. Обмен двух процессов VM
через наследуемые Unix-сокеты проверен для допуска, отказа и замены маршрута.
Тест SDL audio сравнивает 9600 стереокадров в интерпретаторе и JIT.
Пиксели трёх кадров ScreenVideo совпали с декодированием FFmpeg.
[Оставшиеся возможности](SWF8_ROADMAP.ru.md)


## v0.1943

SWF 8 scripts can use DisplacementMapFilter on display objects and in
BitmapData.applyFilter(). Display captures own their map pixels. BitmapData
also applies drop shadow, glow, bevel, gradient glow and gradient bevel and
computes their bounds. Active filters make cacheAsBitmap read as true.
The interpreter and JIT recognize the normal exit from try over its catch
block and continue through finally. [Filters](AVM1_DISPLAY_FILTERS.md) · [Try](JIT_TRY.md)

The standalone desktop input, collector and embedded movie tests link
the same local SharedObject storage implementation as the player. The
collector test observes objects detached during the player's background
collection between frames.

On Linux x86-64, 47 selected native socket/TLS checks, 25 CURL checks
and two NO_OS_PORTS checks pass. In the desktop interpreter and JIT, the original
[SWF 8 component fixture](https://github.com/ruffle-rs/ruffle/tree/b614c26873bd1fb247d8998e3a1108bc2ea50540/tests/tests/swfs/avm1/displacementmapfilter_components)
and the
[mapPoint exception fixture](https://github.com/ruffle-rs/ruffle/tree/b614c26873bd1fb247d8998e3a1108bc2ea50540/tests/tests/swfs/avm1/displacementmapfilter_mappoint_throw_error)
match the expected traces. The second fixture uses the original AVM1 body
with its SWF header version set to 8. The full native run had 2,273 passes,
four skips and 30 failures. The same 30 tests also fail on v0.1942 with
the same build settings. [Open work](SWF8_ROADMAP.md)

В SWF 8 DisplacementMapFilter работает на объектах сцены и в
BitmapData.applyFilter(). Запись сцены хранит собственные пиксели карты.
BitmapData также применяет тень, свечение, рельеф, градиентное свечение
и градиентный рельеф и вычисляет границы этих эффектов. С активным
фильтром cacheAsBitmap возвращает true. Интерпретатор и JIT выполняют
обычный выход из try мимо catch с последующим выполнением finally.
[Фильтры](AVM1_DISPLAY_FILTERS.ru.md) · [Try](JIT_TRY.ru.md)

Отдельные настольные тесты ввода, сборщика мусора и встроенных фильмов
подключают ту же реализацию локального SharedObject, что и плеер.
Тест сборщика проверяет удаление объектов из кучи при фоновой сборке
между кадрами.

На Linux x86-64 прошли 47 выбранных проверок с SOCKET_HTTP и TLS,
25 с CURL и две с NO_OS_PORTS.
В настольном интерпретаторе и JIT совпали трассы исходного
[SWF 8 с проверкой компонентов](https://github.com/ruffle-rs/ruffle/tree/b614c26873bd1fb247d8998e3a1108bc2ea50540/tests/tests/swfs/avm1/displacementmapfilter_components)
и [фильма с исключениями mapPoint](https://github.com/ruffle-rs/ruffle/tree/b614c26873bd1fb247d8998e3a1108bc2ea50540/tests/tests/swfs/avm1/displacementmapfilter_mappoint_throw_error).
Для второго фильма в заголовке выставлена версия SWF 8 с исходным
телом AVM1. В полном прогоне нативной сборки 2273 теста прошли,
четыре пропущены и 30 завершились ошибкой. Те же 30 тестов падают
на v0.1942 с теми же настройками сборки.
[Оставшиеся возможности](SWF8_ROADMAP.ru.md)

## v0.1942

XMLSocket runs DNS and TCP on a native worker and delivers complete
NUL-delimited messages and connection events to the owning context.
LocalConnection routes AMF0 snapshots and status callbacks between contexts
of one runtime, with SWF 6 superdomains, SWF 7–8 exact hostnames and domain
admission callbacks. [Connections](AVM1_CONNECTIONS.md)

On Linux x86-64, 41 selected socket/TLS checks, 12 CURL checks and the
LocalConnection check with NO_OS_PORTS pass. Twelve original SWF 7–8 fixtures
from [the pinned AVM1 corpus](https://github.com/ruffle-rs/ruffle/tree/b614c26873bd1fb247d8998e3a1108bc2ea50540/tests/tests/swfs/avm1)
match in interpreter and JIT modes. The XMLSocket fixtures used a loopback
TCP peer. The top-level LocalConnection fixture used a host-registered font
to create its TextField. [Open work](SWF8_ROADMAP.md)

XMLSocket разрешает адрес и обслуживает TCP в рабочем потоке, доставляя
потоку-владельцу события подключения и готовые сообщения с разделителем NUL.
LocalConnection передаёт снимки AMF0 и события результата между контекстами
одного runtime. В SWF 6 учитываются супердомены, в SWF 7–8 точные имена
узлов и обработчики допуска. [Соединения](AVM1_CONNECTIONS.ru.md)

В Linux x86-64 прошли 41 выбранная проверка с SOCKET_HTTP и TLS, 12 проверок
с CURL и тест LocalConnection в сборке NO_OS_PORTS. Трассы 12 исходных
фильмов SWF 7–8 из [эталонного набора AVM1](https://github.com/ruffle-rs/ruffle/tree/b614c26873bd1fb247d8998e3a1108bc2ea50540/tests/tests/swfs/avm1)
совпали в интерпретаторе и JIT. Фильмы XMLSocket проверялись с локальным
TCP-сервером. Тест LocalConnection с TextField использовал шрифт,
зарегистрированный хостом. [Оставшиеся возможности](SWF8_ROADMAP.ru.md)

## v0.1941

XML and LoadVars submit POST bodies and validated headers through the desktop
socket and CURL providers. SWF 8 receives the HTTP status before the response
body, including failures. MovieClipLoader receives the status in its complete
and error events. TextField uses the same copied filter state as MovieClip and
Button. Local SharedObject reads and writes AMF0 SOL files, preserves nested
references and saves changed records when the desktop context closes.
[HTTP](AVM1_XML_DATA.md) · [SharedObject](AVM1_SHARED_OBJECT.md) · [Filters](AVM1_DISPLAY_FILTERS.md)

On Linux x86-64 the native socket/TLS build passes 39 selected checks and
the CURL build passes 10 selected checks.
HTTPS POST was exercised on both providers in the interpreter and JIT.
The `shared_object` initialization and reload traces and generated SOL match
the [external fixture at `b614c26`](https://github.com/ruffle-rs/ruffle/tree/b614c26873bd1fb247d8998e3a1108bc2ea50540/tests/tests/swfs/avm1/shared_object).
All 24 selected SWF 7–8 XML traces still match. [Open work](SWF8_ROADMAP.md)

XML и LoadVars отправляют POST с телом и проверенными заголовками через
настольные поставщики SOCKET_HTTP и CURL. В SWF 8 статус HTTP приходит до
тела ответа, в том числе при ошибке. MovieClipLoader получает статус в
событиях завершения и ошибки. TextField использует копии фильтров наравне
с MovieClip и Button. Локальный SharedObject читает и пишет файлы SOL/AMF0,
сохраняет вложенные ссылки и записывает изменения при закрытии контекста.
[HTTP](AVM1_XML_DATA.ru.md) · [SharedObject](AVM1_SHARED_OBJECT.ru.md) · [Фильтры](AVM1_DISPLAY_FILTERS.ru.md)

В Linux x86-64 сборка с SOCKET_HTTP и TLS прошла 39 выбранных проверок,
а сборка с CURL — 10 проверок.
POST по HTTPS проверен в обоих поставщиках, в интерпретаторе и JIT.
Трассы первой записи и повторного чтения `shared_object`, как и байты SOL,
совпали с [внешним эталоном `b614c26`](https://github.com/ruffle-rs/ruffle/tree/b614c26873bd1fb247d8998e3a1108bc2ea50540/tests/tests/swfs/avm1/shared_object).
Все 24 выбранные XML-трассы SWF 7–8 по-прежнему совпадают.
[Оставшиеся возможности](SWF8_ROADMAP.ru.md)

## v0.1940

MovieClipLoader loads into live clips and reports progress, completion, first-frame
initialization and errors. The child's URL variables are available before frame
actions. The desktop supports local files and background HTTP. SWF 8 scripts can
assign eight display filter classes to MovieClip and Button. The assigned
parameters survive a scene graph round trip.
[MovieClipLoader](AVM1_MOVIE_LOADER.md) · [Display filters](AVM1_DISPLAY_FILTERS.md)

The Linux x86-64 native build passes 38 selected checks, including load and
cancellation in the interpreter and JIT, inheritance, XML and effect pixels. All 24 selected
SWF 7–8 XML traces now match the pinned corpus, including `xml_prototype_lazy`.
`moviecliploader_flashvars` matches through the desktop player with a trace sink
in both modes. The corpus is pinned at
[`b614c26`](https://github.com/ruffle-rs/ruffle/tree/b614c26873bd1fb247d8998e3a1108bc2ea50540/tests/tests/swfs/avm1).
[Open coverage](SWF8_ROADMAP.md)

MovieClipLoader загружает содержимое в существующий клип, сообщает о прогрессе,
завершении, первом кадре и ошибках. Переменные из URL доступны дочернему клипу
до кадровых действий. Настольный плеер поддерживает файлы и фоновый HTTP.
Скрипты SWF 8 могут назначить восемь типов фильтров клипам и кнопкам.
Параметры фильтров сохраняются при переносе графа сцены.
[MovieClipLoader](AVM1_MOVIE_LOADER.ru.md) · [Фильтры](AVM1_DISPLAY_FILTERS.ru.md)

Нативная сборка Linux x86-64 прошла 38 выбранных тестов, включая загрузку
и отмену в интерпретаторе и JIT, наследование, XML и пиксели эффектов. Все 24 выбранные
XML-трассы SWF 7–8 совпали с закреплённым корпусом, включая `xml_prototype_lazy`.
`moviecliploader_flashvars` совпал в обоих режимах на настольном плеере
с подключённым выводом трассы. Версия корпуса
[`b614c26`](https://github.com/ruffle-rs/ruffle/tree/b614c26873bd1fb247d8998e3a1108bc2ea50540/tests/tests/swfs/avm1).
[Оставшиеся возможности](SWF8_ROADMAP.ru.md)

## v0.1939

ActionScript can parse and edit XML trees, encode LoadVars forms and queue
GET requests for either data object. Timelines expose authored instances
through Button and can read or change blendMode on Button and MovieClip.
[XML and forms](AVM1_XML_DATA.md) · [SWF 1–8 coverage](SWF8_ROADMAP.md)

The root timeline runner matches 23 of 24 XML traces for SWF 7–8 in the
[pinned external corpus](https://github.com/ruffle-rs/ruffle/tree/5edd0008936bc25b110ef071a1f45aec39fba1d5/tests/tests/swfs/avm1).
`xml_prototype_lazy` still differs in the timing and placement of the XML
prototype defaults. The desktop data fixtures cover local and background HTTP
delivery in the interpreter and JIT.

ActionScript разбирает и меняет деревья XML, кодирует формы LoadVars и
ставит GET-запросы для обоих классов в очередь. Кнопки из SWF доступны как
Button, а MovieClip и Button читают и меняют blendMode.
[XML и формы](AVM1_XML_DATA.ru.md) · [Совместимость SWF 1–8](SWF8_ROADMAP.ru.md)

Запуск корневых шкал совпал с 23 из 24 эталонных трасс XML для SWF 7–8
из [внешнего корпуса](https://github.com/ruffle-rs/ruffle/tree/5edd0008936bc25b110ef071a1f45aec39fba1d5/tests/tests/swfs/avm1).
В `xml_prototype_lazy` различаются момент и место установки исходных
свойств прототипа XML. Тесты настольного плеера покрывают локальную и
фоновую HTTP-загрузку в интерпретаторе и JIT.

## v0.1938

The SWF importer resolves shared visual libraries, plays authored button sounds
and applies legacy button RGB transforms and tab indices. The runtime reads and
writes scale9Grid, clips vector art with setMask, and handles device password
fields and restrict. The desktop import regression runs both execution modes.
[SWF 1–8 compatibility](SWF8_ROADMAP.md)

Импортёр SWF подключает внешние библиотеки визуальных символов, воспроизводит
звуки кнопок и применяет цветовые преобразования и порядок Tab. Плеер читает
и записывает scale9Grid, обрезает векторы по setMask и поддерживает поля
паролей и restrict. Настольная проверка импорта запускает оба режима исполнения.
[Совместимость SWF 1–8](SWF8_ROADMAP.ru.md)

Checkpoint v0.1524 / Контрольная точка v0.1524: tiny public round-stroke queries avoid squared-distance underflow. Seventeen new fixtures; 360 no-graphics Release and 182 no-graphics ASan/UBSan executables pass. All nine stages and reference/device acceptance remain open. [EN](PUBLIC_ROUND_SCALE.md) / [RU](PUBLIC_ROUND_SCALE.ru.md).

Checkpoint v0.1504 / Контрольная точка v0.1504: nearby translated Bezier controls retain extrema through exact local subtraction. Seventeen new fixtures; fresh no-graphics Release 149 and no-graphics ASan/UBSan 149 pass. Earlier native AGG/JIT 395 passed before workspace maintenance; interrupted text-JIT sanitizer run is not counted. All nine stages and physical/reference acceptance remain open. [EN](TRANSLATED_CURVE_EXTREMA.md) / [RU](TRANSLATED_CURVE_EXTREMA.ru.md).

Checkpoint v0.1484 / Контрольная точка v0.1484: 378 native direct-launch, 132 no-graphics CTest, 132 ASan/UBSan CTest checks pass. Tiny cubic derivative scaling preserves analytic extrema and round bounds; an executable C89 example demonstrates the public path API. General numerical/reference/device acceptance and all nine stages remain open. [EN](CUBIC_EXTREMA_SCALING.md) / [RU](CUBIC_EXTREMA_SCALING.ru.md).

Checkpoint v0.1464 / Контрольная точка v0.1464: 360 native, 114 no-graphics, 114 ASan/UBSan tests pass. Stable Y-column measurement preserves tiny nonzero stroke bounds; excessive affine components remain rejected. General transform/raster metrics, reference/devices and all nine stages remain open. [EN](SECONDARY_AXIS_BOUNDS.md) / [RU](SECONDARY_AXIS_BOUNDS.ru.md).

Checkpoint v0.1445 / Контрольная точка v0.1445: 343 native, 97 no-graphics, 97 ASan/UBSan tests pass. Subnormal tangent normalization, round-cap distances and bevel orientation are corrected. All nine stages and reference/device acceptance remain open. [EN](SUBNORMAL_STROKE_NORMS.md) / [RU](SUBNORMAL_STROKE_NORMS.ru.md).

Checkpoint v0.1427 / Контрольная точка v0.1427: 329 native, 83 no-graphics, 83 ASan/UBSan tests pass. Nonzero stroke tangents survive squared-length underflow. All nine stages and device/reference acceptance remain open. [EN](SCALED_STROKE_TANGENTS.md) / [RU](SCALED_STROKE_TANGENTS.ru.md).

Checkpoint v0.1421 / Контрольная точка v0.1421: 325 native, 79 no-graphics, 79 ASan/UBSan tests pass. Exact adaptive relative vectors extend linear Bezier bounds; arbitrary curves, transform metrics, reference/devices and all nine stages remain open. [EN](ADAPTIVE_CURVE_BOUNDS.md) / [RU](ADAPTIVE_CURVE_BOUNDS.ru.md).

Adaptive exact linear vectors / Адаптивные точные линейные векторы: [EN](ADAPTIVE_CURVE_BOUNDS.md) / [RU](ADAPTIVE_CURVE_BOUNDS.ru.md). Exact subtraction and integral scaled vectors extend non-round segment bounds beyond the absolute lattice; all nine stages remain open.

Checkpoint v0.1400 / Контрольная точка v0.1400: 307 native, 61 no-graphics, 61 ASan/UBSan tests pass. Certified lattice-linear Beziers and bounded unordered controls share exact segment caps/joins. General non-round curves, transform metrics, reference/devices and all nine stages remain open. [EN](LINEAR_CURVE_BOUNDS.md) / [RU](LINEAR_CURVE_BOUNDS.ru.md).

Certified linear Bezier bounds / Сертифицированные линейные Bezier: [EN](LINEAR_CURVE_BOUNDS.md) / [RU](LINEAR_CURVE_BOUNDS.ru.md). Exact lattice collinearity and bounded unordered controls reuse segment caps/joins. All nine stages remain open.

Checkpoint v0.1379 / Контрольная точка v0.1379: 289 native, 43 no-graphics, 43 ASan/UBSan tests pass. Ordered axis Beziers share exact segment cap/join bounds. General non-round curves, nonuniform metrics, full reference/device acceptance and all nine roadmap stages remain open. [EN](AXIS_CURVE_BOUNDS.md) / [RU](AXIS_CURVE_BOUNDS.ru.md).

Monotone axis Bezier bounds / Границы монотонных осевых Bezier: [EN](AXIS_CURVE_BOUNDS.md) / [RU](AXIS_CURVE_BOUNDS.ru.md). Supported caps/joins share exact segment geometry for ordered axis controls. General non-round curves and all nine stages remain open.

Checkpoint v0.1358 / Контрольная точка v0.1358: 276 native (275 selected + vector_paths), 22 no-graphics, 22 ASan/UBSan tests pass. Analytic round quadratic/cubic bounds exclude isolated moves; managed paths remain quadratic-only. Non-round curves, transform metrics, full reference/device acceptance and all nine stages remain open. [EN](ROUND_CURVE_BOUNDS.md) / [RU](ROUND_CURVE_BOUNDS.ru.md).

Analytic round-curve bounds / Аналитические round-границы кривых: [EN](ROUND_CURVE_BOUNDS.md) / [RU](ROUND_CURVE_BOUNDS.ru.md). Native quadratic/cubic centerline extrema exclude isolated moves and constant segments; managed quadratic bounds share the result. Other curve styles and all nine roadmap stages remain open.

Checkpoint v0.1337 / Контрольная точка v0.1337: 257 native, 15 no-graphics, 15 ASan/UBSan tests pass. Round/hairline geometric bounds are unified; exact curves, nonuniform metrics, Cairo/platforms and all nine roadmap stages remain open. [EN](ROUND_STROKE_BOUNDS.md) / [RU](ROUND_STROKE_BOUNDS.ru.md).

Round/hairline bounds continuation: [EN](ROUND_STROKE_BOUNDS.md) / [RU](ROUND_STROKE_BOUNDS.ru.md). All straight cap/join styles share the geometric walker; zero width contributes one destination unit and empty strokes contribute no extent. Curves remain conservative; all nine stages remain open.

Script lineStyle options v0.1304–v0.1324: SWF8 and unloaded host contexts now accept round/none/square caps and round/bevel joins through the existing ActionScript method. Current state publishes atomically after ordered conversion and allocation; new paths copy selectors, completed paths retain their own styles, and clear restores defaults. Missing/undefined thickness disables strokes; finite width clamps to 0..255 and optional undefined color/alpha retain defaults. SWF1-7 ignore extra arguments without conversion. Hinting, non-normal scale modes, miter and unknown options return explicit unsupported status without partial publication; non-finite width/color/alpha remain invalid. Eighteen new fixtures cover solid/gradient geometry, six widths and default/disable cases, version gates, unsupported/NUL/non-finite errors, separate records and resets, eighteen gradient styles, 48 curve/corner cases, 96 quality cases, bounds/hits, mixed fill state, six ordered callback failure stages plus native GC rejection/recovery and deliberate fill side effects, six C++ allocation-fault publication sweeps, six duplicates, 24 graphs through both binary and channel after sender teardown, four OS workers with 96 render/GC epochs, eighteen real AVM1 cases, 36 interpreter/manual/native-JIT configurations with native-entry counters and frame actions across sixteen alternating seeks. A fully commented C89 tutorial verifies bounds, a square-only corner hit and available raster alpha, with explicit roots for its result object. Validation passes 247 selected native tests including the tutorial, 18 SDK-free no-graphics tests (17 fixtures and tutorial), 17 ASan/UBSan tests (16 fixtures and tutorial) plus allocation with explicit --no-faults, and source/example checks. JIT evidence is native; real C++ fault sweeps pass natively and without graphics. Sanitizer unwind limits remain and LeakSanitizer is disabled. Public C89 ABI, callback IDs and wire formats stay unchanged. Full coercion/reference raster, pre-SWF6 method visibility, miter/hinting/non-scaling, exact curves/nonuniform metrics, Cairo and physical-platform acceptance remain open. All nine stages remain open. [Contract](SCRIPT_STROKE_STYLES.md).

Параметры script lineStyle v0.1304–v0.1324: SWF8 и незагруженный host принимают round/none/square и round/bevel через существующий AS-метод. Текущий стиль публикуется атомарно после упорядоченных преобразований и выделений; новый путь копирует selectors, завершённый сохраняет стиль, clear возвращает defaults. Отсутствие/undefined thickness отключает штрих; конечная ширина ограничивается 0..255, undefined color/alpha сохраняют defaults. SWF1-7 игнорируют дополнительные аргументы без преобразований. Hinting, non-normal scale, miter и неизвестные опции явно неподдержаны без частичной публикации; неконечные width/color/alpha недопустимы. Восемнадцать fixtures проверяют сплошную/градиентную геометрию, шесть ширин и defaults/disable, версии, unsupported/NUL/неконечные значения, отдельные записи и сброс, 18 градиентных стилей, 48 кривых/углов, 96 качеств, bounds/hit, независимость заливки, шесть этапов ошибок callbacks с восстановлением GC-барьера и явными побочными эффектами fill, шесть серий отказов C++-памяти, шесть дубликатов, 24 графа через binary и канал после удаления отправителя, четыре OS-потока с 96 циклами render/GC, 18 реальных AVM1 случаев, 36 конфигураций интерпретатора/manual/native JIT со счётчиками нативных входов и действия кадров при 16 чередующихся seek. Полностью комментированный C89-пример проверяет bounds, square-only hit и доступный пиксель, явно удерживая объект результата. Пройдены 247 выбранных нативных тестов с примером, 18 SDK-free тестов без графики (17 fixtures и пример), 17 ASan/UBSan (16 fixtures и пример), allocation с явным --no-faults и проверки исходников/примеров. JIT подтверждён нативно; реальные C++-отказы проверены нативно и без графики. Sanitizer unwinding ограничен, LeakSanitizer отключён. Публичный C89 ABI, callback ID и wire-форматы сохраняются. Полная coercion/reference-приёмка, видимость до SWF6, miter/hinting/non-scaling, точные кривые/неравномерные метрики, Cairo и реальные платформы открыты. Все девять этапов открыты. [Контракт](SCRIPT_STROKE_STYLES.ru.md).

Selected stroke bounds v0.1285–v0.1303: straight paths with a non-round cap or bevel join now measure finite bodies, cap corners and outer round-sector extrema instead of expanding every path box as a round stroke. getBounds, root dimensions and non-shape point hits share the result; getRect stays stroke-free. Empty selected strokes and isolated Moves do not create extents; mixed fill/stroke paints retain the union. The private allocation-free walker rejects curves transactionally. Managed curves use an explicit conservative fallback, widened by sqrt(2) for square caps. Seventeen new fixtures cover analytic axial and independent diagonal equations, outer sectors and short edges, contour closure, empty geometry, transactional errors, 24 SWF paint/style cases, 120 width cases, twelve curve envelopes, restored metadata, 96 uniform transforms plus 24 complete collapses, sixteen mixed/degenerate graphs, root dimension reads/writes and hit boxes, 96 stage-quality cases, 24 graphs through binary/channel after sender teardown, replacement and sixteen seeks, four workers with 96 bounds/GC epochs and 24 managed C++ allocation-fault sweeps. Validation passes 228 selected native regressions, all 17 fixtures in the SDK-free no-graphics interpreter profile, 16 ASan/UBSan fixtures plus allocation with explicit --no-faults, and documentation/example checks. Real allocation failures pass natively; sanitizer unwinding remains limited and LeakSanitizer is disabled. Public C89 ABI, wire formats and legacy round-only bounds policy stay unchanged. Exact curve bounds, round hairline discrepancies, nonuniform/shear metrics, unsupported LINESTYLE2 options, independent full Flash reference acceptance, Cairo and physical platforms remain open. All nine stages remain open. [Contract](STROKE_BOUNDS.md).

Границы выбранных штрихов v0.1285–v0.1303: прямые пути с некруглым торцом или bevel измеряются по телам отрезков, углам торцов и экстремумам внешних round-секторов вместо общего расширения рамки как для round. Результат общий для getBounds, размеров корня и hitTest без shape; getRect остаётся без толщины. Пустой штрих и одиночный Move не создают границ, смешанная заливка/линия сохраняет объединение. Внутренний обход без выделений атомарно отклоняет кривые; управляемые кривые используют явный консервативный fallback, расширенный для square в sqrt(2) раз. Семнадцать fixtures проверяют осевые и независимые диагональные уравнения, внешние сектора и короткие рёбра, замыкание, пустую геометрию, ошибки, 24 сочетания SWF-стилей, 120 ширин, 12 оболочек кривых, метаданные, 96 равномерных преобразований и 24 полных схлопывания, 16 смешанных/вырожденных графов, чтение/запись размеров корня и hit boxes, 96 качеств Stage, 24 графа через binary/канал после удаления отправителя, замену персонажа и 16 seek, четыре потока с 96 циклами bounds/GC и 24 серии отказов C++-памяти. Пройдены 228 выбранных нативных регрессий, все 17 fixtures в SDK-free интерпретаторе без графики, 16 ASan/UBSan плюс allocation с явным --no-faults и проверки документации/примеров. Реальные отказы проверены нативно; sanitizer unwinding ограничен, LeakSanitizer отключён. Публичный C89 ABI, wire-форматы и прежняя политика round-only bounds сохраняются. Точные границы кривых, расхождение round hairline, неравномерные/shear метрики, неподдержанные опции LINESTYLE2, полная независимая Flash-приёмка, Cairo и реальные платформы открыты. Все девять этапов открыты. [Контракт](STROKE_BOUNDS.ru.md).

Cap/join-aware shape hits v0.1267–v0.1284: MovieClip point hitTest with shape=true now queries finite stroke bodies, selected round/butt/square ends and round/bevel outer joins for restored solid, linear/focal-gradient and bitmap paints. One own-scalar validator serves drawing and querying; absent selectors remain round. Curves retain bounded adaptive chords. Sixteen new fixtures cover analytic equations, short-edge outer sectors, contour topology, curve queries, legacy round equivalence, argument/metadata rejection, 24 SWF paint/style combinations, 120 width cases, 96 uniform transformations, 96 quality cases, 24 graphs through binary and channel after sender destruction, replacement and sixteen seeks, four workers with 96 query/GC epochs and 24 managed allocation-fault sweeps. Validation passes 187 selected native regressions plus the separate legacy MovieClip shape-hit regression, all 16 fixtures in a fresh SDK-free no-graphics interpreter build, 15 ASan/UBSan fixtures and allocation with explicit --no-faults. Real allocation failures pass natively; sanitizer unwinding remains limited and LeakSanitizer is disabled. Public C89 ABI and serialization formats are unchanged. Exact bounds, nonuniform/shear width metrics, unsupported LINESTYLE2 options, independent full Flash reference acceptance, Cairo and physical platforms remain open. All nine stages remain open. [Contract](STROKE_HIT_TEST.md).

Геометрический shape hitTest v0.1267–v0.1284: точечный MovieClip.hitTest с shape=true учитывает конечные тела отрезков, round/butt/square торцы и внешние round/bevel соединения сплошных, линейных/фокальных градиентных и bitmap-линий. Валидация собственных скаляров общая с отрисовкой; отсутствие selectors сохраняет round. Кривые используют ограниченное адаптивное деление. Шестнадцать новых fixtures проверяют независимые уравнения, внешние сектора коротких рёбер, топологию, кривые, прежний round, аргументы/метаданные, 24 сочетания SWF-стилей, 120 ширин, 96 равномерных преобразований, 96 качеств, 24 графа через binary и канал после уничтожения отправителя, замену персонажа и 16 seek, четыре потока с 96 циклами запроса/GC и 24 серии отказов памяти. Пройдены 187 выбранных нативных регрессий плюс отдельный прежний MovieClip shape-hit, все 16 fixtures в новой SDK-free сборке интерпретатора без графики, 15 ASan/UBSan и allocation с явным --no-faults. Реальные отказы памяти проверены нативно; sanitizer unwinding ограничен, LeakSanitizer отключён. Публичный C89 ABI и сериализация не меняются. Точные bounds, неравномерные/shear метрики, неподдержанные опции LINESTYLE2, полная независимая Flash-приёмка, Cairo и реальные платформы остаются открытыми. Все девять этапов открыты. [Контракт](STROKE_HIT_TEST.ru.md).

Symmetric LINESTYLE2 caps/joins v0.1253–v0.1266: DefineShape4 now renders matching round/butt/square caps and round/bevel joins through solid, linear/focal-gradient and bitmap stroke paints. Optional lineCap/lineJoin scalars retain style through GC and graph transfer; absent metadata retains round defaults. Shared per-call coverage selectors reach sampled masks and BitmapData.draw coverage without public C89 ABI or callback/resource/wire changes. Reserved fields remain invalid; asymmetric caps, miter and scaling/hinting flags remain explicitly unsupported. Thirteen new fixtures include independent rectangle/circular/bevel geometry checks, 24 initial paint/style cases, 120 width cases, 96 topology cases, 96 quality cases, native selector/truncation/unsupported rejection, malformed metadata and round restoration, 24 scenes through binary and channel transfer after sender destruction, 24 decoder/loader/paint C++ allocation-fault configurations, sixteen frame seeks, four OS workers completing 96 independent load/render/GC epochs, six mixed fill/stroke scenes and 24 StateNewStyles banks. The full 65536-header admission fixture passes the expanded policy. Validation passes 170 selected native AGG tests, 12 ASan/UBSan tests plus the allocation fixture with explicit --no-faults, and five SDK-free no-graphics tests from a new build directory. Actual allocation fault sweeps pass natively; sanitizer unwinding is limited and LeakSanitizer is disabled. Documentation/source links and frontend example checks pass. Miter limits, asymmetric caps, scaling/hinting, exact styled bounds/hit tests, anisotropic/sheared Flash rules, Cairo/reference raster and physical-device/foreign-platform acceptance remain open. All nine roadmap stages remain open. [Contract](STROKE_CAPS.md).

Симметричные концы/соединения LINESTYLE2 v0.1253–v0.1266: DefineShape4 рисует одинаковые round/butt/square концы и round/bevel-соединения для сплошных, линейных/фокусных градиентных и bitmap-обводок. Необязательные lineCap/lineJoin сохраняются после GC и переноса графа; отсутствие полей сохраняет round. Селекторы вызова проходят через маски и покрытие BitmapData.draw без изменения публичного C89 ABI, callbacks и resource/wire. Резервные поля недопустимы; разные концы, miter и scaling/hinting явно неподдержаны. Тринадцать новых тестов включают независимую геометрию прямоугольников/круга/bevel, 24 исходных сочетания paint/стиля, 120 ширин, 96 топологий, 96 качеств, неверные нативные селекторы/усечение/неподдержанные стили, метаданные и восстановление round, 24 сцены через сериализацию/канал после удаления отправителя, 24 серии отказов C++-памяти при декодировании/загрузке/paint, 16 перемоток, четыре OS-потока с 96 циклами загрузки/рендеринга/GC, шесть смешанных сцен и 24 банка StateNewStyles. Все 65536 заголовков проходят расширенную политику проверки. Пройдены 170 нативных AGG-тестов, 12 ASan/UBSan и allocation с явным --no-faults, пять SDK-free проверок без графики из нового каталога сборки. Настоящие отказы памяти проверены нативно; sanitizer unwinding ограничен, LeakSanitizer отключён. Проверки исходных ссылок и примеров проходят. Miter limits, разные концы, scaling/hinting, точные bounds/hit tests новых стилей, неравномерные/скошенные правила Flash, Cairo/эталонный растр и устройства/другие платформы остаются открытыми. Все девять этапов открыты. [Контракт](STROKE_CAPS.ru.md).

Bitmap LINESTYLE2 v0.1239–v0.1252: DefineShape4 accepts all four bitmap FillType modes for bounded round strokes, retaining repeat/edge-extension, nearest/premultiplied-bilinear sampling, live/disposed RGBA images, hairlines, NoClose and stage edge quality. Stroke descriptors retain lineBitmap separately from bitmap fills and preserve dictionary BitmapData identity across GC and binary/channel transfer. The shared private sampler stages every source pixel and coverage before composition, including aliased surfaces, without changing public C89 layouts/functions, callback IDs or resource/wire tags. Thirteen new fixtures cover independent known-color pixels and full-surface sampling/coverage oracles, twenty width/mode cases, sixteen open/closed/NoClose cases, twenty shifted sampling cases, sixteen quality cases, four binary/channel scene transfers after sender teardown, malformed IDs/versions/widths/metadata, live mutation/dispose, four decoder/loader/paint C++ allocation-fault configurations, sixteen seeks, four OS workers with 96 independent load/render/GC epochs, four mixed distinct-image fill/stroke scenes and four StateNewStyles banks. Validation passes 157 selected native tests including both bitmap-fill and gradient C89 tutorials, 12 ASan/UBSan tests plus explicit --no-faults allocation execution, and five fresh-build SDK-free no-graphics tests. Actual C++ allocation failures pass natively; sanitizer unwinding is limited and LeakSanitizer is disabled. Source links and frontend example checks pass. Non-round caps/joins, non-scaling/hinting flags, exact anisotropic/sheared stroke behavior, Flash reference raster/rounding and physical-device/foreign-platform acceptance remain open. All nine roadmap stages remain open. [Contract](BITMAP_STROKES.md).

Bitmap-обводки LINESTYLE2 v0.1239–v0.1252: DefineShape4 принимает четыре bitmap FillType для ограниченных круглых обводок, сохраняя repeat/продолжение края, nearest/билинейную фильтрацию с premultiplied alpha, живые/disposed RGBA-изображения, hairline, NoClose и качество краёв Stage. lineBitmap независим от bitmap-заливки и сохраняет идентичность BitmapData из словаря после GC, сериализации и канала. Общий внутренний семплер подготавливает отсчёты и покрытие до композиции, включая aliasing поверхностей; публичные C89 структуры/функции, callbacks и resource/wire-типы не изменены. Тринадцать новых тестов покрывают известные цвета и оракул всей поверхности, 20 сочетаний ширины/режима, 16 open/closed/NoClose, 20 сдвинутых семплингов, 16 качеств, четыре сцены через сериализацию/канал после удаления отправителя, неверные ID/версии/ширины/метаданные, live mutation/dispose, четыре серии отказов C++-памяти при декодировании/загрузке/paint, 16 перемоток, четыре OS-потока с 96 циклами загрузки/рендеринга/GC, четыре смешанные сцены с разными изображениями и четыре банка StateNewStyles. Пройдены 157 нативных тестов, включая C89-примеры bitmap-заливки и градиентов, 12 ASan/UBSan и allocation с явным --no-faults, пять SDK-free проверок без графики из новой сборки. Реальные отказы C++-памяти проверены нативно; sanitizer unwinding ограничен, LeakSanitizer отключён. Проверки ссылок и примеров проходят. Другие концы/соединения, non-scaling/hinting, точные неравномерные/скошенные обводки, эталонный растр/округление Flash и устройства/другие платформы остаются открытыми. Все девять этапов открыты. [Контракт](BITMAP_STROKES.ru.md).

Bounded LINESTYLE2 v0.1225–v0.1238: DefineShape4 now accepts round caps/joins, ordinary scaled widths, direct RGBA or solid/linear/radial/focal FillType paints, and NoClose. A shared fill decoder keeps 1–15-stop spread/interpolation/interior FIXED8 admission identical in fill and stroke banks. Managed strokes retain lineGradient rather than gradient; NoClose becomes owned command geometry and requires no new wire/resource/callback type. Thirteen new fixtures cover 24 initial type/mode cases, hairline through maximum UI16 widths, closed/capped topology, all 65536 flag headers, 180 stop-count/type/mode cases, all 511 interior FIXED8 focal positions, truncation/reserved/bitmap/focal rejection, twelve scenes copied through binary/channel transfer after sender destruction, six allocation-fault configurations, character replacement and sixteen seeks, four OS workers with 96 independent load/render/GC epochs, six mixed opposite-origin fill/stroke scenes and StateNewStyles banks. All 143 selected native tests pass; 12 ASan/UBSan tests and the allocation fixture with explicit --no-faults pass (sanitizer unwind limitation; real fault sweeps pass natively), as do five fresh-build SDK-free no-graphics admission/error tests. LeakSanitizer is disabled. Documentation source links and frontend example checks pass. Non-round caps/joins, non-scaling flags, pixel hinting, bitmap strokes, focal endpoints/clamping, exact Flash nonuniform/shear stroke behavior and reference raster rounding remain open. Physical-device/foreign-platform acceptance is separate; all nine roadmap stages remain open. [Contract](SHAPE4_STROKES.md).

Ограниченный LINESTYLE2 v0.1225–v0.1238: DefineShape4 принимает круглые концы/соединения, обычную масштабируемую ширину, прямой RGBA либо сплошной/линейный/радиальный/фокусный FillType и NoClose. Общий декодер сохраняет одинаковую проверку 1–15 точек, spread/interpolation и внутреннего FIXED8 в банках заливки и обводки. Градиент обводки хранится в lineGradient; NoClose преобразуется в собственные команды без нового wire/resource/callback-типа. Тринадцать новых тестов покрывают 24 исходных сочетания типа/режимов, ширины от hairline до максимального UI16, замкнутые и capped-контуры, все 65536 заголовков флагов, 180 сочетаний числа точек/типа/режимов, все 511 внутренних фокусов, усечение/резервные режимы/bitmap/границы фокуса, 12 сцен через сериализацию/канал после удаления отправителя, шесть серий отказов памяти, замену персонажа и 16 перемоток, четыре OS-потока с 96 циклами загрузки/рендеринга/GC, шесть сцен с противоположными фокусами заливки/обводки и StateNewStyles. Пройдены 143 нативных теста, 12 ASan/UBSan и allocation-тест с явным --no-faults (ограничение sanitizer unwinding; реальные отказы проверены нативно), пять SDK-free проверок загрузки/ошибок без графики из чистой сборки. LeakSanitizer отключён. Проверки исходных ссылок и примеров проходят. Другие концы/соединения, non-scaling, pixel hinting, bitmap-обводки, границы/ограничение фокуса, точная семантика неравномерных/скошенных трансформаций Flash и эталонный растр остаются открытыми. Приёмка устройств/других платформ отдельная; все девять этапов открыты. [Контракт](SHAPE4_STROKES.ru.md).

DefineShape4 fills v0.1211–v0.1224: the SWF8 scene loader decodes fill-only tag 83 with separate validated edge bounds, RGBA solid/bitmap fills, 1–15 ordered gradient stops, PAD/REFLECT/REPEAT, RGB/linearRGB and exact signed interior FIXED8 focal positions. Optional scalar graph metadata preserves modes through GC, binary/channel copies and sender teardown. Legacy Shape1/2/3 admission stays unchanged. Twelve new fixtures cover 18 initial mode cases, 90 stop-count/mode cases, all 511 interior focal values, malformed/truncated records, old-version/duplicate/nested-definition rejection, allocation fault sweeps, four bitmap modes, StateNewStyles, character replacement and 16 seeks, plus four OS workers completing 96 independent load/render/GC epochs. Validation passes 130 selected native tests, 11 ASan/UBSan tests plus the allocation fixture with explicit --no-faults (sanitizer unwinding limitation; real fault sweeps pass natively), and three SDK-free no-graphics admission/error tests. LeakSanitizer is disabled. Documentation source links and frontend example checks pass. Nonempty LINESTYLE2 banks, focal endpoints/clamping, Flash reference raster/rounding comparisons, complete stroke semantics and physical-device/foreign-platform acceptance remain open. All nine roadmap stages remain open. [Contract](SHAPE4_FILLS.md).

Заливки DefineShape4 v0.1211–v0.1224: загрузчик сцены SWF8 декодирует тег 83 без обводок, проверяет отдельный EdgeBounds, принимает RGBA solid/bitmap-заливки, 1–15 упорядоченных точек, PAD/REFLECT/REPEAT, RGB/linearRGB и точный знаковый внутренний FIXED8-фокус. Скалярные свойства графа сохраняют режимы после GC, сериализации, переноса через канал и удаления отправителя. Проверки Shape1/2/3 сохранены. Двенадцать новых тестов покрывают 18 исходных режимов, 90 сочетаний числа точек и режимов, все 511 внутренних фокусов, повреждённые/усечённые записи, старые версии, повторные ID и вложенные определения, отказы памяти, четыре bitmap-режима, StateNewStyles, замену персонажа и 16 перемоток; четыре OS-потока выполняют 96 независимых циклов загрузки/рендеринга/GC. Пройдены 130 нативных тестов, 11 ASan/UBSan-тестов и allocation-тест с явным --no-faults (ограничение sanitizer unwinding; реальные отказы проверены нативно), три SDK-free проверки загрузки/ошибок без графики. LeakSanitizer отключён. Ссылки на исходники и проверки примеров проходят. Непустые банки LINESTYLE2, границы/ограничение фокуса, сравнение с Flash, полная семантика обводок и приёмка устройств/других платформ остаются открытыми. Все девять этапов открыты. [Контракт](SHAPE4_FILLS.ru.md).

Interior focal gradients v0.1197–v0.1210: additive C89 fill/stroke entries and SWF8 radial beginGradientFill/lineGradientStyle accept signed focal positions strictly inside (-1,1), with RGB/linearRGB and PAD/REFLECT/REPEAT. Zero preserves centered bytes; [FVM_Gradient](../include/flashvm/gradient.h#L48) layout, callback IDs and wire/resource types are unchanged. A cancellation-safe ray solver selects ratio before existing color/coverage composition. Finite endpoint/outside script inputs remain UNSUPPORTED; native inputs are INVALID_ARGUMENT. Validation passes 118 selected native gradient/raster/scene/graph/GC/quality/tutorial checks, ten focused ASan/UBSan checks plus explicit no-throw/no-fault runs; LeakSanitizer is disabled. Independent horizontal tables, 288 ray-contour samples and nearest-interior boundary samples pass. Real AVM1 tests cover 144 host/SWF8 interpreter/manual/automatic JIT configurations, each with success and atomic boundary rejection (288 calls), checking native counters. Four OS workers complete 128 isolated paint/GC epochs; 192 signed focal affine/alpha/quality renders pass. Copy/duplicate/current-active aliases, binary/channel sender teardown, mixed opposite origins, raw metadata/getter exclusion, numeric coercion effects and allocation fault sweeps are covered. SDK-free C89 admission/invalid-input checks pass; three graphic tutorial checks explicitly skip. A renamed detached component configures and its copied checker passes against the native executable, without a separate detached build claim. Endpoints/clamping, Flash Fixed8/reference rounding, DefineShape4/LineStyle2, complete stroke semantics and device/foreign-platform acceptance remain open. All nine roadmap stages remain open. [Contract](FOCAL_GRADIENTS.md).

Внутренние focal-градиенты v0.1197–v0.1210: добавлены C89 fill/stroke entries и signed focal строго внутри (-1,1) для radial beginGradientFill/lineGradientStyle SWF8, RGB/linearRGB, PAD/REFLECT/REPEAT. Zero сохраняет centered bytes; layout [FVM_Gradient](../include/flashvm/gradient.h#L48), callback IDs и wire/resource types прежние. Устойчивый ray solver выбирает отношение до прежней color/coverage композиции. Конечные endpoint/outside script-аргументы остаются UNSUPPORTED, native — INVALID_ARGUMENT. Прошли 118 выбранных native gradient/raster/scene/graph/GC/quality/tutorial проверок, десять focused ASan/UBSan и явные no-throw/no-fault запуски; LeakSanitizer выключен. Проверены независимые горизонтальные таблицы, 288 ray-contour samples и ближайшие внутренние значения у границы. Реальные AVM1 тесты охватывают 144 host/SWF8 interpreter/manual/automatic JIT конфигурации: success и атомарный boundary rejection в каждой (288 вызовов), с native counters. Четыре OS worker проходят 128 независимых paint/GC циклов; проверены 192 signed focal affine/alpha/quality отрисовки. Проверены copy/duplicate/current-active aliases, binary/channel после уничтожения отправителя, mixed opposite origins, raw metadata без getters, numeric coercion effects и ошибки выделения. SDK-free C89 admission/invalid-input проверки проходят; три graphic tutorial явно пропускаются. Переименованный detached-компонент конфигурируется, copied checker проходит на native executable без заявления отдельной detached-сборки. Endpoints/clamping, Flash Fixed8/эталонное округление, DefineShape4/LineStyle2, полная stroke семантика, устройства и другие платформы открыты. Все девять этапов открыты. [Контракт](FOCAL_GRADIENTS.ru.md).


Linear-light RGB v0.1183–v0.1196: additive C89 fill/stroke interpolation selectors and SWF8 beginGradientFill/lineGradientStyle support linearRGB for linear and centered-radial PAD/REFLECT/REPEAT ramps. [FVM_Gradient](../include/flashvm/gradient.h#L48) layout, old RGB defaults and callback IDs remain unchanged. The sampler decodes at most fifteen sRGB stops into paint-local storage, interpolates RGB in linear light, re-encodes before color transforms and keeps alpha straight/linear. Endpoints and constant channels remain exact. Validation passes 105 selected native gradient/raster/scene/graph/GC/quality/tutorial tests, ten focused ASan/UBSan checks plus explicit no-throw/no-fault runs; LeakSanitizer is disabled. Independent numeric tables cover dark transfer branches, duplicate stops, alpha/source-over and old RGB byte identity. Seventy-two real host/SWF8 AVM1 interpreter/manual/automatic JIT combinations check native counters; four OS workers complete 128 isolated paint/GC epochs; 96 affine/alpha/quality renders pass. Mixed RGB/linearRGB fill/stroke binary graphs retain independent policies after sender teardown. SDK-free C89 validation passes and two graphic tutorial checks explicitly skip. A renamed detached component configures and its copied checker passes against the native executable; no separate detached build is claimed. Counted names, version gates, copied inputs, duplicate/current-active aliases, raw metadata/getter exclusion and preparation fault sweeps are covered. DefineShape4/LineStyle2, nonzero focal, complete stroke scaling/caps/joins/mid-path fill semantics, per-pixel work metering and original-player/device/foreign-platform acceptance remain open. All nine roadmap stages remain open. [Contract](LINEAR_RGB_GRADIENTS.md).

LinearRGB v0.1183–v0.1196: добавлены C89 fill/stroke interpolation selectors и linearRGB для beginGradientFill/lineGradientStyle SWF8, linear/centered-radial PAD/REFLECT/REPEAT. Layout [FVM_Gradient](../include/flashvm/gradient.h#L48), старые RGB defaults и callback IDs сохранены. До пятнадцати sRGB stops декодируются в paint-local память, RGB интерполируется в линейном свете и кодируется до color transform; alpha остаётся straight/linear. Endpoints и постоянные каналы точные. Прошли 105 выбранных native gradient/raster/scene/graph/GC/quality/tutorial тестов, десять focused ASan/UBSan проверок и явные no-throw/no-fault запуски; LeakSanitizer выключен. Независимые числовые таблицы проверяют тёмные transfer branches, duplicate stops, alpha/source-over и старую RGB byte identity. Проверены 72 реальных host/SWF8 AVM1 interpreter/manual/automatic JIT сочетания с native counters, четыре OS worker и 128 независимых paint/GC циклов, 96 affine/alpha/quality отрисовок. Mixed RGB/linearRGB fill/stroke binary graphs сохраняют разные политики после уничтожения отправителя. SDK-free C89 validation проходит, две graphic tutorial проверки явно пропускаются. Переименованный detached-компонент конфигурируется, скопированный checker проходит на native executable без заявления отдельной detached-сборки. Проверены counted names, версии, копирование аргументов, duplicate/current-active aliases, raw metadata без getters и ошибки подготовки. DefineShape4/LineStyle2, ненулевой focal, полная stroke scaling/caps/joins/mid-path fill семантика, per-pixel metering, эталонный плеер, устройства и другие платформы остаются открыты. Все девять этапов открыты. [Контракт](LINEAR_RGB_GRADIENTS.ru.md).


Gradient strokes v0.1169–v0.1182: additive C89 [fvm_path_stroke_gradient](../include/flashvm/gradient.h#L82) and SWF8 lineGradientStyle support linear/centered-radial PAD/REFLECT/REPEAT ordinary-RGB ramps. Existing [FVM_Gradient](../include/flashvm/gradient.h#L48) layout and callback IDs are retained; the new method callback is appended. Copied current/active stroke aliases, solid/clear/endFill transitions, duplicate and binary/channel ownership are covered. Validation: 91 selected native gradient/raster/scene/graph/GC/quality/tutorial tests pass, plus the independent mixed fill/stroke binary-transfer fixture. Ten focused ASan/UBSan checks and explicit no-throw/no-fault runs pass with LeakSanitizer disabled. Real AVM1 exercises 72 host/SWF8 interpreter/manual/automatic JIT combinations with native entry counts; four OS workers complete 128 isolated paint/GC epochs. Quality/affine/alpha tests cover 48 renders. SDK-free C89 validation passes and the graphic tutorial explicitly skips. A renamed detached component configures and its copied checker passes against the native executable; no separate detached build is claimed. Preparation fault sweeps preserve the old style/active path or destination pixels, without rolling back coercion side effects. DefineShape4/LineStyle2, linearRGB, nonzero focal, complete line caps/joins/scaling/mid-path fill semantics, original-player and physical/foreign-platform acceptance remain open. All nine roadmap stages remain open. [Contract](GRADIENT_STROKES.md).

Градиентные обводки v0.1169–v0.1182: добавлены C89 [fvm_path_stroke_gradient](../include/flashvm/gradient.h#L82) и SWF8 lineGradientStyle для linear/centered-radial PAD/REFLECT/REPEAT с обычным RGB. Layout [FVM_Gradient](../include/flashvm/gradient.h#L48) и прежние callback IDs сохранены; новый callback добавлен в конец таблицы. Проверены copied current/active aliases, solid/clear/endFill transitions, duplicate и binary/channel ownership. Прошли 91 выбранный native gradient/raster/scene/graph/GC/quality/tutorial тест и дополнительный mixed fill/stroke binary-transfer fixture. Десять focused ASan/UBSan проверок и явные no-throw/no-fault запуски прошли с выключенным LeakSanitizer. Реальные AVM1-вызовы проверяют 72 сочетания host/SWF8 interpreter/manual/automatic JIT с native entry counts; четыре OS worker проходят 128 независимых paint/GC циклов. Проверки quality/affine/alpha охватывают 48 отрисовок. SDK-free C89 validation проходит; graphic tutorial явно пропускается. Переименованный detached-компонент конфигурируется, его скопированный checker проходит на native executable без заявления отдельной detached-сборки. Ошибки подготовки сохраняют прежний стиль/active path или пиксели, не отменяя побочные эффекты coercion. DefineShape4/LineStyle2, linearRGB, ненулевой focal, полная caps/joins/scaling/mid-path fill семантика, эталонный плеер, реальные устройства и другие платформы остаются открыты. Все девять этапов открыты. [Контракт](GRADIENT_STROKES.ru.md).


Gradient spread v0.1160–v0.1168 adds unsigned C89 PAD/REFLECT/REPEAT selection without changing [FVM_Gradient](../include/flashvm/gradient.h#L48) layout or the legacy PAD entry, plus Flash 8 beginGradientFill modes and optional copied graph metadata. Validation: 16 selected native gradient/quality/example tests pass; three focused ASan/UBSan tests pass with LeakSanitizer disabled; SDK-free NO_GRAPHICS C89 validation passes. Allocation sweeps preserve prior style and pixels on preparation failure; coercion errors retain explicit script side effects. New-mode JIT execution, worker concurrency, reference-player comparisons and physical/foreign platforms are not established by this series. DefineShape4, linearRGB, nonzero focal and lineGradientStyle remain open, as do all nine roadmap stages. [Contract](GRADIENT_SPREAD.md).

Gradient spread v0.1160–v0.1168: добавлены unsigned C89 selectors PAD/REFLECT/REPEAT без изменения layout [FVM_Gradient](../include/flashvm/gradient.h#L48) и старого PAD-вызова, режимы beginGradientFill для Flash 8 и optional metadata копируемых записей. Прошли 16 выбранных native gradient/quality/example тестов, три focused ASan/UBSan теста (LeakSanitizer выключен) и C89 validation сборки NO_GRAPHICS. Ошибки подготовки сохраняют прежний стиль и пиксели; ошибки coercion сохраняют явные побочные эффекты скрипта. Выполнение новых режимов через JIT, конкурентность workers, сравнение с эталонным плеером, реальные устройства и другие платформы этой серией не подтверждены. DefineShape4, linearRGB, ненулевой focal и lineGradientStyle открыты; все девять этапов roadmap также открыты. [Контракт](GRADIENT_SPREAD.ru.md).


TextField visible-line observers and metered discovery v0.1146–v0.1159: supported native geometry/text/current-format edits now compare all five scroll properties, including bottomScroll. A changed bottom visible line notifies even when offsets and maxima agree. Descriptor-only admission preserves exact-first SWF6 folding/visibility and inherited/resolver discovery, charging exact lookups, prototype visits and every visited fallback entry through the shared preparation/delivery work budget. Validation passes 196 selected native text/font/graph/tutorial checks, ten focused ASan/UBSan checks plus explicit no-throw callback and no-fault allocation runs; LeakSanitizer is disabled. Allocation sweeps additionally cover all three edit kinds with and without the registry fast path. Ordinary tests distinguish rollback from committed partial delivery and cover VM/getter/C++ errors. Twenty-four version/name/descriptor combinations invoke no probe-time getter; large SWF6 tables exhaust work before publication and cover committed work failures. Cycles/foreign graphs and output/depth cleanup are checked. Twenty-seven real SWF6–8 edit/execution combinations exercise interpreter/manual/native JIT with native entry counts. Eighteen host/SWF4–8 edit combinations preserve old-version gates and no programmatic onChanged. Nested edits retain final content/style and rooted removed recipients. Four independent OS workers check 128 bottom-only text/GC epochs; binary/channel receivers keep fonts/listeners after sender destruction. SDK-free C89 ABI/admission passes, three font tutorials explicitly skip. A renamed detached component configures with bundled static font dependencies; its copied C89 checker passes against the native executable, without a separate detached build. C89 callback trace is 1 2 1 2 1 1 1 1 1 1 1; bottom-line trace is 2 2 2 2 3 3 3 1 1 2 1, final offsets=1/0, maxima=2/40, bottomScroll=1. Full original-player rounding/edit semantics, input/onChanged, HTML/mixed styles, external reflow/font-source rebinding, Selection/focus, SWF display-list text, devices/foreign platforms and all nine roadmap stages remain open. Name-byte processing and font work are not newly metered. [Contract](TEXT_VISIBLE_EVENTS.md).

Наблюдатели видимых строк и metered discovery TextField v0.1146–v0.1159: native geometry/text/current-format edits сравнивают пять scroll properties, включая bottomScroll. Изменение нижней видимой строки уведомляет даже при неизменных offsets/maxima. Descriptor-only admission сохраняет exact-first folding/visibility SWF6 и inherited/resolver discovery; exact lookup, prototype visit и каждая посещённая fallback запись расходуют общий work подготовки/доставки. Прошли 196 выбранных native text/font/graph/tutorial проверок, десять focused ASan/UBSan и отдельные no-throw callback/no-fault allocation запуски; LeakSanitizer отключён. Allocation sweep дополнительно покрывает три edit вида с registry fast path и без него. Обычные тесты различают rollback и committed partial delivery, проверяют ошибки VM/getter/C++. Двадцать четыре version/name/descriptor комбинации не вызывают getter на probe; большие SWF6 таблицы исчерпывают work до публикации и проверяют committed work failures. Проверены cycles/foreign graphs, output/depth cleanup. Двадцать семь реальных SWF6–8 edit/execution комбинаций исполняют interpreter/manual/native JIT с native entry counts. Восемнадцать host/SWF4–8 edit комбинаций сохраняют version gates и отсутствие программного onChanged. Nested edits сохраняют итоговые content/style и roots удалённых recipients. Четыре независимых OS-worker проверяют 128 bottom-only text/GC эпох; binary/channel receivers владеют fonts/listeners после уничтожения sender. SDK-free C89 ABI/admission проходит, три font tutorial явно пропускаются. Переименованный detached-компонент конфигурируется с bundled static fonts; скопированный C89 checker проходит на native executable без отдельной detached-сборки. Callback trace C89: 1 2 1 2 1 1 1 1 1 1 1; bottom-line trace: 2 2 2 2 3 3 3 1 1 2 1; итог offsets=1/0, maxima=2/40, bottomScroll=1. Полная original-player rounding/edit семантика, ввод/onChanged, HTML/mixed styles, external reflow/font-source rebinding, Selection/focus, текст SWF display list, устройства/другие платформы и все девять стадий открыты. Работа с байтами имён и font engine не получает нового metering. [Контракт](TEXT_VISIBLE_EVENTS.ru.md).

TextField content/current-format scroll observers v0.1131–v0.1145: counted text assignment, replaceText and setTextFormat compare proposed content/style geometry before publication. Changed effective offsets or maxima notify field-first and rooted listener snapshots after content/style/layout/autoSize geometry and clamped offsets commit together. Unchanged tuples, future formatting and decoration-only changes stay silent; loaded identical counted text preserves current formatting. replaceText retains existing strict UTF-16 range boundaries and owned/aliased snapshot semantics. Validation passes 185 selected native text/font/graph/tutorial checks, ten focused ASan/UBSan checks plus explicit no-throw callback and no-fault allocation runs; LeakSanitizer is disabled. Ordinary builds sweep allocation/work failures for all three edit operations, distinguish rollback from committed partial delivery, and cover VM/getter/C++ callback errors. Reentrant edits retain nested content/style and rooted removed recipients. Twenty-seven SWF6–8 edit/execution combinations exercise real AVM1 SetMember/CallMethod in interpreter/manual/native JIT with actual native entry counts. Four independent OS workers check 128 text/layout/GC epochs; binary/channel receivers retain listener/font ownership after sender teardown. SWF4/5 remain silent, programmatic onChanged is not synthesized, and autoSize center anchors survive range-neutral edits. SDK-free C89 ABI/admission passes; three font tutorials explicitly skip. A renamed detached component configures with bundled static font dependencies; its copied C89 observer checker passes against the native executable, without a separate detached build. The C89 trace is 1 2 1 2 1 1 1 1 1 1 with final scroll=1/hscroll=0 and maxima=1/40. Full bottomScroll/reference rounding, input/onChanged, HTML/mixed styles, automatic external reflow/font-source rebinding, SWF text display-list integration, devices/foreign platforms and all nine roadmap stages remain open. [Contract](TEXT_EDIT_EVENTS.md).

Наблюдатели прокрутки при content/current-format edits v0.1131–v0.1145: counted text assignment, replaceText и setTextFormat сравнивают proposed content/style geometry до публикации. Изменения effective offsets/maxima уведомляют field-first и rooted snapshot listeners после общего commit текста/стиля/layout/autoSize geometry и clamped offsets. Unchanged tuple, future formatting и decoration-only изменения молчаливы; loaded identical counted text сохраняет current formatting. replaceText сохраняет строгие UTF-16 boundaries и owned/aliased snapshot семантику. Прошли 185 выбранных native text/font/graph/tutorial проверок, десять focused ASan/UBSan и отдельные no-throw callback/no-fault allocation запуски; LeakSanitizer отключён. Обычная сборка перебирает allocation/work failures для трёх операций, различает rollback и committed partial delivery, проверяет ошибки VM/getter/C++. Reentrant edits сохраняют nested content/style и roots удалённых recipients. Двадцать семь SWF6–8 edit/execution комбинаций исполняют настоящие AVM1 SetMember/CallMethod в interpreter/manual/native JIT с native entry counts. Четыре независимых OS-worker выполняют 128 text/layout/GC эпох; binary/channel receivers сохраняют listener/font ownership после уничтожения sender. SWF4/5 остаются молчаливыми, программный onChanged не синтезируется, autoSize center anchors сохраняются при range-neutral edits. SDK-free C89 ABI/admission проходит; три font tutorial явно пропускаются. Переименованный detached-компонент конфигурируется с bundled static fonts; его скопированный C89 checker проходит на native executable без отдельной detached-сборки. C89 trace: 1 2 1 2 1 1 1 1 1 1, итог scroll=1/hscroll=0, maxima=1/40. Полная bottomScroll/reference rounding семантика, ввод/onChanged, HTML/mixed styles, automatic external reflow/font-source rebinding, текст SWF display list, устройства/другие платформы и все девять стадий остаются открытыми. [Контракт](TEXT_EDIT_EVENTS.ru.md).

TextField dimension/layout observers v0.1118–v0.1130: _width/_height, multiline, wordWrap and autoSize compare effective offsets and maxima through an independently measured candidate. Potential observer descriptors, inherited handlers, SWF6 folded names/visibility and loaded __resolve are detected without invoking script. Fields without potential observers retain lazy admission; observed layout errors surface before publication. Commit publishes measured geometry and clamped positions before field-first rooted snapshot delivery; nested writes remain authoritative. Text/style/font events and bottomScroll-only changes remain outside this trigger scope. Validation passes 174 selected native text/font/graph/tutorial checks, ten focused ASan/UBSan checks plus explicit no-throw callback and no-fault allocation runs; LeakSanitizer is disabled. Ordinary builds sweep allocation/work failures on both sides of publication and VM/getter/C++ errors. Real SWF6–8 AVM1 SetMember agrees across interpreter/manual/native JIT with native entry counts; dynamic resolver code runs once after publication. Four independent OS workers check 128 geometry/GC epochs. Binary/channel receivers retain fonts/listeners after sender destruction. SDK-free C89 ABI/admission passes; three font tutorials explicitly skip. A renamed detached component configures with bundled static font dependencies and its copied C89 observer checker passes against the native executable; no separate detached build. Exact C89 callback order is 1 2 1 2 1 1 1, final scroll=1/hscroll=0. Input/onChanged, text/style events, HTML/mixed styles, SWF display-list text, device/foreign-platform acceptance and all nine roadmap stages remain open. [Contract](TEXT_GEOMETRY_EVENTS.md).

Наблюдатели размеров/раскладки TextField v0.1118–v0.1130: _width/_height, multiline, wordWrap и autoSize сравнивают effective offsets и maxima через независимо измеренный candidate. Потенциальные descriptors, inherited handlers, folding/visibility SWF6 и loaded __resolve обнаруживаются без script. Без потенциальных observers сохраняется lazy admission; observed layout errors возникают до публикации. Commit публикует измеренную геометрию и clamped positions до field-first rooted snapshot delivery; вложенные записи сохраняют итоговое состояние. События от text/style/fonts и изменения только bottomScroll вне этого триггера. Прошли 174 выбранные native text/font/graph/tutorial проверки, десять focused ASan/UBSan и отдельные no-throw callback/no-fault allocation запуски; LeakSanitizer отключён. Обычная сборка перебирает allocation/work failures до/после публикации и ошибки VM/getter/C++. Реальные AVM1 SetMember SWF6–8 совпадают в interpreter/manual/native JIT с native entry counts; dynamic resolver вызывается один раз после публикации. Четыре независимых OS-worker проверяют 128 geometry/GC эпох. Binary/channel receivers сохраняют fonts/listeners после уничтожения sender. SDK-free C89 ABI/admission проходит, три font tutorial явно пропускаются. Переименованный detached-компонент конфигурируется с bundled static fonts; его скопированный C89 checker проходит на native executable без отдельной detached-сборки. Точный callback trace C89: 1 2 1 2 1 1 1, итог scroll=1/hscroll=0. Ввод/onChanged, события text/style, HTML/mixed styles, текст SWF display list, устройства/другие платформы и все девять стадий остаются открытыми. [Контракт](TEXT_GEOMETRY_EVENTS.ru.md).

TextField explicit scroll observers v0.1104–v0.1117: addListener/removeListener use bounded graph-owned identities; effective explicit offset changes publish state before field-first onScroller and rooted snapshot listeners. Source arguments, duplicate/removal semantics, live handler replacement, nested writes and no-op suppression are verified. Binary/channel transfer retains registrations and collects unreachable cycles; only retired rootless method slots upgrade, while saved Function aliases and captured host overrides retain their bodies. SWF4/5 suppress these events; SWF6–8 real AVM1 setters agree across interpreter/manual/native JIT with actual native entry counts. Four independent OS workers check 128 epochs. Allocation sweeps and work limits distinguish prepublication rollback from committed partial delivery; VM/getter/C++ callback failures retain completed effects. Validation passes 163 selected native text/font/graph/tutorial checks, 17 ASan/UBSan checks plus explicit no-throw callback and no-fault allocation runs; LeakSanitizer is disabled. SDK-free C89 ABI/admission passes and three font tutorials explicitly skip. A renamed detached text component configures with bundled static font dependencies; its copied observer checker passes against the native executable, without a separate detached build. The C89 callback tutorial checks exact order and final offsets. Geometry-wide notifications, onChanged/input, HTML/mixed styles, SWF display-list text, physical devices/foreign platforms and all nine roadmap stages remain open. [Contract](TEXT_SCROLL_EVENTS.md).

Наблюдатели явной прокрутки TextField v0.1104–v0.1117: addListener/removeListener хранят ограниченный список identities в managed graph; эффективная запись offsets публикует состояние до field-first onScroller и rooted snapshot listeners. Проверены source argument, duplicate/removal, живая замена handler, вложенные записи и отсутствие события при неизменной позиции. Binary/channel перенос сохраняет регистрации, GC собирает недостижимые циклы; обновляются только retired rootless method slots, а сохранённые Function aliases и host overrides сохраняют тело. SWF4/5 не доставляют эти события; реальные AVM1 setters SWF6–8 совпадают в interpreter/manual/native JIT с проверкой native entry counts. Четыре независимых OS-worker проверяют 128 эпох. Перебор allocation failures и work limits различает rollback до публикации и частичную доставку после commit; ошибки VM/getter/C++ callback сохраняют выполненные эффекты. Прошли 163 выбранные native text/font/graph/tutorial проверки, 17 ASan/UBSan и отдельные no-throw callback/no-fault allocation запуски; LeakSanitizer отключён. SDK-free C89 ABI/admission проходит, три font tutorial явно пропускаются. Переименованный detached text-компонент конфигурируется с bundled static fonts; скопированный observer checker проходит на native executable без отдельной detached-сборки. C89 tutorial проверяет точный порядок callback и итоговые offsets. События всей геометрии, onChanged/ввод, HTML/mixed styles, текст SWF display list, реальные устройства/другие платформы и все девять стадий открыты. [Контракт](TEXT_SCROLL_EVENTS.ru.md).

Uniform TextField scrolling v0.1090–v0.1103: the host-created text bridge implements writable one-based scroll and zero-based hscroll plus read-only maxscroll/maxhscroll/bottomScroll. An additive C89 observation copies effective ranges, line spacing, scroll displacement and the inner host clip rectangle. Exported glyph and underline contours include the same translation; intrinsic metrics and parent _x/_y remain independent. Optional binary/channel state preserves active positions and legacy defaults, upgrades only retired rootless native stubs, validates actual restore bounds and independently owns receiver fonts/text. Graph capture copies effective positions without mutating pending source requests. Validation passes 153 selected native text/font/graph/tutorial checks, nine focused full-font ASan/UBSan checks plus an explicit no-fault allocation-success run. Ordinary builds sweep query/path allocation failures and verify conversion exceptions; LeakSanitizer is disabled. Tests cover wrapping and preserved whitespace, CRLF/empty/count-NUL lines, leading/underline, autoSize, zero viewports, clamping, exact contour shifts, stale query outputs, legacy accessors, sender destruction and GC. SWF6–8 AVM1 GetMember/SetMember agrees across interpreter/manual/native JIT with actual native entries asserted; reentrant numeric conversion measures updated geometry and retains the GC barrier. Four OS workers own separate VMs/fonts and check 128 scroll/export/GC epochs; cached native observations run 128 times without C++ allocation. The C89 --scroll tutorial checks analytic ranges and actual exported bounds. SDK-free C89 ABI/admission passes and both font tutorials explicitly skip. A renamed detached text component configures with its bundled static font dependencies; the copied scroll checker passes against the native executable, without a separate detached build. Clipping is explicitly host-owned; full original-player rounding/edit semantics, onScroller/listeners, mixed styled/HTML fields, SWF font/text display-list integration, input, physical platforms/devices and all nine roadmap stages remain open. [Contract](TEXT_SCROLL.md).

Прокрутка одностильного TextField v0.1090–v0.1103: host-created bridge реализует запись scroll от единицы/hscroll от нуля и чтение maxscroll/maxhscroll/bottomScroll. Новый C89 query копирует диапазоны, baseline step, scroll displacement и внутренний clip rectangle хоста. Glyph/underline-контуры получают одинаковое смещение; intrinsic metrics и parent _x/_y независимы. Optional binary/channel state сохраняет активные позиции и legacy defaults, обновляет только retired rootless stubs, проверяет фактические границы receiver и независимо владеет шрифтами/текстом. Graph capture копирует эффективные позиции без изменения отложенного source request. Прошли 153 выбранные native text/font/graph/tutorial проверки, девять focused full-font ASan/UBSan и отдельный no-fault allocation-success запуск. Обычная сборка перебирает query/path allocation failures и исключения conversion; LeakSanitizer отключён. Проверены wrapping/whitespace, CRLF/пустые/count-NUL строки, leading/underline, autoSize, нулевые viewport, clamp, точные смещения контуров, выходы ошибок, legacy accessors, уничтожение sender и GC. AVM1 GetMember/SetMember SWF6–8 совпадает в interpreter/manual/native JIT с проверкой настоящих native entries; reentrant conversion учитывает свежую геометрию и GC barrier. Четыре OS-worker владеют отдельными VM/fonts и выполняют 128 scroll/export/GC эпох; cached query повторён 128 раз без C++ выделений. C89 --scroll проверяет аналитические диапазоны и реальные bounds. SDK-free C89 ABI/admission проходит, оба font tutorial явно дают skip. Переименованный отделённый text-компонент конфигурируется с bundled static fonts; скопированный checker проходит на native executable без отдельной detached-сборки. Clipping принадлежит хосту; полная original-player rounding/edit семантика, onScroller/listeners, mixed styled/HTML fields, SWF font/text display list, ввод, физические платформы/устройства и все девять стадий открыты. [Контракт](TEXT_SCROLL.ru.md).

Prepared authored MP3 seeks v0.1077–v0.1089: native snapshots retain original decoded prefixes and signed block adjustments; additive immutable position and transactional output APIs apply authored offsets only on discontinuities. Desktop root navigation preserves selected-frame authorization, including backward starts across visual gaps and latency-shifted starting blocks. Existing block-start APIs and continuous PCM retain their behavior. Validation passes 241 selected native regression/tutorial/CLI checks, five selected full-profile ASan/UBSan checks plus explicit no-throw output and no-fault allocation runs, and nine SDK-free checks. Ordinary builds cover callback exceptions and all four allocation failures; LeakSanitizer is disabled. Six MPEG vectors exercise signed bounds, two latencies, empty markers, exact end, unchanged failure outputs and ordinary PCM fallback. Four OS workers check 256 post-VM epochs; zero-allocation controls check 128 epochs. Independent FFmpeg compares 192 complete C89-exported suffixes across FWS/CWS, signed offsets, latency and EOF. Real SDL dummy queues verify actual MovieClip interpreter/native-JIT execution and GC; a running worker submits nothing before a selected future authored frame and resumes after authorization. A renamed detached SDK-free component configures and its copied oracle passes against the native exporter; no separate detached build. Negative initial latency, arbitrary MPEG decoder restart, complete reference read-ahead/source-time A/V drift, child timelines/dictionaries, physical devices/foreign platforms and all nine roadmap stages remain open. [Contract](MP3_FRAME_SEEK.md).

Авторская MP3-перемотка v0.1077–v0.1089: snapshot сохраняет исходные декодированные префиксы и знаковые смещения; новые immutable position и transactional output API применяют их только при навигации. Desktop сохраняет разрешение выбранного авторского кадра, включая обратные позиции через пустой кадр и начальный блок, сдвинутый задержкой. Прежние block-start API и непрерывный PCM сохраняют поведение. Прошла 241 выбранная native regression/tutorial/CLI проверка, пять full-profile ASan/UBSan и отдельные no-throw output/no-fault allocation запуски, девять SDK-free проверок. Исключения callback и четыре allocation failure проверены обычной сборкой; LeakSanitizer отключён. Шесть MPEG-векторов проверяют знаковые границы, две задержки, пустые блоки, точный конец, неизменность выхода при ошибке и обычный PCM. Четыре OS-worker выполняют 256 post-VM эпох; без выделений проверены 128 эпох. Независимый FFmpeg сравнивает 192 полных C89-выгрузки для FWS/CWS, обоих знаков, задержки и EOF. Настоящие SDL dummy-очереди проверяют MovieClip interpreter/native-JIT и GC; работающий worker не отправляет PCM до выбранного будущего авторского кадра и продолжает после разрешения. Переименованный отделённый SDK-free компонент конфигурируется, скопированный oracle проходит на native exporter; отдельной detached-сборки не было. Отрицательная начальная задержка, произвольный MPEG restart, полное эталонное чтение вперёд/source-time A/V drift, дочерние таймлайны/словари, устройства/другие платформы и все девять стадий остаются открытыми. [Контракт](MP3_FRAME_SEEK.ru.md).

Mixed BASE/TAIL origin clocks v0.1038–v0.1050: an optional fixed 32 KiB bitmap tracks accepted output origins through validated FIFO dequeue. Adapted writes are BASE (including zero PCM and event mixing); explicit event-only pumps are TAIL (including chosen padding/releases). Pending retries are excluded until acknowledgement and preserve origin across gate/stop/retry changes. Additive storage/mode/observation APIs preserve old predictor meanings and untracked callbacks. Validated writes observe room before render, with no allocation or fallible callback after acceptance. Paired stream snapshots carry the actual latest base admission observation. Desktop mixed acquisition preflights/enables the origin journal inside its existing adapter budget; --stats reports separate accepted/dequeued categories. Validation passes 211 native regression/tutorial/CLI checks, 65 selected ASan/UBSan checks plus thirteen explicit --no-throw runs, and eight SDK-free core/tutorial checks. Additional mixed compatibility and options/help checks pass. Ordinary builds cover exceptions/allocation failures; LeakSanitizer is disabled. Evidence includes seeded wrap/capacity/2^53 boundaries (not huge PCM or duration runs), allocation rollback and zero-allocation scheduling, exact converted PCM and 256 epochs on four independent OS workers. A real SDL dummy worker verifies host pause, root Stop TAIL drain, retained source grid, BASE resume, GC/native JIT and acknowledged epoch cancellation. FWS/CWS CLI tests assert PCM and origin totals in both VM modes. The C89 tenth --origins mode checks 17 exact frames, BASE9/TAIL8 and five retained retries with an independent rational oracle. A renamed detached component configures with explicit SDK and its copied ten-mode checker passes against the native binary; no separate detached build. Origin bookkeeping does not reconstruct SWF source/DAC timestamps or implement automatic A/V/drift/seek correction. Child timelines/dictionaries, complete codec/reference latency, other backend/platform/device acceptance and all nine stages remain open. [Contract](MIX_ORIGIN_CLOCK.md).

Origin-часы BASE/TAIL v0.1038–v0.1050: опциональный фиксированный bitmap 32 KiB учитывает принятые origin-позиции до проверенного dequeue. Adapted.write — BASE, включая нулевой PCM и примешанные события; explicit event-only pump — TAIL, включая padding/release. Pending retry не считается до OK и сохраняет origin при gate/stop/смене tail API. Новые storage/mode/observation API сохраняют смысл старых predictors и untracked callbacks. Место проверяется до render; после OK нет аллокаций или ошибочного callback. Парный stream получает фактическое последнее наблюдение допуска BASE. Desktop mixed-acquisition проверяет и включает журнал в прежнем adapter budget; --stats сообщает раздельные accepted/dequeued категории. Прошли 211 native regression/tutorial/CLI проверок, 65 выбранных ASan/UBSan плюс тринадцать --no-throw запусков и восемь SDK-free core/tutorial проверок. Дополнительные mixed compatibility и options/help проверки проходят. Исключения/ошибки выделений проверены обычной сборкой; LeakSanitizer отключён. Есть seeded wrap/capacity/2^53 проверки без огромного PCM/длительного device run, allocation rollback, отсутствие аллокаций, точный converted PCM и 256 эпох на четырёх независимых OS-потоках. Настоящий SDL dummy worker проверяет host pause, root Stop TAIL drain, сохранённую source grid, BASE resume, GC/native JIT и подтверждённую отмену эпохи. CLI FWS/CWS проверяет PCM и origin-суммы в обоих VM-режимах. Десятый C89 --origins проверяет 17 кадров, BASE9/TAIL8 и пять retry независимым рациональным оракулом. Отделённый переименованный компонент конфигурируется с явным SDK; скопированный десятимодовый checker проходит на native-бинарнике, отдельной сборки не было. Origin-учёт не восстанавливает SWF/DAC timestamps и не выполняет автоматическую A/V/drift/seek коррекцию. Дочерние словари/таймлайны, полная codec/reference latency, другие backend/платформы/устройства и все девять стадий остаются открытыми. [Контракт](MIX_ORIGIN_CLOCK.ru.md).

Finite event-only playback v0.1025–v0.1037: additive finite pump and combined pending APIs bound fresh native event PCM while retaining ordinary and anonymous stop-release retries. Queued NoMultiple spans pending/FIFO until dequeue, and the original continuous pump remains unchanged. Desktop --finite-audio-tails enables finite event-only and root mixed tails; old --finite-mixed-tails stays mixed-only. The owner withholds production during callbacks and publishes completed frames before native rendering. Short queues resume below driver reserve; finite event voices/retries/FIFO participate in the existing bounded final completion loop, while host pause/STOP/navigation and defaults retain their policy. Expected finite end/idle is not counted as an underrun. Validation: 202 native regression/tutorial/CLI checks, 58 selected ASan/UBSan checks plus twelve explicit --no-throw runs and eight SDK-free core/tutorial checks pass. Additional options/help and mixed compatibility checks pass. Ordinary builds cover exceptions/allocation failures; LeakSanitizer is disabled. Evidence includes exact rational PCM, pending/release/NoMultiple controls, seeded clock bounds, zero allocations and 256 epochs on four independent OS workers. Real SDL dummy tests cover complete-frame holds, host pause, GC, root Stop, native JIT entries, exact drain and anonymous release. CLI FWS/CWS checks simultaneous opposite voices, full short/multi-quantum PCM longer than target FIFO, real native JIT and mute. The C89 queue --finite protocol and existing nine-mode PCM oracle pass. A renamed detached component configures with explicit SDK and both copied checkers pass against native binaries; no separate detached build. Sound class API, child dictionaries/timelines, reference codec latency/seek, physical DAC/A-V/drift, other backend/platform/device acceptance and all nine stages remain open. [Contract](EVENT_TAILS.md).

Конечный event-only вывод v0.1025–v0.1037: новые finite pump/pending API ограничивают свежий PCM, сохраняя ordinary и anonymous stop-release retry. Queued NoMultiple действует до dequeue pending/FIFO; прежний непрерывный pump сохранён. --finite-audio-tails включает конечные event-only/root mixed хвосты, старый --finite-mixed-tails остаётся mixed-only. Владелец удерживает новые блоки во время callbacks и публикует полный кадр перед render. Короткий FIFO возобновляется ниже driver reserve; event voices/retry/FIFO учитываются ограниченным completion loop с прежними host pause/STOP/navigation/default правилами. Ожидаемый finite end/idle не считается underrun. Прошли 202 native regression/tutorial/CLI проверки, 58 выбранных ASan/UBSan плюс двенадцать --no-throw запусков и восемь SDK-free core/tutorial проверок; дополнительные options/help и mixed compatibility проверки проходят. Исключения/ошибки выделений проверены обычной сборкой; LeakSanitizer отключён. Есть точный рациональный PCM, pending/release/NoMultiple, граничные часы, отсутствие аллокаций и 256 эпох на четырёх независимых OS-потоках. SDL dummy проверяет публикацию кадра, host pause, GC/root Stop/native JIT, точный drain и anonymous release. CLI FWS/CWS проверяет одновременные противоположные голоса, полный короткий/многоблочный PCM длиннее FIFO target, настоящий native JIT и mute. C89 --finite протокол очереди и девятирежимный PCM-оракул проходят. Переименованный отделённый компонент конфигурируется с явным SDK, оба скопированных checker проходят на native-бинарниках; отдельной сборки не было. Sound class API, дочерние словари/таймлайны, reference codec latency/seek, физические DAC/A-V/drift, другие backend/платформы/устройства и все девять стадий остаются открытыми. [Контракт](EVENT_TAILS.ru.md).

Finite mixed tails v0.1012–v0.1024: a bounded live-grid mixer horizon includes fractional lookahead, remaining repeats and the shorter source/release interval. New finite queue and paired stream APIs trim only fresh event-only block padding; all existing retries remain indivisible, including padded retries created by older APIs. Desktop --finite-mixed-tails selects immutable startup policy before worker publication; default, event-only and stream-only paths retain their prior behavior. Root Stop/gates, host pause, StopSounds/seek and queued identities preserve ownership. Validation passes 191 native regression/tutorial/CLI checks, 51 selected ASan/UBSan checks plus eleven explicit --no-throw runs, ten SDK-free core/tutorial checks and two additional options/help checks. Four existing white-box queue limits were rebuilt and rerun; no huge source/device run is inferred from seeded arithmetic tests. Ordinary builds cover exceptions/allocation failures; LeakSanitizer is disabled. Native evidence includes an independent conversion/duration/PCM matrix, strict/converted release endpoints, zero-allocation final retry/cancel and 256 epochs on four independent OS workers. Real C89 worker tests assert interpreter/native JIT entries and GC; FWS/CWS Stop/gate CLI checks exact 9/14-frame WAV and mute on SDL dummy. The ninth C89 export mode checks 4,4,4,2-frame tails with an independent rational PCM oracle. A renamed detached component configures with an explicit SDK and its copied nine-mode checker passes against the native executable; no separate detached build. Child dictionaries/timelines, full codec/reference latency/seek, physical DAC/A-V/drift, other backend/platform/device acceptance and all nine stages remain open. [Contract](FINITE_TAILS.md).

Конечные mixed-хвосты v0.1012–v0.1024: ограниченный остаток на живой сетке микшера учитывает дробный lookahead, повторы и меньшую source/release-длительность. Новые finite queue/paired API убирают только свежий event-only padding; существующие retry всех режимов остаются неделимыми. Desktop --finite-mixed-tails задаёт неизменную политику до запуска worker; default, event-only и stream-only пути сохраняют прежнее поведение. Root Stop/gates, host pause, StopSounds/seek и queued ID сохраняют владение. Прошли 191 native regression/tutorial/CLI проверка, 51 выбранная ASan/UBSan плюс одиннадцать --no-throw запусков, десять SDK-free core/tutorial и две дополнительные options/help проверки. Четыре старых white-box queue limits пересобраны и повторно проверены; граничные метаданные не означают огромный source/device run. Исключения/ошибки выделений проверены обычной сборкой; LeakSanitizer отключён. Есть независимая conversion/duration/PCM-матрица, strict/converted release, отсутствие аллокаций final retry/cancel и 256 эпох на четырёх независимых OS-потоках. C89 worker подтверждает interpreter/native JIT entries и GC; CLI FWS/CWS Stop/gate даёт точные 9/14-frame WAV и mute на SDL dummy. Девятый C89-режим проверяет хвосты 4,4,4,2 независимым рациональным PCM-оракулом. Отделённый переименованный компонент конфигурируется с явным SDK, скопированный девятирежимный checker проходит на native-бинарнике; отдельной сборки не было. Дочерние словари/таймлайны, полная codec/reference latency/seek, физические DAC/A-V/drift, другие backend/платформы/устройства и все девять стадий остаются открытыми. [Контракт](FINITE_TAILS.ru.md).

Adaptive event tails v0.999–v0.1011: the additive pump_tail_up_to fills fresh event-only blocks into partial FIFO headroom while preserving indivisible short retries. Paired EOF/gate and desktop root composition use it; the exact-size API and BASE retry ownership remain unchanged. Stream counters now carry the actual successful admission observation without a fallible post-write poll. Tests cover one-frame dequeue, changed retry caps, controls/errors/reentry, seeded exact clock limits, zero allocation after preparation, 256 epochs on four independent OS workers and real root Stop/Play/GC with interpreter/native JIT entries. Four existing desktop PCM oracles were updated for changed final padding and segment offsets, with exact sample checks. Final validation: 180 native regression/tutorial/CLI checks, 43 selected ASan/UBSan checks plus ten explicit --no-throw runs, and eight SDK-free core/tutorial checks pass. Ordinary builds cover exceptions/allocation faults; LeakSanitizer is disabled. The C89 exporter has eight modes with an independent rational PCM oracle. A renamed detached component configures with an explicit SDL SDK; its copied checker passes against the native executable, without a separate detached build. SDL is dummy-only. Child dictionaries/timelines, full codec/reference latency, sample-clock A/V/drift/seek, device/platform acceptance and all nine stages remain open. [Contract](ADAPTIVE_TAILS.md).

Адаптивные event-хвосты v0.999–v0.1011: новый pump_tail_up_to заполняет свободный остаток FIFO, сохраняя неделимость короткого retry. Его используют парные EOF/gate операции и desktop root composition; API точного размера и владение BASE не изменены. Stream-часы получают фактическое наблюдение допуска принятого блока без ошибочного callback после write. Проверены однокадровое потребление, смена retry cap, controls/errors/reentry, точные предельные часы, отсутствие аллокаций после подготовки, 256 эпох на четырёх независимых OS-потоках и root Stop/Play/GC с interpreter/native JIT entries. В четырёх старых desktop PCM-оракулах обновлены точный последний padding и смещения сегментов. Итог: 180 native regression/tutorial/CLI проверок, 43 выбранных ASan/UBSan плюс десять --no-throw запусков и восемь SDK-free core/tutorial проверок проходят. Исключения/ошибки выделений проверены обычной сборкой; LeakSanitizer отключён. C89-пример имеет восемь режимов с независимым рациональным PCM-оракулом. Отделённый переименованный компонент сконфигурирован с явным SDL SDK; скопированный checker прошёл на native-бинарнике, отдельной сборки не было. SDL только dummy. Дочерние словари/таймлайны, полная codec/reference latency, sample-clock A/V/drift/seek, устройства/платформы и все девять этапов остаются открытыми. [Контракт](ADAPTIVE_TAILS.ru.md).

Mixed event gates v0.987–v0.998: paired pump_mix_until advances voices at future stream gates and authored root Stop while preserving source phase, exact BASE/TAIL retry ordering and both clocks. Completed-frame publication still freezes production during callbacks; host pause holds the complete queue. A held BASE cannot be replaced and needs resume or acknowledged cancellation; accepted mixed lead is not selectively recalled. Validation passes 172 native regression/tutorial/CLI tests, 37 selected ASan/UBSan cases plus nine explicit --no-throw runs, and eight SDK-free core/tutorial checks. Ordinary builds cover allocation/exception paths; LeakSanitizer is disabled. Native tests include seeded 2^53 bounds, zero-allocation scheduling and 256 epochs on four independent OS workers; not unsynchronized shared-owner or long-duration device acceptance. Real root actions/native JIT/GC, a real SDL stopped-root producer, exact FWS/CWS CLI WAV/mute and the seven-mode C89 rational PCM oracle pass. A renamed detached component configures with an explicit SDK and its copied seven-mode checker passes against the native executable; no separate detached build. SDL is dummy-only. Child streams/dictionaries, full codec/reference latency, sample-clock A/V/drift/seek, all backend/platform/device acceptance and all nine stages remain open. [Contract](MIXED_GATES.md).

Mixed event gates v0.987–v0.998: paired pump_mix_until продвигает события при future stream gates и authored root Stop, сохраняя source phase, точный порядок BASE/TAIL retry и оба счётчика. Публикация завершённого кадра удерживает producer во время callbacks; host pause держит всю очередь. Удержанный BASE не подменяется: нужны resume или подтверждённая отмена; принятый mixed lead не удаляется выборочно. Прошли 172 native проверки с примерами/CLI, 37 выбранных ASan/UBSan и девять --no-throw запусков, восемь SDK-free проверок ядра/примера. Allocation/exception paths — обычная сборка; LeakSanitizer отключён. Native-тесты включают seeded предел 2^53, отсутствие выделений и 256 циклов на четырёх независимых OS-потоках; shared-owner без синхронизации и длительный device run не заявлены. Прошли root actions/native JIT/GC, настоящий SDL worker остановленного корня, точный FWS/CWS CLI WAV/mute и seven-mode C89 PCM oracle. Отделённый переименованный компонент сконфигурирован с явным SDK, его скопированный checker прошёл на native-бинарнике; отдельной сборки не было. SDL — dummy-only. Дочерние stream/словари, полная codec/reference latency, sample-clock A/V/drift/seek, все backend/platform/device acceptance и девять стадий остаются открытыми. [Контракт](MIXED_GATES.ru.md).

Desktop root composition v0.975–v0.986: supported root streams and StartSound events share a budgeted tracked mixer queue, single saturation, NoMultiple/stop routing, staged StopSounds/seek and final EOF tails with coherent stream/shared clocks. Frame permission is withheld until all owner callbacks complete, including after EOF. Validation totals 163 distinct native regression/tutorial/CLI tests (the existing ADPCM early-stop oracle was corrected to compare the continuous same-header prefix and rerun); 31 selected ASan/UBSan cases plus eight explicit --no-throw runs pass. One sanitizer executable initially lacked execute permission and passed after permission repair. Three additional SDK-free core/tutorial checks pass. FWS/CWS mixed CLI in both VM modes matches 1033 exact stereo frames including padding; root action tests assert actual native JIT entries and GC safe points. The SDL SDK is static dummy-only: no physical-device/window acceptance. LeakSanitizer is disabled; ordinary builds cover exceptions/allocation faults. A renamed detached component configures with an explicit SDL SDK and its copied six-mode PCM checker passes against the native executable; not separately built. Independent events through stream gaps/authored pause, child dictionaries/timelines, reference codec/seek/A-V policy and all nine roadmap stages remain open. [Contract](DESKTOP_MIX.md).

Desktop root-композиция v0.975–v0.986: root stream и StartSound используют bounded tracked-очередь, одно насыщение, NoMultiple/stop, staged StopSounds/seek и финальные EOF-хвосты с согласованными счётчиками. Worker получает кадр после всех owner callbacks, в том числе после EOF. Всего прошли 163 разные native проверки с примерами/CLI (старый ADPCM early-stop oracle исправлен на непрерывный same-header префикс и повторно проверен); 31 выбранный ASan/UBSan и восемь --no-throw запусков. Один sanitizer-бинарник сначала не имел execute permission и прошёл после исправления прав. Дополнительно прошли три SDK-free проверки ядра/примера. FWS/CWS mixed CLI в обоих VM-режимах совпал с 1033 точными stereo-кадрами с padding; root-action тесты проверяют native JIT entries и GC safe points. SDL SDK статический dummy-only, приёмка физического окна/устройства не заявлена. LeakSanitizer отключён; исключения/allocation-faults — обычная сборка. Переименованный отделённый компонент сконфигурирован с явным SDL SDK, скопированный six-mode PCM-checker прошёл на native-бинарнике; отдельной сборки не было. Независимые события в stream gaps/авторской pause, дочерние словари/таймлайны, reference codec/seek/A-V и все девять стадий остаются открытыми. [Контракт](DESKTOP_MIX.ru.md).

Global event control v0.963–v0.974: tracked stop_all immediately retires every event/release voice and cancels ID deadlines while preserving pending and accepted PCM, base cursors and shared clock. A checked mode-aware predictor reports exact adapter allocation requests before acquisition. Tests cover BASE/TAIL retry, NoMultiple restart, distinct converted IDs, release retirement, zero-allocation paths, four independent workers and actual root StopSounds/GC/JIT binding. 134 native regression/tutorial checks pass; ASan/UBSan passes 43 selected checks plus seven explicit --no-throw runs. A separate native JIT profile asserts interpreter/native entries for the root StopSounds test. Ordinary builds cover allocation failures and exceptions; LeakSanitizer is disabled. A renamed detached component configures and its copied PCM checker passes against the native executable; no separate detached build. Production desktop mixing, child dictionary/timeline routing, automatic A/V/seek, real devices/platforms and all nine stages remain open. [Contract](MIX_QUEUE_IDENTITIES.md).

Общее управление событиями v0.963–v0.974: tracked stop_all немедленно удаляет все event/release-голоса и ID-сроки, сохраняя pending/FIFO PCM, base-курсор и общий счётчик. Добавлен точный расчёт памяти для выбранного режима до создания адаптера. Проверены BASE/TAIL retry, новый NoMultiple, разные конвертированные ID, release, отсутствие выделений, четыре независимых OS-потока и настоящий root StopSounds/GC/JIT binding. Прошли 134 native проверки с примером, 43 выбранных ASan/UBSan и семь --no-throw запусков. Отдельный native JIT-профиль проверяет interpreter/native entries root StopSounds. Исключения и allocation-failures проверены обычной сборкой; LeakSanitizer отключён. Отделённый переименованный компонент сконфигурирован, скопированный PCM-checker прошёл на native-бинарнике; отдельной сборки не было. Desktop mixing, дочерние словари/таймлайны, автоматические A/V/seek, реальные устройства/платформы и все девять стадий остаются открытыми. [Контракт](MIX_QUEUE_IDENTITIES.ru.md).

Queued composition identities v0.951–v0.962: budgeted optional per-ID dequeue deadlines keep SyncNoMultiple active through pending and accepted FIFO audio after mixer retirement. Prepared admission, observation, stop and acknowledged clear preserve retry ownership and cancellation rules. Tracking covers one root dictionary namespace; child dictionaries are not remapped. Validation: 125 native regression/tutorial checks, 34 selected ASan/UBSan checks plus seven explicit --no-throw runs, and an interpreter/native-JIT root callback test with GC and native entries asserted. Ordinary builds cover exceptions and allocation failures; LeakSanitizer is disabled. A renamed detached component configures; its copied PCM checker passes against the native executable, without a separate detached build. Production desktop stream/event integration, child timelines, automatic A/V/seek policy, real devices/platforms and all nine roadmap stages remain open. [Details](MIX_QUEUE_IDENTITIES.md).

Идентификаторы смешанной очереди v0.951–v0.962: optional-таблица с точным бюджетом сохраняет SyncNoMultiple для pending/FIFO-звука после удаления голоса из микшера. Проверены prepared admission, наблюдение, stop, подтверждённый clear и владение retry. Область — один root-словарь; дочерние словари не перенумеровываются. Прошли 125 native проверок с примером, 34 выбранных ASan/UBSan и семь --no-throw запусков; root-callback тест выполнен интерпретатором и native JIT с GC и проверкой native entries. Исключения и сбои выделений проверены обычной сборкой; LeakSanitizer отключён. Переименованный отделённый компонент сконфигурирован, его скопированный PCM-checker прошёл на native-бинарнике; отдельной сборки не было. Desktop-интеграция stream/event, дочерние таймлайны, автоматические A/V/seek, устройства/платформы и все девять стадий остаются открытыми. [Подробнее](MIX_QUEUE_IDENTITIES.ru.md).

Shared composition clock v0.939–v0.950: opt-in exact accepted/dequeued frame epochs cover base and tail writes, with explicit empty-FIFO begin, drained end, retained retry counting and acknowledged-clear reset. Queue growth/regression/overflow, callback failure/reentry, allocation-free operation, four independent OS workers, real converted stream handoff and staged segmented binding are covered. 113 native NO_MEDIA/NO_FONTS regression/tutorial checks pass; ASan/UBSan passes 25 selected checks plus five explicit --no-throw runs. A separate native JIT profile executes actual root timeline/GC/seek in interpreter and JIT with native entries asserted. Ordinary builds cover exceptions/allocation sweeps; LeakSanitizer is disabled. A renamed detached component configures and its copied PCM checker passes against the native executable; no separate detached build. [EN](MIX_QUEUE_CLOCK.md) / [RU](MIX_QUEUE_CLOCK.ru.md). No DAC timestamp, automatic frontend A/V/seek policy or child scheduling is implied. Real devices/platforms and all nine stages remain open.

Общий счётчик смешивания v0.939–v0.950: точный opt-in accepted/dequeued отсчёт base и tail, явные begin/end, retry и сброс после успешной clear. Проверены ошибки очереди/callbacks, предел точности, отсутствие выделений, четыре OS-потока, настоящий stream EOF и staged binding. Прошли 113 native NO_MEDIA/NO_FONTS проверок с примером, 25 выбранных ASan/UBSan и пять --no-throw запусков. Отдельный native JIT-профиль выполнил root timeline/GC/seek интерпретатором и JIT с проверкой native entries. LeakSanitizer отключён; исключения/fault-sweep — обычная сборка. Отделённый компонент только сконфигурирован, скопированный checker прошёл на native-бинарнике. DAC timestamp, автоматические frontend A/V/seek и дочерние клипы не заявлены. Устройства/платформы и все девять стадий открыты.


Native composition tails v0.927–v0.938: explicit zero-base tail pumping after base-producer quiescence, independent BASE/TAIL retry ownership, exact requested-byte observations and preallocation ceilings. Actual stream EOF/gate handoff, converted PCM, stop/clear/DECLICK, callback errors/reentry, allocation failures and four independent OS workers are tested. 103 native NO_MEDIA/NO_FONTS regression/tutorial checks pass; ASan/UBSan passes 19 selected checks plus three explicit --no-throw queue/control/stream runs. Ordinary builds cover exceptions and allocation sweeps; LeakSanitizer is disabled because /proc is unavailable. A renamed detached component configures and its copied PCM checker passes against the native executable; it was not separately built. [EN](AUDIO_MIX_TAILS.md) / [RU](AUDIO_MIX_TAILS.ru.md). Production desktop stream/event integration, child timelines, A/V/seek policy, real devices/platforms and all nine stages remain open.

Native-хвосты смешивания v0.927–v0.938: tail-pump после остановки base-producer, отдельное BASE/TAIL retry, точный учёт запрошенной памяти и предел до выделений. Проверены настоящий stream EOF/gate, PCM-конверсия, stop/clear/DECLICK, callbacks, выделения и четыре независимых OS-потока. Прошли 103 native NO_MEDIA/NO_FONTS проверки с примером; ASan/UBSan — 19 выбранных и три явных --no-throw запуска. Исключения и fault-sweep проверены обычной сборкой; LeakSanitizer отключён. Отделённый компонент только сконфигурирован, скопированный PCM-checker прошёл на native-бинарнике. Desktop-интеграция, дочерние таймлайны, A/V/seek, устройства/платформы и все девять стадий остаются открытыми.


Default tabs v0.915–v0.926: declared OpenType average-width access, an arithmetic periodic C89 layout API, and font-derived TextField/TextFormat defaults now support real U+0009 without a custom table. Selected-face/size metrics, wrapping, signed indentation/tracking, independent current/future graph/channel transfer, GC ownership and allocation rollback are covered. 145 native/tutorial, 50 targeted ASan/UBSan and 21 NO_FONTS checks pass; four new allocation-failure sweeps use the ordinary build. LeakSanitizer is disabled because /proc is unavailable. A renamed detached component configures and both copied tutorial checkers pass against the native executables; it was not separately built. [EN](TEXT_DEFAULT_TABS.md) / [RU](TEXT_DEFAULT_TABS.ru.md). Missing/nonpositive average metrics, bidi/justify tabs, original Flash comparison, devices/platforms and all nine stages remain open.

Стандартная табуляция v0.915–v0.926: метрика OS/2 выбранного face, повторяющиеся native-позиции и default для TextField/TextFormat. Проверены размер/шрифт, переносы, indent/spacing, независимая передача, GC и откат выделений. Прошли 145 native/tutorial, 50 ASan/UBSan и 21 NO_FONTS; четыре новых fault-sweep выполнены обычной сборкой. LeakSanitizer отключён; отделённый компонент только сконфигурирован, его скопированные checkers проверены на native-исполняемых файлах. Эталон Flash, bidi/justify, устройства/платформы и все девять стадий остаются открытыми.


Custom tab stops v0.903–v0.914: an explicit C89 table API and copied TextFormat.tabStops Arrays now provide real tab advances, empty outlines, wrapping, indentation/tracking and independent current/future graph transfer. 132 native/tutorial, 39 targeted ASan/UBSan and 17 NO_FONTS checks pass; seven new allocation-failure sweeps use the ordinary build. LeakSanitizer is disabled. [EN](TEXT_TABS.md) / [RU](TEXT_TABS.ru.md). Default/repeating tabs, full bidi/justify and Flash reference semantics, devices/platforms and all nine stages remain open.

First-line paragraph indentation v0.893–v0.902: a C89 signed-indent layout API and bounded TextFormat.indent now distinguish first lines from continuations, preserve intrinsic metrics/owned paths and current/future transfer, and gate hanging values to SWF8 with sufficient left inset. 118 native/tutorial, 27 targeted ASan/UBSan and 15 NO_FONTS checks pass; seven new allocation-failure sweeps run in the ordinary build. LeakSanitizer is disabled. [EN](TEXT_INDENT.md) / [RU](TEXT_INDENT.ru.md). Full bidi/styled paragraph semantics, original Flash comparisons, devices/platforms and all nine stages remain open.

Paragraph insets v0.885–v0.892: bounded leftMargin/rightMargin/blockIndent now affect wrapping, alignment, owned glyph/underline paths, automatic geometry and independent current/future graph transfer. 106 native/tutorial, 17 targeted ASan/UBSan and 13 NO_FONTS checks pass; six new allocation-failure sweeps run in the ordinary build. LeakSanitizer is disabled. [EN](TEXT_INSETS.md) / [RU](TEXT_INSETS.ru.md). First-line indent, full Flash text semantics, original Player comparisons, physical devices/platforms and all nine stages remain open.

Bounded paragraph justification v0.877–v0.884 adds native LTR internal-space expansion and SWF8 TextFormat admission, preserving current/future styles, packed-state transfer, GC ownership, tracking and real-face underline. The regression run passes 96 native/tutorial tests, nine targeted ASan/UBSan tests and 12 NO_FONTS tests. Seven new allocation-failure sweeps run only in the ordinary build. LeakSanitizer is disabled because this environment cannot inspect /proc; no leak-check claim is made. A renamed detached component configures and its copied tutorial checker passes against the native executable; it was not separately built. [EN](TEXT_JUSTIFY.md) / [RU](TEXT_JUSTIFY.ru.md). Full Unicode/bidi justification, original Flash reference acceptance, real devices/platforms and all nine roadmap stages remain open.

Real embedded font variants v0.869–v0.876: explicit regular/bold/italic/combined
family slots, Boolean TextFormat selection, source-specific metrics/contours,
wrapping, snapshots and current/future graph transfer. 85 native/tutorial, seven
ASan/UBSan success/validation and ten NO_FONTS checks pass; eight new C++ allocation
sweeps and exceptional graph-conflict rollback run in the ordinary build.
Exception-unwind sanitizer and leak-check limits are documented. Full SWF fonts,
Flash reference conformance and physical-device/platform acceptance remain open.
[EN](TEXT_FONT_VARIANTS.md) / [RU](TEXT_FONT_VARIANTS.ru.md).

Optional-ligature tracking v0.861–v0.868: per-call OpenType liga/clig suppression,
independent kerning and preserved required rlig, consistent trial/final layout,
TextField wrapping/auto-size/transfer and actual AVM1 JIT. 75 native/tutorial,
seven full-core ASan/UBSan and nine NO_FONTS checks pass; four new C++ allocation
sweeps run in the ordinary build. Complex clusters, Flash reference conformance
and physical platform/device acceptance remain open.
[EN](TEXT_LIGATURE_TRACKING.md) / [RU](TEXT_LIGATURE_TRACKING.ru.md).

Native TextField anchors v0.853–v0.860: bounded signed _x/_y, left/center/right
fitting, transactional geometry, versioned graph flags, retired-accessor recovery,
AVM1 native JIT and independent OS workers. 66 native/tutorial, seven ASan/UBSan
and seven NO_FONTS checks pass; 18 allocation-failure sweeps use the ordinary
build. Full Flash display/reference and physical platform/device acceptance remain
open. [EN](TEXT_AUTOSIZE.md) / [RU](TEXT_AUTOSIZE.ru.md).

Queued event identities v0.793–v0.802: exact fresh-grid duration, optional native deadline/storage diagnostics, tracked bounded adoption and clear/stop controls. Desktop SyncNoMultiple includes pending/queued PCM after software voice retirement. 89 native/C89 and 15 SDL dummy checks pass; 15 full-core ASan/UBSan checks plus one no-new-allocation path; failure boundaries use scoped UBSan. Root stream/event integration, children, reference A/V/seek and physical/platform acceptance remain open. [EN](QUEUED_SOUND_IDS.md) / [RU](QUEUED_SOUND_IDS.ru.md).

Native event ownership v0.783–v0.792: bounded preparation/clone/mixer construction and adoption; repeat-aware native positioning, exact storage, owner decode outside worker mutex. 79 native/C89, 14 SDL dummy-player and 11 full-core ASan/UBSan success-path checks pass; 12 isolated failure allowances pass scoped UBSan. Root stream/event integration, children, reference timing and device/platform acceptance remain open. [EN](NATIVE_VOICES.md) / [RU](NATIVE_VOICES.ru.md).

Native prepared voice controls v0.782: transfer ownership at the current cursor and stop sound IDs without a live VM or new allocation. Strict C89 MP3 export adopts its mixer after source teardown. Seven-commit MP3 series: 70 native/tutorial and seven SDL dummy-player checks pass. Full reference timing, mixed root playback and physical/platform acceptance remain open. [EN](MP3_AUDIO.md) / [RU](MP3_AUDIO.ru.md).

Root MP3 player v0.780: bounded native preparation, retained decoder history and one initial latency trim; actual SDL accepted PCM within three S16 units of independent FFmpeg/rational output, FWS/CWS and interpreter/JIT. MP3 worker stop/play/GC/seek/cancellation checks pass; dummy drivers are not physical/foreign acceptance. [EN](MP3_AUDIO.md) / [RU](MP3_AUDIO.ru.md).

DefineSound MP3 v0.777: effective MPEG geometry, nonnegative initial latency, allocation-free full validation and selected PCM reads; SWF4–8 golden/edge checks. Negative latency/free-format, stream/player and full reference timing remain open. [EN](MP3_AUDIO.md) / [RU](MP3_AUDIO.ru.md).

MP3 decoder foundation v0.776: pinned scalar Layer III, MPEG-1/2/2.5 analytical golden samples and framing checks; public resource/player integration remains open. [EN](MP3_AUDIO.md) / [RU](MP3_AUDIO.ru.md).

Counted ADPCM tutorial v0.775: actual strict-C89 partial-block export with two independent native ownership modes after VM teardown; eight hand-calculated samples, empty block, CLI/file checks. [Example RU/EN](../examples/multimedia/swf_stream_adpcm/README.md). No device/timeline acceptance implied.

ADPCM ranges v0.774: allocation-free explicit-count extraction from live root blocks and encoded native snapshots, full-block validation before output; native/C89/allocation and independent FFmpeg range checks. [EN](STREAM_ADPCM_COUNTED.md#allocation-free-ranges-v0774) / [RU](STREAM_ADPCM_COUNTED.ru.md#диапазоны-без-выделения-памяти-v0774). No automatic desktop partial-stream scheduling.

Counted partial ADPCM v0.773: explicit host lengths, exact bit/padding validation, bounded independent PCM ownership; native sample/ownership matrix and independent FFmpeg FWS/CWS checks. Automatic partial desktop decoding remains open. [EN](STREAM_ADPCM_COUNTED.md) / [RU](STREAM_ADPCM_COUNTED.ru.md).

Root PCM header sequences v0.761: bounded 64-header preparation, one exclusive SDL queue, source format/rate/channel changes, empty headers, cross-header seeks and loop re-prime. Independent FWS/CWS sample oracle and actual worker/GC/control tests. [EN](PLAYER_PCM_STREAMS.md) / [RU](PLAYER_PCM_STREAMS.ru.md). Reference Flash seek/drift and physical/foreign acceptance remain open.

Root PCM player v0.758: one segment, exclusive SDL queue, native owner-frame authorization and joined teardown. FWS/CWS exact PCM oracle, stop/play/seek/GC/StopSounds worker checks. [EN](PLAYER_PCM_STREAMS.md) / [RU](PLAYER_PCM_STREAMS.ru.md). Dummy queue is not physical device or foreign platform acceptance.

Hybrid heartbeat v0.731: configurable independent timers, requested TCP checks, bounded advice, replay/epoch and compact hint codec. Policy tests do not claim network acceptance. [EN](HYBRID_HEARTBEAT.md) / [RU](HYBRID_HEARTBEAT.ru.md).

Resource debugger v0.730: actual AVM1 stops, copied frames, binary commands/events, controller arbitration and owner resume. Native/JIT and transport limits are explicit. [EN](RESOURCE_DEBUGGER.md) / [RU](RESOURCE_DEBUGGER.ru.md).

Resource observers v0.729: independent bounded queues, filtered discovery, revocation/disconnect; 9 focused native checks pass, with contract and three-reader ASan/UBSan checks. No network/mount or foreign native acceptance is claimed. [EN](RESOURCE_EVENTS.md) / [RU](RESOURCE_EVENTS.ru.md).

Ориентир: [ROADMAP.md](ROADMAP.md). Базовый реестр уточняется по мере сравнения
с нормативными SWF/AS API; это ещё не полный каталог совместимости.
Текущее резюме всех девяти стадий: [ROADMAP_STATUS.md](ROADMAP_STATUS.md).
Это навигация по доказательствам и открытым условиям, не полный новый аудит каждой функции.

Статусы: отсутствует / реализовано / проверено / завершено. «Проверено» относится
к перечисленным сценариям, а не ко всем возможным входам или платформам.

| Пункт | Статус | Подтверждение и оставшаяся работа |
| --- | --- | --- |
| 4/7: native stream/event composition | Проверено v0.771, bounded C API; desktop integration open | In-place wide accumulation of caller PCM and prepared event voices, explicit tails/retry ownership, detached C89 SWF export. [EN](STREAM_EVENT_MIX.md) / [RU](STREAM_EVENT_MIX.ru.md). |
| 9: explicit Windows x64 Zig/static SDL build | Проверено v0.770, Windows build/link only | Detached strict C89/C++98 fixture, complete minimal core with four console programs, full static SDL/AGG player with Winsock HTTP; PE32+ x64 and direct OS imports checked. Python inspector: valid fixture plus 11 rejection vectors. Windows execution/device acceptance remains open. [EN](CROSS_WINDOWS_ZIG.md) / [RU](CROSS_WINDOWS_ZIG.ru.md). |
| 4/7/9: native stream queue recovery | Проверено v0.769, bounded Linux/dummy | Worker observes empty unpaused FIFO only with accepted history and authorized work; acknowledged pause, bounded priming/resume, distinct initial/gated/EOF waits, error propagation and saturated stream counts. Deterministic production refill/trace, 113 native and 26 shared checks; edited-code ASan/UBSan. Full ARM64 player links; no foreign execution or DAC underrun-duration acceptance. [EN](PLAYER_STREAM_RECOVERY.md) / [RU](PLAYER_STREAM_RECOVERY.ru.md). |
| 3/4/7/8/9: native stream frame authorization | Проверено v0.755–0.756, bounded native/cross | Native next-frame/gated pumping holds future and pending data; actual MovieClip stop/play, source gaps and backward seek/clear with AVM1 interpreter/native JIT actions. C timeline export keeps exact PCM. No automatic desktop stream scheduling, DAC/A/V clock or device/reference acceptance. [EN](STREAM_PCM_OUTPUT.md) / [RU](STREAM_PCM_OUTPUT.ru.md). |
| 4/7/9: prepared stream FIFO output | Проверено v0.753–0.754, bounded native/cross | Caller-owned producer/retry PCM, atomic backend acceptance, backpressure, observed EOF vs drain, staged seek/clear and dequeue clocks. C native FIFO/file consumer emits exact converted bytes after VM teardown; no source timeline/device acceptance. [EN](STREAM_PCM_OUTPUT.md) / [RU](STREAM_PCM_OUTPUT.ru.md). |
| 4/7/9: explicit stream conversion | Проверено v0.751–0.752, bounded native/cross | Rational rate phase/overshoot across blocks, mono/stereo and deterministic interpolation/clamping; independent integer oracle, no-allocation teardown reads, four native workers, direct C 48000 Hz export. No anti-alias filtering, codec or desktop stream scheduling/device acceptance. [EN](STREAM_PCM_CONVERSION.md) / [RU](STREAM_PCM_CONVERSION.ru.md). |
| 4/7/9: prepared stream PCM cursor | Проверено v0.749–0.750, ограниченные native/cross | Frame/block-aware bounded reads, seek/empty/EOF, C89 ABI and no-allocation reads after source VM teardown; raw sample oracle and four real native worker cursors. Explicit C tutorial exports source S16; desktop stream scheduling/device playback remains unsupported. [EN](STREAM_PCM_READER.md) / [RU](STREAM_PCM_READER.ru.md). |
| 3/6/9: receive-window observations | Проверено v0.747–0.748, bounded native/cross | Fixed unique categories, deadline/repair history, checked receiver identity/profile and failure atomicity. 48000 independently modelled arrivals; actual UDP/TCP feedback drives real FILE/LIVE RGBA export. No production network listener/full platform acceptance. [EN](RECV_WINDOWS.md) / [RU](RECV_WINDOWS.ru.md). |
| 3/6/9: channel feedback and frame parts | Проверено v0.745–0.746, ограниченные native/cross сценарии | Allocation-free C89 policy, exact thresholds, hysteresis, pending ACK and compact tag-zero reports; 1200 independent model windows and real four-frame export with 1024→512→1024→4096 slots. Explicit host trace; no production quality sampler or foreign runtime acceptance. [EN](CHANNEL_ADAPTATION.md) / [RU](CHANNEL_ADAPTATION.ru.md). |
| 3/6/7/8/9: resource owner control | Проверено v0.726–0.728, ограниченные native/cross сценарии | Copied bounded requests, server-side grants, generation-safe FIFO/cancel/replies, direction-bound binary envelopes and player pause/resume/step/stop delivery. Real SWF interpreter/JIT pixels/navigation/active-load STOP; native capture tutorial. No mounted FS/general GUI conversion. [EN](RESOURCE_DISPATCH.md) / [RU](RESOURCE_DISPATCH.ru.md). |
| 6/9: binary S-record foundation | Проверено v0.722–0.725, ограниченные native/cross сценарии | Canonical sign/magnitude, provisional adaptive CRC, atomic directional tag-zero bindings, bounded fragmented input and binary/file tutorial. Independent Python big integers/zlib; provisional checksum profile. [EN](SRECORD.md) / [RU](SRECORD.ru.md). No filesystem/VM dispatcher acceptance. |
| 3/4/7/8/9: windowless player | Проверено v0.719–0.721, ограниченные Linux-сценарии | Timer-only raster adapter and additive C source runners; no SDL video/window creation, preserved host events and timer references. Real interpreter/JIT file/memory/HTTP frames, pause/step/navigation and joined observer-error cleanup; --offscreen all-pixel PPM tutorial. [EN](OFFSCREEN_PLAYER.md) / [RU](OFFSCREEN_PLAYER.ru.md); no foreign-device acceptance. |
| 3/4/7/8/9: native logical-frame observers | Проверено v0.716–0.718, ограниченные Linux-сценарии | C89 RGBA8 callback/checked native copies, paused REFRESH/TICK order, root/run counters, FILE/MEMORY/HTTP and joined callback-error cleanup tested with actual interpreter/JIT pixels. Independent all-pixel PPM tutorial oracle; not window chrome/GPU capture or windowless-widget/native foreign-device acceptance. [EN](FRAME_CAPTURE.md) / [RU](FRAME_CAPTURE.ru.md). |
| 3/5/7/8/9: native controller mailbox | Проверено v0.713–0.715, ограниченные Linux-сценарии | Bounded latest-intent C89 mailbox, copied scalar/source snapshots, sticky STOP and shutdown guard; four OS readers, allocation/mutex failure and real interpreter/JIT controller threads with startup/async/blocking cancellation checked. Annotated standalone tutorial; not a frozen VM/instruction queue or foreign-device acceptance. [EN](PLAYBACK_MAILBOX.md) / [RU](PLAYBACK_MAILBOX.ru.md). |
| 3/4/5/7/8/9: owner-thread player commands | Проверено v0.710–0.712, ограниченные Linux-сценарии | C89 pause/resume/coalesced step/terminal stop, live safe snapshots and FILE/MEMORY/HTTP origins; paused timers/redraw/completion, PCM initial suspension and joined cancellation tested in interpreter/JIT. Annotated standalone C/AS/SWF tutorial and cross-link checks; not instruction-debugger freezing or native foreign-platform acceptance. [EN](PLAYBACK_CONTROL.md) / [RU](PLAYBACK_CONTROL.ru.md). |
| 3/5/6/7/8/9: committed content metadata and queries | Проверено v0.707–0.709, ограниченные Linux-сценарии | C89 scalar snapshots, FWS/CWS encoded/canonical counts, image dimensions/source format; versioned byte/SWF-version methods, unchanged error outputs, atomic unload/import, duplicate/serialization/GC/OOM and actual HTTP/HTTPS/memory SWFs checked. No progressive or internal-symbol byte accounting. Full reference/platform acceptance remains open. [EN](MOVIECLIP_CONTENT_INFO.md) / [RU](MOVIECLIP_CONTENT_INFO.ru.md). |
| 3/5/6/7/8/9: named MovieClip dimensions and origin | Проверено v0.704–0.706, ограниченные Linux-сценарии | Named _width/_height share intrinsic geometry/resizing; readonly _url shares numeric index 15 and private source provenance. SWF5–8 interpreter/native-JIT counters, coercion/error/OOM, serialized copies/GC and real image HTTP/HTTPS redirects checked. Full original-player/platform acceptance remains open. [EN](MOVIECLIP_NAMED_PROPERTIES.md) / [RU](MOVIECLIP_NAMED_PROPERTIES.ru.md). |
| 3/4/5/7/9: standalone child images | Проверено v0.700–0.703, ограниченные Linux-сценарии | Atomic PNG/static full-canvas GIF89a/JPEG C API; local/HTTP/HTTPS waiting/async child delivery, own data/identity, GC/OOM rollback, unload/SWF reload, annotated C/AS/SWF tutorials. Native 40, shared TLS 15, shared curl 13 selected checks pass; audio-enabled ARM64/RISC-V64/Win64 cross-link only. Root images, loader lifecycle, animated GIF and full reference/platform acceptance remain open. [EN](IMAGE_LOADING.md) / [RU](IMAGE_LOADING.ru.md). |
| 3/5/9: bounded HTTP redirects | Проверено v0.687–0.690, Linux HTTP/TLS | Explicit policy, five GET redirect codes, final source URL, one chain deadline and bounded transitions. Native/curl TLS hops and interpreter/JIT/C/memory player origins checked. Foreign runtime acceptance remains open. [EN](HTTP_REDIRECTS.md) / [RU](HTTP_REDIRECTS.ru.md). |
| 3/5/7/9: host load monitoring | Проверено v0.685–0.686, Linux HTTP/HTTPS | Owner BEGIN/WAIT/terminal notices, startup/child stop, cooperative total deadlines, joined cleanup and C89/C++98 API. Host notices are not Flash loader events. [EN](LOAD_MONITOR.md) / [RU](LOAD_MONITOR.ru.md). |
| 3/5/7/9: asynchronous child/form loading | Проверено v0.683, Linux | Opt-in FIFO network jobs with pinned targets, continuing timeline/timers/input/GC and owner-safe completion; 91 selected tests with HTTP/HTTPS and negative controls. Full MovieClipLoader lifecycle, progressive decode, DNS interruption and foreign runtime acceptance remain open. [EN](BACKGROUND_TRANSFER.md) / [RU](BACKGROUND_TRANSFER.ru.md). |
| 3/5/7/9: controlled/background transfers | Проверено v0.680–0.682, Linux | Additive C jobs, bounded immutable byte publication, cancel/join, shutdown quota guard and opt-in UI event pumping. Timeline waits at resource safe point; full async semantics/DNS interruption/foreign execution remain open. [EN](BACKGROUND_TRANSFER.md) / [RU](BACKGROUND_TRANSFER.ru.md). |
| 3/5/9: verified native HTTPS | Проверено v0.678, Linux loopback | Optional OpenSSL TLS1.2/1.3, CA/DNS/IP/SNI verification, deadlines, authenticated EOF and HTTPS child/form origins in interpreter/JIT. Transport-only UBSan passes. Target TLS SDK/runtime acceptance remains open. [EN](SOCKET_TRANSPORT.md#verified-https-since-v0678) / [RU](SOCKET_TRANSPORT.ru.md#проверяемый-https-с-v0678). |
| 3/5/9: native socket HTTP | Проверено v0.677, Linux loopback | POSIX/Winsock GET, canonical movie bases, strict bounded framing and total native I/O deadline without libcurl. URI/raw TCP and interpreter/JIT loading tests; three cross-builds link, foreign programs not run. DNS remains synchronous; TLS/async and full Flash networking remain open. [EN](SOCKET_TRANSPORT.md) / [RU](SOCKET_TRANSPORT.ru.md). |
| 3/5/7/9: embedded/network child loading | Проверено в v0.673–676 | Exact FWS/CWS buffers, optional HTTP GET, child identity/placement, form decode/onData, per-source bases and pinned deferred FIFO. PLAYER_SOURCES.md / .ru.md; POST, progressive loading, child streams and complete historical compatibility remain open. |
| 3/4/6/7/8/9: canonical root sound frames | Проверено v0.640 в ограниченных Linux tests | One bounded canonical index validates exact frame membership/completeness before callbacks, including removed lists/records. Action replacement retains sound metadata and prepares reentry publication before OOM. [EN](SOUND_SNAPSHOT.md#canonical-frame-binding-v0640) / [RU](SOUND_SNAPSHOT.ru.md#канонический-кадр-v0640). Full scheduling, codec/device/reference/platform acceptance remain open. |
| 3/4/6/7/8/9: sound metadata work | Проверено v0.639 в ограниченных Linux tests | Six allocation-free queries share root/header/envelope work; SWF1–8 boundaries, unchanged outputs and six OS-worker stops. [EN](SOUND_SNAPSHOT.md#metadata-work-v0639) / [RU](SOUND_SNAPSHOT.ru.md#бюджет-метаданных-v0639). Complete decode/output work, canonical frame binding and platform/reference acceptance remain open. |
| 3/4/6/7/8/9: root sound delivery work | Проверено v0.638 в ограниченных Linux tests | Shared source-byte/capture/callback work and two real worker stops. [EN](SOUND_SNAPSHOT.md#delivery-work-v0638) / [RU](SOUND_SNAPSHOT.ru.md#бюджет-доставки-v0638). No real-time callback preemption, metadata-scan budget or canonical frame binding claim. |
| 3/4/6/7/8/9: sound ordinal snapshots | Проверено v0.637 в ограниченных Linux tests | Dense ordered bounded scalar capture and complete local preflight before host effects. [EN](SOUND_SNAPSHOT.md) / [RU](SOUND_SNAPSHOT.ru.md). Canonical frame membership, complete budgets, device/reference/platform acceptance remain open. |
| 3/6/7/8/9: scene graph and legacy migration | Проверено v0.636 в ограниченных Linux tests | Owner checks before migration, bounded/precharged legacy work, whole-local-child topology preflight, serialized/queued scene retry after source destruction. [EN](SCENE_CONTROLS.md#graph-validation-and-legacy-depths-v0636) / [RU](SCENE_CONTROLS.ru.md#граф-сцены-и-старые-глубины-v0636). Original-Player lifecycle/order and foreign/device acceptance remain open. |
| 3/6/7/8/9: scene traversal work | Проверено v0.635 в ограниченных Linux tests | Shared control/seek/gap/child work, nested budgets and two OS-worker stops. [EN](SCENE_CONTROLS.md#scene-work-v0635) / [RU](SCENE_CONTROLS.ru.md#бюджет-сцены-v0635). Logical units are not real-time preemption or complete placement/resource accounting. |
| 3/6/7/8/9: captured scene controls | Проверено v0.634 в ограниченных Linux tests | Bounded ordinal scalar snapshots before constructors; mutation/OOM/owner cases. [EN](SCENE_CONTROLS.md) / [RU](SCENE_CONTROLS.ru.md). Shared-resource mutation and full lifecycle/reference/platform acceptance remain open. |
| 3/6/7/8/9: timeline depth snapshots | Реализовано v0.629; проверки в ROADMAP_STATUS.md | Actual ascending child-depth tick order, immutable local receiver identity, owner/alias/bound checks, effective removed-ancestor skip and shared budgeted heap sort. [EN](TIMELINE_DEPTH_ORDER.md) / [RU](TIMELINE_DEPTH_ORDER.ru.md). Whole-tree lifecycle, original Player and physical/foreign-platform acceptance remain open. |
| 3/5/6/7/8/9: retained KeyPress input | Реализовано v0.628; проверки в ROADMAP_STATUS.md | Pure copied-key mapping, exact selected tree delivery, source gates, shared work/GC/OOM/stop and SDL snapshot/order/reset behavior. [EN](CLIP_KEYPRESS.md) / [RU](CLIP_KEYPRESS.ru.md). DefineButton conditions, target/lifecycle/IME/reference/device acceptance remain open. |
| 3/5/6/7/8/9: MovieClip input methods | Реализовано v0.627; проверки в ROADMAP_STATUS.md | Separate combined record/method API, source gates, live optional lookup, repeated ancestry check, shared work/GC/OOM/stop and actual SDL/player coverage. [EN](CLIP_INPUT_METHODS.md) / [RU](CLIP_INPUT_METHODS.ru.md). Targeted/lifecycle/reference/device acceptance remains open. |
| 3/5/6/7/8/9: retained scene input | Реализовано v0.626; проверки в ROADMAP_STATUS.md | Prepared depth-ordered global input broadcasts, ancestry/removal checks, shared work/stop, OOM/reentry and actual SDL FIFO/player coverage. [EN](CLIP_INPUT.md) / [RU](CLIP_INPUT.ru.md). Targeted transitions, KeyPress, lifecycle scheduling and physical/foreign-device acceptance remain open. |
| 3/5/6/7/8/9: retained ClipActions | Реализовано v0.625; проверки в ROADMAP_STATUS.md | Strict SWF5–8 decoding, retained placement graphs, explicit selected events, automatic tick EnterFrame, prepared code/selector snapshots, work/stop/OOM, duplicate and transfer. [EN](CLIP_ACTIONS.md) / [RU](CLIP_ACTIONS.ru.md). Automatic input/lifecycle scheduling, exact Player ordering, clipDepth and foreign-device acceptance remain open. |
| 3/5/6/7/8: MovieClip ticks | Реализовано v0.624; проверки в ROADMAP_STATUS.md | Shared tick/descendant/frame work, cooperative worker stop, committed failures and optional-handler owner metadata. [EN](MOVIECLIP_TICKS.md) / [RU](MOVIECLIP_TICKS.ru.md). Full scene/event ordering, hard real-time bounds and foreign-device acceptance remain open. |
| 3/4/5/6/7/8/9: updateAfterEvent | Реализовано v0.623; проверки в ROADMAP_STATUS.md | Eligible callback scopes, coalesced host request/read/take, errors/OOM/GC and imported Functions; interframe presentation independent of timeline, actual SDL dummy-video and deterministic raster pixel controls. [EN](UPDATE_AFTER_EVENT.md) / [RU](UPDATE_AFTER_EVENT.ru.md). Full ClipActions, original-player/event-order and foreign-platform/device acceptance remain open. |
| 5/6/7/8/9: timer wakeups | Реализовано v0.622; проверки в ROADMAP_STATUS.md | Allocation-free capped deadline queries; interframe timer/input delivery and safe GC in the actual SDL dummy-video player; SWF6–8 interpreter/JIT plus old-loop negative control. [EN](TIMER_WAKEUP.md) / [RU](TIMER_WAKEUP.ru.md). Original-player timing, visible devices and foreign-platform acceptance remain open. |
| 5/6/7/8/9: scheduled callbacks | Реализовано v0.621; проверки в ROADMAP_STATUS.md | Interval Function/object-method, one-shot Function timeout, explicit host poll, cancellation/reentry, traced roots, OOM, shared budgets/real worker stop, imported globals and AVM1/JIT. [EN](TIMERS.md) / [RU](TIMERS.ru.md). Original-player scheduling, movie lifecycle and foreign-platform/device acceptance remain open. |
| 2/5/6/7/8: getTimer global | Реализовано v0.620; проверки в ROADMAP_STATUS.md | Host/SWF4–8, shared GetTime clock, direct/Function/imported calls, independent destination origin, errors, OOM and real native JIT entries. [EN](GET_TIMER.md) / [RU](GET_TIMER.ru.md). Original-player origin/signed wrap, scheduling timers and foreign-platform acceptance remain open. |
| 1/2/5/6/7/8: URL globals and trusted C calls | Ограниченно проверено v0.619 | SWF5–8 escape/unescape, counted NUL/UTF-16/WTF-8, versioned coercion, ID stability, sender teardown, OOM, trusted self-replaced global capture and case-aware install conflicts; 49 Release checks and 32 ASan/UBSan regressions. [EN](URL_FUNCTIONS.md) / [RU](URL_FUNCTIONS.ru.md). Malformed recovery/codepages, original-player and foreign-platform acceptance remain open. |
| 3/5/6/7/8: input event work limits | Реализовано и ограниченно проверено v0.618 | Key/Mouse/Selection registration, inspection and event-wide budgets; preparation rollback and committed delivery errors; 25 Release and 25 ASan/UBSan regressions, real worker stop and AVM1/JIT callbacks. [EN](INPUT_EVENT_BUDGET.md) / [RU](INPUT_EVENT_BUDGET.ru.md). Arbitrary host callbacks are not preempted; foreign OS/device/full compatibility acceptance remains open. |
| 5/6/7/8: broadcaster registration budget | Реализовано v0.617; проверки в ROADMAP_STATUS.md | Shared AVM1 work accounting for duplicate/missing lookup, stored-entry staging and insertion; failure preserves live Array identity, entries and length. [EN](AS_BROADCASTER.md#registration-work-limits-v0617) / [RU](AS_BROADCASTER.ru.md#ограничение-работы-регистрации-v0617). Abstract work units, not wall-clock deadlines or full native callback accounting. |
| 5/6/7/8/9: broadcaster transport/player | Ограниченная приёмка v0.616 | SWF6–8 memory/file/loopback TCP clones after sender reset/destruction, script GC, cached Function identity and three execution modes; independent file processes; shipped common player namespace and self-checking muted/dummy CLI movies plus negative control. [EN](AS_BROADCASTER.md#transport-and-player-v0616) / [RU](AS_BROADCASTER.ru.md#перенос-и-плеер-v0616). Worker races, remote failures/endurance, full original-player semantics and foreign native/device acceptance remain open. |
| 1/2/5/6/7/8: AsBroadcaster | Ограниченное подмножество v0.615 | Opt-in namespace, live Array, rooted recipient snapshots, allocation rollback, counted names/errors, cyclic graph and cached wrapper transfer, SWF6–8 interpreter/manual/automatic native JIT with nested GC. [EN](AS_BROADCASTER.md) / [RU](AS_BROADCASTER.ru.md). Historical primitive/duplicate/mutation/reflection semantics, channels/workers and foreign-platform acceptance remain open. |
| 5/9: native cursor tutorial application | Проверено v0.610, Linux software SDKs | SDL2 save/apply/restore policy, GTK local blank/inheritance and Qt widget override; three SDK fixtures and six 120-frame smoke runs. [Frontends](../examples/frontends/README.md). Physical cursor, foreign OS, Clutter/direct-fb and multi-window SDL acceptance remain open. |
| 5/7/8: Mouse.hide/show | Проверено v0.609, Linux | SWF5–8 previous-state Number returns, ignored arguments, atomic namespace/idempotency, GC/OOM and interpreter/manual/automatic JIT. [Contract](MOUSE.md#script-hide-and-show). SWF5 listener-member reflection and native cursor application remain unaccepted at this checkpoint. |
| 5/7/9: context cursor request | Проверено v0.608, Linux | Allocation-free independent requested visibility, previous-state return, lifecycle/output atomicity and callback/GC use. [EN](MOUSE.md#cursor-visibility-request) / [RU](MOUSE.ru.md#запрос-видимости-курсора). Script and physical window cursor application remain pending at this checkpoint. |
| 5/9: native wheel tutorial adapters | Проверено v0.607, Linux software SDKs | SDL2, GTK3, Qt5 and evdev unit normalization, fractional input, duplicates/cancellation, real paint and three 120-frame smoke runs; Linux decoder/common helper also ASan/UBSan. [Frontends](../examples/frontends/README.md). No physical wheel, foreign OS, Clutter wheel or full release acceptance. |
| 3/5/7/8: queued wheel and script execution | Проверено v0.606, Linux | Shared copied FIFO, signed delta/coordinates, mutation/cancellation/GC/OOM, SWF6–8 interpreter/manual/automatic native JIT and script exception recovery. [Queue](INPUT_QUEUE.md). Target picking, historical reference ordering, native wheel devices and foreign OS acceptance remain open. |
| 3/5/7: direct Mouse wheel | Проверено v0.605, Linux | Explicit finite signed/fractional line delta, rooted optional receiver delivery, drag/coordinates, mutation/GC/teardown guards and OOM. [EN](MOUSE.md#wheel-events) / [RU](MOUSE.ru.md#колесо-прокрутки). No automatic scrollTarget, queue/frontend or wheel-specific JIT acceptance at this checkpoint. |
| 4/5/7/9: GTK3, Qt5 and direct Linux tutorials | Проверено ограниченными тестами v0.604 | Real GTK3/Xvfb and Qt5 offscreen paint/input fixtures, 120-frame window runs; Linux framebuffer packing, evdev/mousedev and YUYV span fixtures pass Release/ASan/UBSan. [Frontends](../examples/frontends/README.md). Physical framebuffer/input/camera, foreign OS, full player and static release acceptance remain open. |
| 3/5/7/8/9: mixed queued input | Проверено v0.603 в Linux | Shared gesture/Mouse/copied Key FIFO, captured coordinates, entry-bounded pumping, cancellation epoch, GC/lifecycle guards and queued SWF6–8 interpreter/manual/automatic JIT. Eight targeted tests pass in Release and ASan/UBSan. [INPUT_QUEUE.md](INPUT_QUEUE.md). Production frontend migration, device/foreign OS and full input acceptance remain open. |
| 4/9: Explicit muted root sound | Проверено v0.597 | The --mute host acknowledges validated root StartSound instead of failing on an absent callback; all three delivered movies run 120 frames in interpreter/native JIT without an audio device. [EN](PLAYER_POINTER.md#muted-movie-playback) / [RU](PLAYER_POINTER.ru.md#ролики-без-звука). No new decoder/listening/device acceptance. |
| 3/5/9: Player primary touch | Реализовано v0.596; проверки в ROADMAP_STATUS.md | SDL primary-finger identity, shared key/pointer FIFO, stage-origin projection, duplicate suppression, cancellation/epoch and error handling. [EN](PLAYER_POINTER.md) / [RU](PLAYER_POINTER.ru.md). Physical device, native foreign OS and full scene/button/multitouch acceptance remain open. |
| 3/5/7/8: Mouse primary-pointer listeners | Реализовано v0.595; проверки в ROADMAP_STATUS.md | Explicit C89 registration/delivery and SWF6–8 namespace, rooted snapshots, drag-before-handler, OOM/GC/exceptions and interpreter/manual/automatic JIT. [EN](MOUSE.md) / [RU](MOUSE.ru.md). Cursor/wheel, scene targeting, raw touch and device/reference acceptance remain open. |
| 3/5/7/8: Selection observers | Реализовано v0.594; текущие проверки в ROADMAP_STATUS.md | Strong context registrations, identity add/remove, two-endpoint notifications, rooted pre-publication snapshots, mutation/GC/OOM, separate inspection Arrays. [EN](SELECTION.md#selection-listeners) / [RU](SELECTION.ru.md#слушатели-selection). Mutable broadcaster-array identity and original-player order remain open. |
| 3/5/7/8: MovieClip focus notifications | Реализовано v0.593; текущие проверки в ROADMAP_STATUS.md | Script Selection transitions publish before onKillFocus/onSetFocus; rooted endpoint snapshots, recursive changes and real error propagation. Native host setters remain silent. [EN](SELECTION.md#focus-notifications) / [RU](SELECTION.ru.md#уведомления-фокуса). Reference order/edge acceptance remains open. |
| 3/5/7/8/9: Selection MovieClip subset | Проверено целевыми тестами v0.592 | Atomic explicit namespace, focusEnabled/callable-button-handler eligibility, Unicode dot/slash paths, native target strings, detached-getter rejection, OOM, nested script GC, SWF6–8 interpreter/manual/automatic JIT and three real SWF loops. [EN](SELECTION.md) / [RU](SELECTION.ru.md). TextField/Button, Selection listeners/focus callbacks, mouse/Tab, security/IME, ClipActions and reference/device acceptance remain open. |
| 3/5/7/8: explicit host keyboard focus | Проверено целевыми тестами v0.591 | Same-context native MovieClip selection, strong context root, private detached-ancestor checks, rooted clip-first dispatch and callback mutation/GC. SWF6–8 script receivers pass interpreter/manual/automatic JIT; ASan/UBSan fixtures pass. [EN](KEYBOARD_FOCUS.md) / [RU](KEYBOARD_FOCUS.ru.md). Selection, automatic mouse/Tab eligibility, Button/TextField, ClipActions and original-player order remain open. |
| 3/4/7/9: Android producer and prepared StopSounds | Реализовано v0.583; Linux SDK tests | Native worker survives a 350 ms main-thread stall; obtained device quantum controls buffering. StopSounds/stopAllSounds clears prepared voices and FIFO. [EN](AUDIO_STOP_BINDINGS.md) / [RU](AUDIO_STOP_BINDINGS.ru.md). Android crackling report requires confirmation on the affected phone; no device fix acceptance claimed. |
| 3/4/7/8/9: test player input/audio packages | Реализовано v0.582; Linux X11/software checked | HostInput extension, root event PCM8/PCM16/ADPCM, --mute, two runnable SWFs and Android SDLActivity menu. [EN](PLAYER_TEST_BUILDS.md) / [RU](PLAYER_TEST_BUILDS.ru.md). Windows x64 and Android ARM64 cross-built; APK signature/16 KiB alignment checked, no foreign runtime acceptance. Full Flash input API/AS Sound/StopSounds-to-player wiring and drift-corrected A/V sync remain open. |
| 3/4/7/9: PCM queue and dequeue clock | Реализовано v0.581; Linux/software SDK protocol checked | Copied queue ABI, bounded pending/retry PCM, pause/clear/reset, source-independent mixer/timeline/JIT integration and optional real SDL2 bridge. [EN](SWF_SOUND_OUTPUT.md) / [RU](SWF_SOUND_OUTPUT.ru.md). Real SDK dummy-driver consumption and native allocation failure/reset checked; not DAC position, audible hardware, automatic desktop A/V scheduling or foreign native acceptance. |
| 3/4/7: encoded stream snapshots and MP3 prefixes | Реализовано v0.576; Linux targeted checks | Independent opaque compressed bytes; UI16 declared count/SI16 seek, selected-prefix validation and source-VM-independent views. [SWF_STREAM_MP3.md](SWF_STREAM_MP3.md). No MPEG decoding, automatic MovieClip clock, physical audio or foreign-platform acceptance. |
| 8/9: macOS Intel classic JIT publication | Реализовано v0.564, проверено Linux fixtures | Desktop x64 selection, page-rounded mmap RW→mprotect RX, cache sync and cleanup. Real Linux AVM1/GC/exception pipeline and SDK failure/size fixtures; C89/C++98 controlled SDK compilation. [JIT_MACOS_X64.md](JIT_MACOS_X64.md). Native macOS/signing/Rosetta, Apple Silicon/MAP_JIT and full platform acceptance remain open. |
| 8/9: macOS x64 offline encoder | Проверено на Linux v0.563 | Darwin integer-call blocks, linked RBP, saved r12, stack alignment, volatile arguments, native branches/errors and >1 MiB forward span. [JIT_MACOS_X64.md](JIT_MACOS_X64.md). macOS SDK/runtime/memory policy acceptance remains open. |
| 8/9: Windows x64 availability correction | Проверено v0.562 в Linux fixtures | Windows ABI now reports eight-byte pointers instead of zero, fixing the v0.561 availability gate. Actual production selector compiled under Windows macros and all target widths checked. [JIT_WINDOWS_X64.md](JIT_WINDOWS_X64.md). Native Windows acceptance remains pending. |
| 8/9: Windows x64 JIT publication | Реализовано v0.561; Linux ABI/protocol checked | Microsoft x64 host selection, VirtualAlloc RW→VirtualProtect RX, cache flush, RtlAdd/DeleteFunctionTable with fixed-frame unwind metadata. [JIT_WINDOWS_X64.md](JIT_WINDOWS_X64.md). Linux ms_abi execution, SDK failure/cleanup fixtures and strict C89 declaration fixture pass; real Windows VM/OS unwind and other Windows ABIs remain unverified. |
| 8/9: Windows x64 offline encoder | Проверено для v0.560 на Linux GCC ms_abi | Separate Microsoft ABI, shadow space/alignment, volatile arguments, native branches/status and >1 MiB forward span. [JIT_WINDOWS_X64.md](JIT_WINDOWS_X64.md). Windows selection/memory/unwind registration and full native OS acceptance remain open. |
| 3/4/7: root streaming PCM | Проверено целевыми тестами v0.558 | Root header segments, frame-addressed blocks and allocation-free native PCM range extraction, strict C89 ABI and FWS/CWS inspection. [SWF_STREAM_SOUND.md](SWF_STREAM_SOUND.md). Compressed stream decoding, progressive loading, clock/sprite/MovieClip integration and native platform acceptance remain open. |
| 2/3/4/7/8: native ToggleQuality | Проверено целевыми тестами v0.557 | Direct allocation-free stage helper; host/SWF1–8 interpreter/explicit/automatic native entries, four starting states, retained BEST/reset, context isolation, branches and budget ordering. C89 coverage and allocation-denied/lifecycle tests. [STAGE_QUALITY.md](STAGE_QUALITY.md). Sampling grids, bitmap downsampling, full Flash/foreign-platform acceptance remain open. |
| 2/4/7/8: native StopSounds | Проверено целевыми тестами v0.556 | Interpreter/explicit/automatic native host and SWF1–8 runs, actual native entries, ordered callback failures/retry, context isolation, callback GC/lifecycle barriers and OOM unwind. Actual swf_mix FILE cleanup executes the action. [JIT_SOUND.md](JIT_SOUND.md). Automatic sound timeline, other codecs, physical playback and foreign platforms remain open. |
| 3/4/7/9: root SWF sound resources | Initial implementation v0.548 | Five C89 APIs: count/ordinal/ID views, bounded 16-bit PCM conversion and explicit channel submission. SWF_SOUND_RESOURCES.md. Native ALSA null pipeline is separate from physical playback; StartSound/streaming/AS Sound and compressed/8-bit decoding remain open. |
| 4/5/7/9: Linux ALSA PCM output | Initial implementation v0.547 | Explicit static SDK, native nonblocking write/start/drop/reprepare/close. ALSA_AUDIO_OUTPUT.md. Real null-PCM library tests are separate from physical playback and other OS acceptance. |
| 2/4/5/7/8: context audio and StopSounds | Initial implementation v0.546 | Copied C89 host output registrations, active/retry/error policy, teardown, AVM1 0x09 and transported global stopAllSounds. AUDIO_CHANNELS.md. Full SWF sound decoding/scheduling/mixing and native sound-card acceptance remain open. |
| 2/3/4/7/8: Stage quality / ToggleQuality | Проверено целевыми тестами v0.538 | SWF1–8, independent contexts, operand preservation, interpreter/JIT fallback, LOW/HIGH/BEST transitions; solid/stroke/gradient/bitmap edge coverage on AGG/Cairo. STAGE_QUALITY.md. v0.541 adds named _quality/_highquality and intrinsic indices 16/19: SWF4–8 coercion, GC/error paths and graph transport. Sampling grids and bitmap downsampling remain open. |
| 4/5/7/9: native speech bridges | Initial implementation v0.540 | Real TTS/STT provider source and explicit C89 sessions; platform preparation examples. Linux protocol/ABI/parser and Android source compile evidence are separate from unverified audible/physical microphone and foreign native runs. SPEECH_BRIDGES.md. |
| 4/5/7/9: multimedia/device bridges | Implemented initial v0.539 layer | Real static FFmpeg decoding/capture interfaces, replaceable host source/output/device callbacks and native input functions. Linux WAV/PPM/evdev fixtures checked; physical capture/playback and foreign native runs remain open. MULTIMEDIA_BRIDGES.md. |
| 1/2/7: resolver result OOM publication | Проверено для v0.452 | Fresh-context SWF4–8 native/script/method resolver allocation sweeps, named NUL/indexed reads, cyclic exceptions, safe undefined output, cleanup/GC/retry. OBJECT_RESOLVE.md / .ru.md; C/OS allocators, scope/transport and stages open. |
| 1/2/7/8: resolved method invocation | Проверено для v0.451 | C/AVM1 ordinary/super Function dispatch, missing/nonfunction distinction, original rooted args, collecting deletion/detachment and no replay of failing callbacks in JIT. OBJECT_RESOLVE.md / .ru.md; scope/transport/OOM and stages open. |
| 1/2/7/8: loaded Object.__resolve reads | Проверено для v0.450 | Raw own/inherited resolver rules, names/index/super reads, GC/errors, special exclusion, native recursion and actual JIT GetMember. OBJECT_RESOLVE.md / .ru.md; C/super calls: v0.451; scope/transport/OOM and stages open. |
| 2/7: active native C-call capture | Проверено для v0.449 | Trusted own/inherited/global self-removal/replacement, cyclic capture/args, NUL, three status paths, GC retention/reclamation. PROPERTY_CASE.md / .ru.md; ordinary native barriers retained, other entries/finalizers/concurrency and stages open. |
| 2/7: C call pre-getter arguments | Проверено для v0.448 | Host/SWF4–8 traced NUL/cyclic args, getter mutation/GC, aliased output, getter/callee exceptions, cleanup/reclamation. PROPERTY_CASE.md / .ru.md; native captures/OOM/external buffers and stages open. |
| 1/2/7: C method call case/owner roots | Проверено для v0.447 | Host/SWF4–8 counted names, own/inherited Function/getter/native/shadowing, collecting deletion/detachment and errors. PROPERTY_CASE.md / .ru.md; call inputs/resolver and stages open. |
| 1/2/7/8: sortOn raw field casing | Проверено для v0.446 | SWF4–6 data/virtual/length/method selection, SWF7–8 exact, inherited exclusion, NUL/Unicode, unique/indexed returns, cache identity/GC and real native CallMethod. PROPERTY_CASE.md / .ru.md; full sorting/collisions/budgets and stages open. |
| 1/2/6/7/8: super prototype case aliases | Проверено для v0.445 | SWF5–6 intrinsic ancestor projection and folded user overrides; SWF7–8 exact/NUL, queue/GC topology, receiver/counts and actual native GetMember. PROPERTY_CASE.md / .ru.md; full raw proto/reflection and stages open. |
| 2/7/8: inline invocation roots/OOM | Проверено для v0.444 | Six live identities, all-new-denied entry/nested unwind, reclamation and fresh-context SWF5–8 conversion allocation sweeps with alias/error/GC/retry. PROPERTY_CASE.md / .ru.md; C/OS allocators, concurrent GC and stages open. |
| 1/2/7/8: super special conversion identity | Проверено для v0.443 | Original receiver/defining owner, folded names, noncallables, collecting deletion/detachment, errors and native ToNumber/ToString/Add2; PROPERTY_CASE.md / .ru.md. C++ allocation boundaries: v0.444; general resolution/C/OS allocation and stages remain open. |
| 1/2/7/8: super string fallback | Проверено для v0.442 | SWF5–8 non-string fallback, NUL/exception/callback counts, Function controls, GC and real native ToString; PROPERTY_CASE.md / .ru.md. Receiver/owner: v0.443; full conversions remain open. |
| 1/2/7/8: loaded super TypeOf | Проверено для v0.441 | object result for super, actual Function/instance controls, host, SWF5–8, in-place helper, GC and real native TypeOf. Direct parent invocation retained. PROPERTY_CASE.md / .ru.md; other reflection/conversion and stages remain open. |
| 1/2/3/7/8: registerClass super validation | Проверено для v0.440 | Reject before name coercion, preserve prior constructor; host, SWF5–8, NUL, throwing conversion, retry/unregister, GC and actual native CallMethod. PROPERTY_CASE.md / .ru.md; full constructors and stages remain open. |
| 1/2/7/8: borrowed Array super raw writes | Проверено для v0.439 | Seven methods run successively without facade/receiver mutation; SWF5–8, GC and actual native CallMethod entries. PROPERTY_CASE.md / .ru.md; complete super/Array and stages remain open. |
| 1/2/7/8: borrowed Array raw length casing | Проверено для v0.438 | slice/push/splice resolve own LENGTH storage and flags in SWF4–6 without callbacks; SWF7–8 exact. Virtual/readonly/NUL and actual native CallMethod matrix. PROPERTY_CASE.md / .ru.md; full Array and stages remain open. |
| 1/2/7/8: setter replacement spelling | Проверено для v0.437 | SWF4–6 reselect recreated data/virtual property and readonly flags after collecting setter; host/SWF7–8 exact. Counted strings and real native SetMember entries. PROPERTY_CASE.md / .ru.md; native replacements and stages remain open. |
| 1/2/7/8: watcher throw completion | Проверено для v0.432–434 | Deferred thrown graph survives collecting setters; own/inherited/readonly/numeric/Array order, getter-only, JIT entries and OOM recovery. WATCH_THROW.md / .ru.md. Other errors/resources/collisions remain open. |
| 1/2/6/7/8: super callback identity | Проверено для v0.435–436 | Borrowed definition/watch no-op with coercion validation; no parent invocation from virtual get/set; host/direct calls retained, GC/queue/native paths. PROPERTY_CASE.md / .ru.md. Full super remains open. |
| 1/2/7/8: watcher and definition names | Проверено для v0.427–431 | Requested watcher spelling, raw old values/Array length, replacement/unwatch, addProperty and rooted C definitions, NUL/GC/OOM and native SetMember. PROPERTY_CASE.md / .ru.md. Exceptions/collisions/budgets remain open. |
| 1/6/7: native method cache roots | Проверено для v0.430 | Four owner mutations release obsolete wrappers/captures after successful publication; pinned Functions survive, identity and OOM rollback checked. METHOD_CACHE_GC.md / .ru.md. Other caches/finalizers/concurrency remain open. |
| 1/2/7/8: property mutation/setter casing | Проверено для v0.424–425 | Selected own flags/delete/update, inherited setter stored identity and collecting failures, OOM sweeps and actual native SetMember entries; PROPERTY_CASE.md / .ru.md. Watch/definition/collision/budget rules remain open. |
| 1/2/7: versioned property queries/reads | Проверено для v0.423 | SWF4–6 Flash folding, exact host/SWF7–8, counted Unicode/NUL/surrogate names, own/flags/chain reads, stable method identity and stored own writes; PROPERTY_CASE.md / .ru.md. Mutation/definitions/collisions/budgets remain open. |
| 1/2/7/8: shared decimal numeric coercion | Проверено для v0.416 | Number/ToNumber/Subtract and parseFloat share pinned decimal accumulation; strict SWF5–8 vs relaxed SWF4, negative zero/wrapped exponents and allocation-free primitive conversion. Actual native entry tests. GLOBAL_PARSING.md / .ru.md; full binary64/overflow and general coercion budget remain open. |
| 1/2/7/8: numeric leading whitespace | Проверено для v0.415 | Flash-only TAB/LF/CR/space for loaded Number/ToNumber/parseFloat, host policy retained; 30-unit SWF4–8 matrix, traced strings and real native paths. GLOBAL_PARSING.md / .ru.md. Other numeric syntax/rounding and full player conformance open. |
| 1/2/7/8: loaded global numeric parsing | Проверено для v0.412–v0.414 | SWF4–8 radix-before-text parseInt, raw prefixes, counted NUL, decimal accumulation and exponent wrap; exact rounding fixture, work quotas, OOM/GC cleanup and real native CallFunction. GLOBAL_PARSING.md / .ru.md. Full whitespace/rounding/player oracle remains open. |
| 9: automatic project version refresh | Проверено для v0.408 | Production CMake version module registers VERSION.txt as a configure dependency. Isolated version-only edit/build/rebuild fixture checks metadata refresh without changing checkout version. BUILD_VERSION.md / .ru.md; foreign execution remains open. |
| 6/7/9: counted request identities | Проверено для v0.407 | Raw TCP NUL/nonhex source/call IDs and zero source context reject before peer creation/function entry. Distinct process/context ownership remains independent; valid requests recover. IDs are metadata, not authentication. broker_request_identity. |
| 6/7/9: authority startup C boundary | Проверено для v0.406 | Member constructor failures are contained as OUT_OF_MEMORY with null output; explicit errors retain status and initialized handles unwind. Allocation sweep, occupied listener and post-stop port reuse. broker_start_allocation. |
| 6/7: persistent-peer stop under OOM | Проверено для v0.405 | Inline nonce/context keys avoid allocations while clearing mutex peer records. All-new-denied stop releases two acquired remote locks while preserving original-function/host pins until source detachment. broker_peer_stop_allocation. |
| 6/7: individual function revocation/OOM cleanup | Проверено для v0.403 | Explicit revoke drops one authority root, stale interfaces reject, re-export changes target, host/other-owner pins survive. Inline fixed tokens avoid allocation in revoke/detach/entry removal at stop; mixed channel/function all-new-denied check. REMOTE_FUNCTIONS.md / .ru.md. |
| 6/7/9: VM-thread and LAN examples | Проверено локально для v0.402 | Public Worker owns a second runtime/context; TCP interface reaches the original VM thread. Configurable bind/advertised host/port for LAN, IPv4/DNS/wildcard local process checks and strict port rejection. Two physical computers remain untested. FUNCTION_RPC_EXAMPLES.md / .ru.md. |
| 6/7/9: process-separated C function interface | Проверено для сценариев v0.401 | C89 original callback stays in authority process with original userdata; independent client checks value/NUL exception/plain failures. Native Python harness has bounded waits/cleanup; foreign OS runtime validation remains open. REMOTE_FUNCTIONS.md / .ru.md. |
| 6/7: nested original function calls | Проверено для сценариев v0.400 | Same-authority function interfaces dispatch on the owning thread with copied graphs, original heap leases and depth bound 32. A→B→A, exception/diagnostic propagation and recovery; cross-authority cycles/resource reentrancy remain open. REMOTE_FUNCTIONS.md / .ru.md. |
| 6/7/8: function export roots/prepared GC | Проверено для сценариев v0.399 | New-target URI allocation precedes publication; failed C++ export allocations leave no target/root, canonical reuse pins once. Original prepared body self-unbind/GC retains capture and cyclic argument frame. Graph-wide export rollback remains open. |
| 6/7: function reply/value graph | Проверено для сценариев v0.398 | Reject missing OK/EXCEPTION values and contradictory successful fault replies; cyclic receiver/argument aliases and returned C interfaces verified. No unrestricted shared heap or reentrant callback support. |
| 6/7/9: original function RPC | Проверено для сценариев v0.397 | Opt-in callable interfaces retain original native/AVM1 state; one broker port with target/source/call IDs, exception diagnostics, forwarding and revocation. Exclusive idle-context handoff; serialized calls, no same-authority reentrancy. REMOTE_FUNCTIONS.md / .ru.md. |
| 1/2/4/7/8: identical TextField assignment | Проверено для сценариев v0.396 | Complete counted equality preserves loaded current formatting/layout; changed NUL suffix uses future format. Host policy retained; alias/GC and native SetMember/GetMember checks. TEXTFIELD_COUNTED_TEXT.md / .ru.md. |
| 4/6/7: TextField restore limits | Проверено для сценариев v0.395 | CRC-valid oversized graph payloads reject with object/allocation/font rollback; valid 4096-scalar and 16384-byte/8192-unit boundaries round-trip. TEXTFIELD_COUNTED_TEXT.md / .ru.md. |
| 1/4/7: counted formatting strings | Проверено для сценариев v0.394 | Full keyword length, NUL font rejection, true-empty URL/target validation; current/future style and extent rejection preserve field state. Supported formatting subset unchanged. TEXTFIELD_COUNTED_TEXT.md / .ru.md. |
| 1/4/6/7: counted TextField text | Проверено для сценариев v0.393 | Counted NUL storage/layout/length/range edit, extent, OOM/retry, traced GC, binary and queue transport. Strict scalar text and existing bounds retained; full TextField open. TEXTFIELD_COUNTED_TEXT.md / .ru.md. |
| 1/2/3/6/7/8: symbol constructor version | Проверено для сценариев v0.392 | attach/duplicate/authored placement select source library environment under mixed versions; GC/transport/fallback and attach OOM/retry. Native registration provenance verified separately. Other API/global provenance open. OBJECT_REGISTER_CLASS_CASE.md / .ru.md. |
| 1/2/3/6/7: registration source version | Проверено для сценариев v0.391 | Retained library SWF version and active base-clip selection after name coercion; real SetTarget/CallMethod across SWF4–8 vs ambient6/8, GC/transfer and OOM. Old graphs fall back; other APIs open. OBJECT_REGISTER_CLASS_CASE.md / .ru.md. |
| 1/2/3/6/7: separate constructor environments | Проверено для сценариев v0.390 | Independent legacy/exact maps, reload, counted names, GC, transfer and atomic replacement failures. Old flat records retain prior policy. Full globals/base-clip provenance open. OBJECT_REGISTER_CLASS_CASE.md / .ru.md. |
| 1/2/7: String character budget | Проверено для сценариев v0.389 | string_character_work: SWF4–8, index callbacks, nested/saturated budgets, exceptions, native GC barrier and lone-surrogate extraction. Receiver decoding work remains open. STRING_LOADED_WORK.md / .ru.md. |
| 1/2/7: String casing budget | Проверено для сценариев v0.388 | string_case_work: SWF4–8/host, counted NUL, lone/paired surrogates, exact/nested/saturated budgets, unchanged internal folding policy. Intermediate decode work remains open. STRING_LOADED_WORK.md / .ru.md. |
| 1/2/7: String builder budget | Проверено для сценариев v0.387 | string_build_work/_callbacks: SWF4–8/host, UTF-16 pairs/NUL, empty arguments, nested/saturated budget, conversion order/exceptions and GC barrier. Decoding/full conformance open. STRING_LOADED_WORK.md / .ru.md. |
| 1/2/7: String range copy budget | Проверено для сценариев v0.386 | string_portion_work: SWF4–8/host, paired/lone surrogates, exact budgets, nested/saturated counter, no partial output. Decode work remains open. STRING_LOADED_WORK.md / .ru.md. |
| 2/3/4/7/8: indexed dimension writes | Проверено для сценариев v0.385 | SetProperty 8/9 coerces value and atomically publishes two scales from untransformed vector bounds using pinned rotation rules; degenerate/descendant/GC/OOM and native checks. Named/full geometry semantics open. MOVIECLIP_DIMENSION_WRITES.md / .ru.md. |
| 1/2/6/7/8: loaded Number nondecimal values | Проверено для сценариев v0.384 | All 34 nondecimal bases use pinned Int32 truncation/MIN-sentinel digit policy; boundaries/fractions/NaN, counted control bytes, captured radix coercion, OOM/GC/transfer and native equivalence. Historical player profiles open. NUMBER_LOADED_RADIX.md / .ru.md. |
| 1/2/7/8: budgeted interface declarations | Проверено для сценариев v0.383 | Loaded snapshot capture/inspection shares AVM1 work; atomic OOM/budget failure, validated allocation-free direct noops, full 65536 count and interpreter/native retry. Public count bound/host policy retained. IMPLEMENTS_WORK.md / .ru.md. |
| 1/2/7/8: loaded String traversal work | Проверено для сценариев v0.382 | Loaded split passes 65537 fields; split/search scans and split UTF-16 copies share nested AVM1 work, with OOM/GC/retry, conversion exceptions and interpreter/native equivalence. Host cap retained; decoding/full conformance open. STRING_LOADED_WORK.md / .ru.md. |
| 1/2/7/8: budgeted interface membership | Проверено для сценариев v0.381 | Loaded InstanceOf removes 4096 visited-node rejection; identity hash set, shared charged traversal, saturation/OOM/GC/retry and large interpreter/native graphs. Host/prototype bounds retained. INSTANCE_OF_GRAPH_WORK.md / .ru.md. |
| 1/3/6/7/8: registerClass legacy casing | Проверено для сценариев v0.380 | SWF4–6 UTF-16-unit folded registration/query/removal; stored spelling replacement, atomic OOM, GC/transfer, attach/duplicate/fallback and interpreter/native CallMethod. Separate global environments/mixed provenance remain open. OBJECT_REGISTER_CLASS_CASE.md / .ru.md. |
| 2/3/4/7/8: indexed MovieClip dimensions | Проверено для сценариев v0.379 | GetProperty 8/9 reads transformed vector/descendant bounds in parent space, including singular ancestors; snapshot/barrier callbacks, real index-coercion GC, OOM and native equivalence. Writes added in v0.385; named dimensions/full Flash extents open. MOVIECLIP_INDEXED_SIZE.md / .ru.md. |
| 1/2/3/7/8: Unicode legacy display paths | Проверено для сценариев v0.378 | SWF4–6 Flash unit folding for child/property paths; counted NUL/surrogates, collecting own/inherited getters, OOM and interpreter/native targets; MOVIECLIP_UNICODE_PATHS.md / .ru.md. Duplicate-name/full player semantics remain open. |
| 1/7: large loaded sorting | Проверено для сценариев v0.377 | Native/borrowed sort/sortOn above 65536, charged partial captures/reversal/index output, permutations/indices, budget and OOM/GC/retry; ARRAY_LOADED_LARGE_SORT.md / .ru.md. Host limits and full Flash semantics remain open. |
| 1/7: large loaded generic mutations | Проверено для сценариев v0.376 | shift/unshift/reverse/splice above 65536 use shared budgets, with native/borrowed success, prototype accessor bypass and OOM/GC/retry; ARRAY_LOADED_LARGE_MUTATION.md / .ru.md. Host/sort bounds and full conformance remain open. |
| 1/7: negative loaded slice | Проверено для сценариев v0.375 | SWF4–8 native/borrowed signed ranges, dense raw own copy, coercion mutations, source retention, budgets and allocation/GC/retry; ARRAY_NEGATIVE_SLICE.md / .ru.md. Signed overflow and result length above Int32 maximum remain open. |
| 1/7: borrowed negative end operations | Проверено для сценариев v0.374 | SWF4–8 push/pop/shift/unshift signed own data, zero crossing, flags, raw accessors, budgets and OOM/GC/retry; ARRAY_NEGATIVE_ENDS.md / .ru.md. Native negative storage and signed overflow remain open. |
| 1/7: borrowed negative splice | Проверено для сценариев v0.373 | SWF4–8 signed own keys, captured conversions, zero crossing, readonly flags, budget failure, allocation sweep and cleanup; ARRAY_NEGATIVE_SPLICE.md / .ru.md. Native Array negative storage and signed overflow remain open. |
| 3/6/7: MovieClip drag methods | Проверено для сценариев v0.330 | startDrag/stopDrag share C value preparation, versioned truth, partial/forward bounds, stable appended IDs/transport, collecting direct calls/native barriers and OOM; MOVIECLIP_DRAG.md. Full input/drop/twip semantics open. |
| 2/3/7: StartDrag/EndDrag | Проверено для сценариев v0.329 | Raw Actions use shared C services; exact flag-one policy, seven-step coercion order, detached-target GC, missing operands and OOM; AVM1_DRAG.md. Script adapters/full mouse behavior remain open. |
| 3/7: explicit native drag engine | Проверено для сценариев v0.328 | C89 begin/update/end/target, transforms/limits/input order, drag-only GC root, cancellation/replacement and atomic OOM; NATIVE_DRAG_SERVICE.md. Script/Action adapters, drop-target and full Flash semantics open. |
| 2/3/6/7: clip-local pointer coordinates | Проверено для сценариев v0.340 | C89 shared projection, _xmouse/_ymouse, GetProperty 20/21, readonly policy, callback IDs/transport and OOM. Loaded binary32/twip projection, unit device-pixel rounding and singular fallback; CLIP_POINTER.md. Stage view/device scaling, detached ancestry and full input/drag open. |
| 3/7/9: context pointer position | Проверено для сценариев v0.326 | C89 world-pointer set/get, independent contexts, queued vs immediate publication and callback error visibility; INPUT_POINTER.md. Relative clip coordinates and drag remain open. |
| 3/6/7: native construction decomposition | Проверено для сценариев v0.325 | Drawing copier and sprite class selector moved to individual files with token-identical bodies; shared private contracts, graphics/transport/GC/OOM coverage; MOVIECLIP_CONSTRUCTION_DECOMPOSITION.md. Remaining decomposition and full semantics open. |
| 3/7/9: input callback failure recovery | Проверено для сценариев v0.324 | C++ exceptions contained at C dispatch boundary; queued pump resets, remaining/enqueued events survive, processed counts successes; INPUT_CALLBACK_FAILURES.md. Full MovieClip/input lifecycle remains open. |
| 3/7/9: consistent host input validation | Проверено для сценариев v0.323 | Direct/queued input share gesture/finger/finite-coordinate/phase checks; C89 limits header, invalid-input side effects and FIFO capacity coverage; INPUT_VALIDATION.md. MovieClip input/drag integration and other OS execution remain open. |
| 2/3/6/7: CloneSprite | Проверено для сценариев v0.322 | Explicit C89 request, Int32 depth/name/source order, absolute bias, raw Action, missing operands, collecting callbacks/throws/OOM; AVM1_CLONE_SPRITE.md. Native range/display type/removed ancestry gaps remain. |
| 3/6/7: intrinsic C sibling construction | Проверено для сценариев v0.321 | Shared duplicateMovieClip service, direct C89 graphics/initialization/transport, host/SWF4–8 and OOM; DUPLICATE_CLIP_SERVICE.md. Full duplicate/version/depth semantics open. |
| 3/6/7: intrinsic C hit geometry | Проверено для сценариев v0.320 | Separate C89 world-point/object handlers; direct calls bypass method overrides, native roots/barriers and OOM; CLIP_HIT_GEOMETRY_SERVICE.md. Complete stroke/filter/detached semantics and JIT remain open. |
| 3/6/7: explicit clip resolver and hitTest targets | Проверено для сценариев v0.319 | C89 shared resolution, loaded single-target paths and zero-argument false; MOVIECLIP_HIT_TARGET.md. Full geometry/display compatibility open. |
| 3/7: root-relative numeric hitTest | Проверено для сценариев v0.318 | host/SWF4–8, unlocked root affine mapping, shape truth, moving/throwing coercion and OOM; MOVIECLIP_HIT_ROOT_COORDINATES.md. Full overload/detached/stroke/filter semantics open. |
| 3/6/7: native _lockroot | Проверено для сценариев v0.317 | C89 service, host/SWF4–8 truth, root/path bounds, removed ancestry, stable native callback transport and OOM; MOVIECLIP_LOCKROOT.md. Load/unload inheritance and hitTest lock coordinates open. |
| 2/3/7: removed target selection | Проверено для сценариев v0.316 | SetTarget/2 filter detached bases/descendants; live sibling paths, host/SWF4–8 and unchanged selection on OOM. AVM1_REMOVED_TARGET_SELECTION.md. Full unload/scope policy open. |
| 3/6/7: removed native AVM1 ancestry | Проверено для сценариев v0.315 | Retained parent/root, absolute paths, target fallback, GC, channel remapping and atomic OOM; MOVIECLIP_REMOVED_ANCESTRY.md. Unload/lockroot/full lifetime open. |
| 2/3/7: RemoveSprite native dispatch | Проверено для сценариев v0.314 | Shared explicit C89 target removal; host/SWF4–8, GC/throws/OOM, activation target fallback. AVM1_REMOVE_SPRITE.md. Retained native ancestry added v0.315; unload and complete display lifetime open. |
| 3/7: dynamic native removal policy | Проверено для сценариев v0.313 | C89 explicit-object service, intrinsic depth/ancestry, host/SWF4–8 and OOM. DYNAMIC_CLIP_REMOVAL_SERVICE.md. RemoveSprite dispatch/path/unload policy remains open. |
| 3/7: native clip detach identity | Проверено для сценариев v0.312 | C89 query; fresh roots vs removed/replaced wrappers, legacy/malformed state, GC and atomic OOM. CLIP_DETACH_IDENTITY.md. Descendants/unload/RemoveSprite remain open. |
| 2: missing constant-pool entries | Проверено для сценариев v0.311 | Push Constant8/16: host/SWF4–8, absent/one-entry pool, boundaries, truncation and OOM. AVM1_CONSTANT_MISSING.md. Полная строковая семантика открыта. |
| 2: empty StoreRegister | Проверено для сценариев v0.310 | host/SWF4–8, global/private Function2, ignored slots, malformed payload and OOM; AVM1_STORE_MISSING.md. Полная семантика функций открыта. |
| 2: missing call operands | Проверено для сценариев v0.309 | CallFunction/NewObject/CallMethod/NewMethod: host/SWF4–8, fixed layout, zero arguments, GC/throws/OOM. См. AVM1_CALL_MISSING.md. Полная семантика вызовов открыта. |
| 1: значения String с NUL и суррогатами | Проверено для базовых сценариев v0.16 | standard_utf16.c, standard_string.c, string_wire.c; ABI 3, граф 4. См. UTF16_STRINGS.md. |
| 1: upper/lower и CASEINSENSITIVE | Проверено по таблице эталона v0.180 | Loaded Flash UCS2 mappings; все 65536 units обоих направлений сверены с pinned Ruffle в SWF8, отдельные SWF4..8/GC/UNIQUESORT тесты. Host Unicode 3.2 сохранён. Property-name case и независимый Flash Player остаются открытыми. См. STRING_LEGACY_CASE.md. |
| 1: Object, Array и ключи | Реализовано частично | Watch/перечисление есть; generic Array, наследование индексов и registerClass проверены в сценариях v0.17 (GENERIC_ARRAYS.md). Counted property get/set/flags/delete, AVM1 member operations и graph 8 проверены в v0.81 (COUNTED_PROPERTY_KEYS.md). Counted calls/registration, пределы длины и полная сверка открыты. |
| 1: Date NaN month setters | Проверено для сценариев v0.208 | date_legacy_month: SWF4–8 local/UTC, missing/undefined/NaN month → January, infinite month and NaN day → invalid; unloaded host unchanged. См. DATE_LEGACY_MONTH.md. Остальные календарные quirks открыты. |
| 1: Date minute setters | Проверено для сценариев v0.209 | date_legacy_minutes: SWF4–8 signed bounds/fractions/NaN/infinity, all three components, retained fractional milliseconds and local/UTC setters. См. DATE_LEGACY_MINUTES.md; полная Date-совместимость открыта. |
| 1: Date retained time components | Проверено для сценариев v0.211 | date_legacy_retained: SWF4–8 all four UTC time setters at fractional hour/day boundaries; retained hours/milliseconds use getter projections. См. DATE_LEGACY_FIELDS.md. Calendar setters/full equivalence open. |
| 1: Date calendar time-within-day | Проверено для сценариев v0.212 | date_legacy_calendar: SWF4–7 signed remainder, SWF8 nonnegative remainder, fractional clipping, local/UTC year/month/day setters. См. DATE_LEGACY_CALENDAR.md. Invalid-date and other conversion edge cases open. |
| 1: Date component year adjustment | Проверено для сценариев v0.213 | date_legacy_year: SWF4–8 constructor/UTC negative years, year zero and 99/100 boundary; unloaded host unchanged. См. DATE_LEGACY_YEAR.md. Fractional components/full Date open. |
| 1: raw-примитивы __proto__ | Проверено для сценариев v0.227 | object_raw_prototype и allocation: SWF4–8, flags/GC/channel/relink/delete; наследование использует только Object. Membership/casing/accessor initialization и циклическая модель остаются открытыми; исходная object_prototypes ещё расходится. См. OBJECT_RAW_PROTOTYPE.md. |
| Коды, флаги и числовые границы | Рефакторинг проверен v0.230 | 7 C89 .h с документированными UPPERCASE макросами; AVM1/SWF/resource clients используют смысловые имена. AGG/Cairo Release 432/432 каждого; 10 ограниченных ASan/UBSan, оригинальные SWF 17/22 в обоих профилях. См. SEMANTIC_CONSTANTS.md. |
| 1/2: числовой текст и StrictEquals NaN | Проверено для сценариев v0.229 | AVM1 fifteen-digit spelling/carry/subnormals и loaded paired-NaN equality; number_text/allocation, 432 полный профиль и 5 ограниченных ASan/UBSan. Исходные divide_swf4/strictequals_swf6 проходят, корпус 17/22. См. AVM1_NUMBER_TEXT.md. |
| 2/7/8: бюджет и safe points общего C-слоя | Проверено для сценариев v0.228 | execution_checkpoint и worker: общий бюджет вложенных вызовов, overflow, GC roots, остановка, debug mappings; 430 полного профиля и 6 ограниченных ASan/UBSan. Восстановленный SWF<=8 корпус: 15/22 проходят, 7 открыты. См. EXECUTION_CHECKPOINT.md. |
| 2/8: общий слой обработчиков и нативное тело | Проверено для сценариев v0.226 | C89 execution.h, handlers/ и общий builder активаций; execution_services, script_native_body, script_native_function2, execution_services_allocation; 426 полного профиля и 10 ограниченных ASan/UBSan. JIT backend и полный внешний SWF корпус не проверены. См. AVM1_DECOMPOSITION.md. |
| 2: AVM1 | Реализовано частично | Регистры Function2, основные preloads и aliasing именованных arguments проверены в v0.20 (AVM1_FUNCTION2.md). Extends/ImplementsOp/CastOp и транзитивные интерфейсы проверены в v0.22 (AVM1_INHERITANCE.md). Основные вызовы super и перенос фасадов проверены в v0.23 (AVM1_SUPER.md); числовые super-свойства, регистровые aliases и полная сверка областей/версий ещё открыты. |
| 2: Function2 paired flags | Проверено для сценариев v0.214 | avm1_function2/super: preload+suppress accepted; this/super register undefined, arguments object retained; combined registers, GC and channel transfer. См. AVM1_FUNCTION2_FLAGS.md. Named inherited bindings/full version semantics open. |
| 2/7: arguments.caller | Проверено для сценариев v0.215 | avm1_arguments_caller: SWF4–8 first-class nested caller identity/null, nonenumerable flag, escaped graph GC/channel, exception and injected allocation failure restoration. См. AVM1_ARGUMENTS_CALLER.md. Native/legacy caller identity and full scope rules open. |
| 2/3: Function2 display preloads | Проверено для сценариев v0.216 | avm1_function2: intrinsic base-clip root/parent, script getter bypass, absent parent slot skipped; original Ruffle define_function2_preload_order SWF6 byte-exact (--timeline 1). См. AVM1_DISPLAY_PRELOADS.md. Definition clip provenance/register capacity edge cases open. |
| 2: loaded arguments Array/copies | Проверено для сценариев v0.217 | avm1_arguments_array: SWF4–8 builtin Array prototype/length flags, independent named parameters, raw element creation, owned NUL strings, GC/channel. Host mapped arguments retained. См. AVM1_ARGUMENTS_ARRAY.md. Full Function2 version/scope equivalence open. |
| 2/7: Function2 inherited arguments/super names | Проверено для сценариев v0.218 | avm1_function2_named_scope: SWF4–8 preload/suppress/paired names inherit closure, registers retain own values, formal names shadow, GC/channel. См. AVM1_FUNCTION2_NAMED_SCOPE.md. this-cell and complete super/scope behavior open. |
| 3: MovieClip и SWF-сцена | Реализовано частично | В v0.24 проверен импорт корневых DoAction/FrameLabel из FWS/CWS по кадрам и перенос через очередь/файл (SWF_MOVIECLIP_TIMELINE.md). В v0.25 проверены DefineSprite/ExportAssets и attachMovie с initObject/registerClass и переносом библиотеки (SWF_SPRITE_RESOURCES.md). В v0.26 проверено duplicateMovieClip с независимым рисунком, конструкторами и переносом (MOVIECLIP_DUPLICATE.md). В v0.27 проверены знаковые глубины и совместимость прежних снимков (MOVIECLIP_DEPTHS.md). В v0.28 проверены размещение/перемещение/удаление спрайтов, реконструкция кадров, матрицы и цвет, перенос и отказы памяти (SWF_SCENE_CONTROLS.md). В v0.29 подключены сплошные DefineShape/2/3: контуры, кривые, отверстия, замена геометрии, перенос и отказы памяти (SWF_SOLID_SHAPES.md). Полный display list и остальные ресурсы открыты. |
| 4: линейные/радиальные градиенты | Проверено для сценариев v0.30 | SWF Shape1/2/3 и C89 API: матрицы, цвет, перенос и отказы памяти (SWF_GRADIENTS.md). В v0.31 проверен beginGradientFill pad/RGB, копирование аргументов, AVM1, дублирование/перенос и OOM (MOVIECLIP_GRADIENT_FILL.md). Shape4, другие режимы, полная геометрия и остальная графика/мультимедиа открыты. |
| 4: flash.geom.Point/Matrix | Проверено для числовых сценариев v0.32 | standard_geometry.cpp и geometry_allocation.cpp: все публичные методы, частичные конструкторы, матрицы, очередь/файл, GC и отказы памяти. В v0.33 проверены строки/NUL и отдельные getter/setter overrides (geometry_dispatch.cpp). Полная семантика getter/Math overrides и остальные классы открыты (GEOMETRY_CLASSES.md). |
| 4: flash.geom.Rectangle | Проверено для сценариев v0.34 | standard_rectangle.cpp: методы, производные свойства, границы, AVM1 NewMethod, queue/file/loopback TCP и GC. rectangle_allocation.cpp: отказы фабрик. Полная семантика coercion/Math и удалённые процессы открыты (RECTANGLE.md). |
| 4: flash.geom.ColorTransform | Проверено для сценариев v0.35 | standard_color_transform.cpp: каналы/rgb/concat, копия, queue/file/TCP, GC и валидация состояния. color_transform_allocation.cpp: копия и десериализация с OOM. Применение через Transform и полная сверка открыты (COLOR_TRANSFORM.md). |
| 3–4: Transform и MovieClip.transform | Проверено для сценариев v0.36 | standard_transform.cpp: матрицы/цвет/границы, snapshots, GC, queue/file/TCP с общими ссылками. transform_allocation.cpp: атомарная запись цвета и OOM фабрик. Полные pixelBounds, удаление клипов и точная квантизация открыты (TRANSFORM.md). |
| 4–9 | Открыты | См. ROADMAP.md и прежние контрольные точки; завершение не подтверждено. |

No roadmap stage is closed. Update this inventory with concrete tests, profiles
and limitations when implementing a remaining item. This initial inventory is
not yet a complete SWF tag/action/AS API compatibility catalogue.

Current v0.811 free-format support supersedes earlier checkpoint limitations below:
[EN](FREE_FORMAT_MP3.md) / [RU](FREE_FORMAT_MP3.ru.md). Counted stream blocks and
sufficiently framed events are supported; short unframed events, negative initial
latency and full reference MP3 seek/A/V remain open. Actual devices stay separate.

Current v0.819: [MP3 protected-region CRC and player admission](MP3_CRC.md) /
[RU](MP3_CRC.ru.md) supersede older CRC limitations below. Coverage includes
MPEG-1/2/2.5, standard/free-format, pre-acquisition root-event validation, native
concurrent decoder histories and C89 verification without an output file.
93 native audio tests, six ASan/UBSan and independent SDL/mutation oracles pass.
Main audio data, complete Huffman validation, full SWF and physical devices remain
outside these CRC guarantees. Все этапы roadmap остаются открытыми.

Current v0.820–0.826 adds explicit native pair-kerning features and AS2
TextFormat/TextField selection, with the disabled AS2 default, consistent wrapping/
paths, transferable current/future styles, actual native JIT/GC and worker checks.
Legacy native APIs retain their default; old field records retain their prior
geometry. [EN](TEXT_KERNING.md) / [RU](TEXT_KERNING.ru.md).
Styled spans, complex-cluster letterSpacing, tabs, full SWF text/display integration and native
platform/device acceptance remain open. Все стадии roadmap остаются открытыми.

Current v0.827–0.829 validates bidi enum representations and bounded UTF-32
input before writes, including NO_FONTS. Allocation-failure sweeps preserve all
outputs and permit in-place retry. Four actual OS workers verify explicit
LTR/RTL maps and logical levels. Six native tests, two NO_FONTS tests and two
ASan/UBSan tests pass. [EN](FONT_LIBRARIES.md) / [RU](FONT_LIBRARIES.ru.md).
This is bounded bidi bridge evidence; full SWF text and platform/device
acceptance remain open. Все стадии roadmap остаются открытыми.

Current v0.830–0.836 adds signed fractional native/AS2 letter spacing for the
bounded one-glyph-per-scalar subset. Wrapping, alignment, kerning composition,
metrics and paths agree; current/future field styles survive binary/channel
transfer. Current style/text/restore admission rejects ambiguous tracked clusters
before field publication. Interpreter/native JIT, worker and allocation-failure
workloads accompany the C89 raster tutorial. 38 native regression/tutorial tests,
seven ASan/UBSan and five NO_FONTS checks pass. [EN](TEXT_SPACING.md) / [RU](TEXT_SPACING.ru.md).
Complex clusters, ligature tracking, styled ranges, full Flash text equivalence
and physical platform/device acceptance remain open. Все стадии roadmap открыты.

Current v0.837–0.844 adds font-defined underline metrics, owned placed-line bars
and uniform AS2 current/future underline styles. Paths include aligned/tracked
bars, transfer preserves flags without extra bytes, and nonzero overlaps retain
ordinary glyph ink. Missing metrics/conflicting contour directions are explicit
UNSUPPORTED. 48 native regression/tutorial checks, nine ASan/UBSan and seven
NO_FONTS checks pass. [EN](TEXT_UNDERLINE.md) / [RU](TEXT_UNDERLINE.ru.md).
Styled ranges, unusual fonts, full Flash pixel/display integration and physical
platform/device acceptance remain open. Все стадии roadmap остаются открытыми.

Current v0.845–0.852 adds left-anchored TextField.autoSize and Boolean synonyms,
transactional fitting on edits/current formatting, fixed-width wrapped height,
prepared layout caching and graph/channel policy transfer. Legacy native stubs
upgrade without replacing host captures; forged automatic dimensions are rejected.
58 native regression/tutorial checks, eight ASan/UBSan and seven NO_FONTS checks
pass. [EN](TEXT_AUTOSIZE.md) / [RU](TEXT_AUTOSIZE.ru.md).
Center/right, unrestricted manual dimensions while active, full Flash display/
reference and physical platform/device acceptance remain open. Все стадии открыты.

## v0.37 BitmapData subset / Частичная реализация BitmapData

Native pixel storage, size/rectangle accessors, clone/dispose, pixel access,
fillRect, scroll and colorTransform are implemented. Queue/file graph snapshots
retain factories and validate binary state. See [BITMAP_DATA.md](BITMAP_DATA.md)
for test names and remaining conformance/graphics limitations. Stage 4 remains
open; no full BitmapData, rendering or media compatibility is claimed.

Реализован перечисленный набор BitmapData; остаются premultiplied rounding,
остальные операции, интеграция сцены/заливок и полная приёмка.

## v0.38 BitmapData.copyChannel

Implemented selected-channel copying with joint source/destination clipping,
overlap snapshots, opaque-alpha preservation and allocation-before-mutation.
standard_bitmap and bitmap_allocation cover the operation.
Реализировано копирование отдельного канала с отсечением и независимым снимком;
полная совместимость BitmapData и этап 4 остаются открытыми.

## v0.39 Number power-of-two formatting / Форматирование Number

Exact finite fractions and large integers in bases 2/4/8/16/32 are implemented
and covered by standard_number, including extreme binary64 values and queue
transport. [NUMBER_RADIX.md](NUMBER_RADIX.md) records the remaining limits.
Остальные дробные основания и историческая сверка открыты; этап 1 не закрыт.

## v0.40 Numeric AVM1 actions

Increment/decrement, remainder, bitwise operations/shifts and Greater are
implemented; avm1_numeric_operations verifies boundaries, coercion order and
error recovery. See AVM1_NUMERIC_ACTIONS.md. Полная семантика AVM1 открыта.

## v0.41 Vector MovieClip shape hit testing

MovieClip.hitTest point/shape queries and the backend-independent C89 path query
are implemented with documented subdivision/boundary tolerances. path_hit and
movieclip_shape_hit cover fill rules, curves, strokes, transforms, queue/file and
GC. See MOVIECLIP_SHAPE_HIT.md. Маски/bitmap/text и полный этап 3 остаются открыты.

## v0.42 BitmapData.copyPixels

Implemented clipped pixel copies, alpha masks, mergeAlpha and opaque source-over
composition with source/mask snapshots before mutation. bitmap_copy_pixels and
bitmap_allocation cover transport, overlap and OOM. See BITMAP_DATA.md for
premultiplied/rounding limitations. Полный этап 4 остаётся открытым.

## v0.43 MovieClip bitmap fills / Bitmap-заливки

beginBitmapFill and the C89 bitmap painter implement copied affine matrices,
live texture edges, repeat/edge extension, nearest/bilinear sampling, inherited
color transforms and graph transfer. Duplication shares texture identity while
copying geometry. Native path RAII and marked AGG exception-safety corrections
handle injected allocation failures. See MOVIECLIP_BITMAP_FILL.md for named tests
and remaining resource/filter/text/media limits. Полный этап 4 остаётся открытым.

## v0.44 Hidden bitmap attachments

attachBitmap implements live hidden display nodes, depth replacement, render-only
auto/always/never snapping and smoothing. Child detachment is staged before
publication to preserve old nodes on OOM. movieclip_attach_bitmap and its
allocation suite cover pixels, visibility through depth APIs, queue/file, GC
and imported methods. See MOVIECLIP_ATTACH_BITMAP.md for remaining conformance
limits. SWF resources, complete graphics/text/media and stage 4 remain open.

## v0.45: lossless SWF bitmaps

Проверены DefineBitsLossless/2, форматы RGB555/XRGB/ARGB и палитры, bitmap-заливки Shape1/2/3, GC/перенос и отказы памяти. Ограничения и RU/EN описание: [SWF_LOSSLESS_BITMAPS.md](SWF_LOSSLESS_BITMAPS.md). Этап 4 открыт.

Lossless tags and bitmap shape fills have format, rendering, GC/transport and allocation-failure coverage. JPEG resources and the rest of stage 4 remain open.

## v0.46: JPEG2/3

JPEG2/3: проверяются RGB/grayscale, отдельный alpha, границы потоков, пиксели, GC/очередь и отказы C++ памяти. RU/EN ограничения: [SWF_JPEG_BITMAPS.md](SWF_JPEG_BITMAPS.md). Пункт 4 открыт.

JPEG2/3 has binary, pixel, GC/queue and C++ allocation-failure coverage; legacy tables, PNG/GIF and CMYK remain open.

## v0.47: embedded PNG/GIF

Проверены PNG palette/tRNS, gray/16-bit/Adam7 и full-canvas GIF89a с palettes/interlace, ошибки потоков, pixels/GC/очередь и failed C++ copies. [SWF_PNG_GIF_BITMAPS.md](SWF_PNG_GIF_BITMAPS.md) описывает RU/EN ограничения. Пункт 4 открыт.

SWF 8 PNG and single-frame GIF layouts have pixel/transport and malformed-input coverage. Partial GIF canvases and exact Flash color behavior remain open.

## v0.48: DefineBits/JPEGTables

Проверен bounded subset общего JPEG dictionary и placement SWF 1..8, framing/truncation, pixels/GC/очередь и отказы памяти. RU/EN: [SWF_JPEG_TABLES.md](SWF_JPEG_TABLES.md). Полная JPEG/Flash сверка и этап 4 открыты.

Shared table JPEG and SWF 1..8 placement have binary/pixel/GC/transport and allocation-failure coverage; full reference conformance remains open.

## v0.49: BitmapData.loadBitmap

Static loadBitmap: независимые копии exported bitmap, AVM1/current/global scope, NUL/missing linkage, GC/OOM и queue/file/TCP. [BITMAP_LOAD_RESOURCE.md](BITMAP_LOAD_RESOURCE.md) содержит RU/EN ограничения; loaded-library/closure scope и этап 4 открыты.

Static resource copies and transport are checked; full library scope and remaining graphics/media remain open.

## v0.50: BitmapData.draw

Проверенный subset draw BitmapData/MovieClip: transforms, color, clipping, nearest/bilinear, 12 blend modes, GC/queue и allocation rollback/balance. [BITMAP_DRAW.md](BITMAP_DRAW.md) описывает RU/EN ограничения; alpha/erase, masks/group effects и этап 4 открыты.

Transactional drawing has fixed-vector/scene and allocation-failure coverage; complete blend/Flash conformance remains open.

## v0.51: draw alpha/erase

Проверены alpha/erase с geometry coverage, AA/holes/strokes, outside preservation, self alias, single getter read и OOM rollback/balance. [BITMAP_DRAW.md](BITMAP_DRAW.md) описывает текущую модель всех 14 draw IDs и ограничения. Полная Flash/group/filter сверка и этап 4 открыты.

Alpha/erase coverage has explicit pixel and allocation-failure coverage; all draw mode IDs have an implemented model, with reference conformance still open.

## v0.52: floodFill

Scanline floodFill проверен на ARGB/4-connectivity, bounded scratch, coercion/disposal, GC/queue и later-stack OOM rollback/balance. [BITMAP_FLOOD_FILL.md](BITMAP_FLOOD_FILL.md) содержит RU/EN ограничения; полная Flash-сверка и этап 4 открыты.

Backend-independent connected fills have bounded-memory and failure-path coverage; full Flash conformance remains open.

## v0.53: getColorBoundsRect

Проверены ARGB masks/matching, boundaries/default/inverse/empty cases, captured Rectangle и queue/GC/OOM/balance. RU/EN: [BITMAP_COLOR_BOUNDS.md](BITMAP_COLOR_BOUNDS.md). Premultiplied/Flash сверка и этап 4 открыты.

Masked color bounds and transported result factories have explicit edge/failure coverage; stage 4 remains open.

## v0.54: threshold

Проверены unsigned masked comparisons, copy/defaults/opaque alpha, shared clipping/snapshot, self alias, GC/queue и OOM/balance. RU/EN: [BITMAP_THRESHOLD.md](BITMAP_THRESHOLD.md). Fractional/premultiplied/Flash сверка и этап 4 открыты.

Threshold and aligned region snapshots have explicit edge/transport/failure coverage; complete Flash conformance remains open.

## v0.55: merge

Per-channel merge: проверены weights/rounding/clamps, opaque alpha, overlap, budgets, GC/queue и OOM/balance. RU/EN: [BITMAP_MERGE.md](BITMAP_MERGE.md). Полная Flash/premultiplied сверка и этап 4 открыты.

Channel merging has fixed-vector/alias/transport/failure coverage; complete reference conformance remains open.

## v0.56: paletteMap

Проверены sparse palettes, identity channels, modulo-32 contributions, overlap, quota, disposal during getters, GC/queue and OOM/balance. RU/EN: [BITMAP_PALETTE_MAP.md](BITMAP_PALETTE_MAP.md). Полная Flash-сверка и пункт 4 открыты.

## v0.57: BitmapData.hitTest

Проверены три overloads, пороги alpha, границы и integer wrap, disposal/getters, queue/file, GC и injected OOM/balance. RU/EN: [BITMAP_HIT_TEST.md](BITMAP_HIT_TEST.md). Полная историческая Flash-сверка открыта.

## v0.58: BitmapFilter / ColorMatrixFilter

Проверено для color-matrix bitmap subset: inheritance, clone/matrix copies, aligned applyFilter, unchanged generateFilterRect bounds, malformed state, queue/file/TCP, GC и OOM/balance. RU/EN: [COLOR_MATRIX_FILTER.md](COLOR_MATRIX_FILTER.md). Другие фильтры, MovieClip.filters, SWF filter lists и full Flash conformance открыты.

## v0.59: ConvolutionFilter

Проверено для bitmap convolution subset: defaults/options, private matrix copies/clone, edge clamp/replacement, halo sampling, overlap, transport, invalid state и OOM/balance. RU/EN: [CONVOLUTION_FILTER.md](CONVOLUTION_FILTER.md). Flash rounding/premultiplied/coercion conformance, MovieClip filters и полный этап 4 открыты.

## v0.60: BitmapData.noise

Проверено для deterministic noise subset: signed/extreme seeds, Schrage arithmetic against independent double oracle, masks/grayscale, ranges, opaque alpha, quota/OOM, getter disposal, queue/file/TCP и GC. RU/EN: [BITMAP_NOISE.md](BITMAP_NOISE.md). Premultiplied alpha quantization и полная историческая Flash-сверка открыты.

## v0.61: opaque noise sampling correction

Opaque noise skips alpha RNG samples, matching the current Ruffle implementation. All 16 masks are checked in color/grayscale; transparent vectors and OOM/transport coverage remain. Историческая Flash-квантизация и полная приёмка открыты (BITMAP_NOISE.md).

## v0.62: BitmapData.perlinNoise

Реализовано для bounded procedural subset: SVG gradient turbulence/fractal sums, channel packing/grayscale, public offsets, stitch boundary, atomic buffers и callback 1550. Проверки: bitmap_perlin.cpp / bitmap_perlin_allocation.cpp. RU/EN: [BITMAP_PERLIN.md](BITMAP_PERLIN.md). Полная Flash/premultiplied/version/offset conformance и пункт 4 открыты.

## v0.63 — Local file channel debugging

Реализованы freeze чтения и indexed non-consuming peek локальных файлов; GC/циклы, блокирующие читатели и malformed input проверены в file_channel_debug. Remote inspection и file state snapshot отсутствуют. См. FILE_CHANNEL_DEBUG.md.

Local file freeze and indexed inspection are implemented; remote inspection and file state snapshots remain absent. Full debugger acceptance remains open.

## v0.64 — Bitmap dissolve model

Реализована детерминированная модель pixelDissolve: continuation, clipped copy/fill, atomic staging, native callback transport. Полная Flash-семантика порядка/seed/count/premultiplied alpha **не подтверждена**; метод не завершён. См. BITMAP_DISSOLVE.md.

Deterministic dissolve API implemented; exact historical Flash behavior is not certified and remains open.

## v0.65 — Local file state snapshots

Non-consuming local file pending/frozen/closed inspection implemented; malformed/read failures preserve output and cursor. Проверки в file_channel_debug; remote snapshot и полная приёмка стадии 7 открыты. См. FILE_CHANNEL_DEBUG.md.

## v0.66 — Managed fractional box blur

BlurFilter constructor/properties/clone, bitmap application and expanded bounds implemented with staged premultiplied planes and private graph validation. Полная Flash/scene совместимость остаётся открытой. Проверки: blur_filter, blur_filter_allocation; BLUR_FILTER.md.

## v0.67 — Remote channel debugger controls

Compatible broker queue/file freeze/state implemented with validated controls and bounded file scans. Проверки: channel_debug_network, channel_debug_protocol, file_channel_debug. Remote payload inspection, distributed wait/deadlock graphs and complete acceptance remain open; REMOTE_CHANNEL_DEBUG.md.

## v0.68 — Native string result lifetime

Context-owned snapshots retain native string results across userdata finalization, with counted-byte arena descriptors and atomic indexes. Проверки: gc_string_pool, gc_native_string_result, gc_native_string_allocation. Arena strings remain retained to context teardown; traced reclamation and full GC acceptance remain open (GC_STRING_STORAGE.md).

## v0.80 — Shared-proxy/local mutex cycle

Проверено / tested: locally observed mixed wait cycle between one retained TCP
proxy shared by two OS workers and one local mutex; owner/waiter locations,
endpoint, cancellation cleanup and reuse. Regression: `mutex_mixed_deadlock.c`.
Default AGG regression suite: 242/242 (examples disabled); mixed test 100 repeats;
ASan/UBSan targeted 5/5, leak scanning unavailable; portable excludes live TCP.
Separate proxy/process owners and full distributed deadlock detection remain
open. RU/EN scope and validation: [REMOTE_MUTEX_DEBUG.md](REMOTE_MUTEX_DEBUG.md).

## v0.81 — Counted property keys

Проверено / tested: counted UTF-8/WTF-8 names with embedded NUL and equivalent
UTF-16 scalar/pair representations, property attributes, lookup, enumeration,
watch and AVM1 member access; graph 8 queue/file/TCP with malformed-input and
allocation rollback checks. Default suite 244/244; portable 2/2; headless
ASan/UBSan 5/5 with stack/leak exclusions. Stage 1 remains open; counted calls,
native registrations and variable names are not covered yet.
RU/EN: [COUNTED_PROPERTY_KEYS.md](COUNTED_PROPERTY_KEYS.md).

## v0.82 — Counted native member dispatch

Проверено / tested: native member/accessor registration and invocation with NUL
and canonical UTF-16 keys, retained captures, inherited receivers, cached Function
identity and AVM1 CallMethod/NewMethod path. Size-aware table property queries
added. Default 245/245; headless ASan/UBSan targeted 4/4; portable new test 1/1.
Global/function variable names and full stage-1 conformance remain open.
RU/EN and regression scope: [COUNTED_PROPERTY_KEYS.md](COUNTED_PROPERTY_KEYS.md).

## v0.83 — Counted global and lexical names

Проверено / tested: global get/set/native registration/call, AVM1 local declaration,
variable access/assignment and function lookup with full canonical names. Missing
NUL-suffixed native constructors cannot invoke a terminated prefix. Legacy graph
keys normalize during restore; graph version remains 8 and public layout ABI 3.
AGG 246/246; Cairo Release 246/246; ASan/UBSan targeted 5/5 with stack/leak
exclusions; portable targeted 2/2. Stages 1–9 remain open. RU/EN behavior and
remaining scope: [COUNTED_PROPERTY_KEYS.md](COUNTED_PROPERTY_KEYS.md).
Final acceptance gates: [RELEASE_ACCEPTANCE.md](RELEASE_ACCEPTANCE.md).

## v0.84 — Counted constructor and stack APIs

Проверено / tested: canonical counted native construction/registration,
AVM1 NewObject fallback, rooted stack/Lua-style registration and calls,
counted field/global/string auxiliary helpers. Regression:
native_counted_construction. AGG 247/247, Cairo Release 247/247;
headless ASan/UBSan targeted 4/4, portable new test 1/1. ABI 3 / graph 8 unchanged.
Remaining parameter aliases and full standard-type/version conformance keep
stage 1 open. RU/EN: [COUNTED_PROPERTY_KEYS.md](COUNTED_PROPERTY_KEYS.md).

## v0.85 — Canonical formal and registered-symbol identity

Проверено / tested: rightmost named arguments alias for UTF-16-equivalent formal
names, counted NUL formals and named calls, canonical script/debug keys and
registered-class symbols. Regression function_parameter_identity reproduces the
former wrong alias and verifies GC/graph restore; class/native-variable tests
extend symbol/debug coverage. AGG/Cairo Release 248/248 each; restricted headless
ASan/UBSan focused 4/4; portable focused 2/2. Function2 register-only aliases and
remaining type/version conformance remain open. ABI 3 / graph 8 unchanged.
RU/EN: [FUNCTION_PARAMETER_KEYS.md](FUNCTION_PARAMETER_KEYS.md).

## v0.86 — Counted sort fields and selected slice ranges

Проверено: `sortOn` сохраняет полное имя поля, включая NUL, и нормализует
UTF-16 ключи. Заимствованный `slice` допускает источник длиной uint32 max,
если выбранный диапазон не превышает 65536; наследуемые индексы сохраняются.
Ограничение размера результата и остальных полных обходов остаётся.

Tested: complete canonical sortOn field keys and borrowed slice of a small
range from a uint32-length receiver, including inherited slots, negative and
empty ranges. The 65536 selected-range limit and other full-scan limits remain.
Regression: array_counted_ranges. AGG/Cairo Release 249/249 each; focused
headless ASan/UBSan 3/3 (stack/leak exclusions), portable 3/3. Stage 1 remains open.

## v0.87 — Legacy AVM1 coercion

Проверено / tested: Equals/Less numeric coercion and callback order, rooted
operands, conversion failures and general logical operands. avm1_numeric_operations
extended; AGG 249/249, Cairo Release 249/249 (six launch permissions restored and
rerun); focused headless ASan/UBSan and portable 4/4 each. Additional comparison
failure-order assertions passed on AGG. Historical string truth/version coercion
and full stage 2 remain open. RU/EN: [AVM1_NUMERIC_ACTIONS.md](AVM1_NUMERIC_ACTIONS.md).

## v0.88 — Loaded SWF string truth

Проверено / tested: Not/And/Or/If string truth switch for loaded SWF 5/6 vs
7/8, including counted NUL strings. Regression avm1_version_truth; AGG and
Cairo Release 250/250 each after launch-permission reruns (3 and 1 tests);
focused headless ASan/UBSan and portable 3/3 each. Stack/leak sanitizer
exclusions remain. Earlier numeric parsing/function-version rules are open.
RU/EN: [AVM1_NUMERIC_ACTIONS.md](AVM1_NUMERIC_ACTIONS.md).

## v0.89 — AVM1 own-property deletion

Проверено / tested: ActionDelete counted keys, own/prototype/flag behavior,
accessor deletion without getter calls, Array indices/length and coercion errors.
Regression avm1_delete; AGG and Cairo Release 251/251 each (AGG launch-permission
failures and dependent process test rerun); focused restricted headless
ASan/UBSan and portable 3/3 each. Stage 2 remains open.
RU/EN: [AVM1_DELETE.md](AVM1_DELETE.md).

## v0.90 — AVM1 host trace delivery

Проверено / tested: ActionTrace and retained host sink, counted text, conversion
without delivery, callback replacement/errors and GC capture lifetime.
Regression avm1_trace; AGG/Cairo Release 252/252 each after launch-permission
reruns (5 and 1 tests), restricted headless ASan/UBSan and portable 2/2 each.
Historical formatting and reference corpus acceptance remain open.
RU/EN: [AVM1_TRACE.md](AVM1_TRACE.md). ABI 3 / graph 8 unchanged.

## v0.91 — Reproducible top-level SWF trace runner

Реализовано / implemented: opt-in C89 runner for exact trace-byte comparison
with separate failure status. Synthetic FWS/CWS, truncated input and usage
checks passed on Linux AGG. External SWF 6 reference probe fails legacy string
coercion/CallMethod; two selected Array corpus SWFs are version 15 and outside
scope. No new conformance gate is closed.
RU/EN: [SWF_REFERENCE_RUNNER.md](SWF_REFERENCE_RUNNER.md).

## v0.92 — Legacy undefined strings and nullish method calls

Проверено / tested: ordinary undefined ToString/Add2 vs Trace below SWF 7 and
nullish CallMethod result after operand validation. AGG/Cairo Release 253/253
each (AGG two launch-permission reruns); focused restricted headless ASan/UBSan
and portable 4/4 each. Original external SWF 6 undefined_to_string_swf6 finishes
with exact 22-byte reference output. Other numeric/version probes still differ;
stages 1/2 remain open. RU/EN: [SWF_REFERENCE_RUNNER.md](SWF_REFERENCE_RUNNER.md).

## v0.93 — Version-aware AVM1 numbers

Проверено / tested: primitive gates, counted legacy numeric grammar, signed
32-bit radix/exponent wraparound and pre-7 string truth. AGG/Cairo Release
254/254 each; focused restricted headless ASan/UBSan and portable 5/5 each.
Three original external SWF 5/6 traces exactly match pinned reference output.
Historical rounding/object fallback/function provenance and remaining actions
keep stage 2 open. RU/EN: [AVM1_NUMERIC_ACTIONS.md](AVM1_NUMERIC_ACTIONS.md).

## v0.94 — Top-level declarations

Проверено / tested: top-level clip/global DefineLocal/DeclareLocal, complete
coerced names, inherited setters, non-getting declarations and preserved formals.
AGG/Cairo Release 255/255 each (AGG four launch-permission reruns); restricted
headless ASan/UBSan and portable focused 4/4 each. External SWF 8 biturshift
now finishes but reveals a signed-result version difference; that probe still
fails exact comparison. Scope/path conformance remains open.
RU/EN: [AVM1_DECLARATIONS.md](AVM1_DECLARATIONS.md).

## v0.95 — SWF 8 shift result and bitwise coercion order

Проверено / tested: signed SWF 8 URShift result and right-first bitwise/remainder
coercion. AGG/Cairo Release 256/256 each (AGG three launch-permission reruns);
restricted headless ASan/UBSan and portable focused 3/3 each. Fourth original
external SWF trace matches: biturshift_swf8, 93 bytes. Other arithmetic/actions
and whole-stage acceptance remain open. RU/EN: [AVM1_NUMERIC_ACTIONS.md](AVM1_NUMERIC_ACTIONS.md).

## v0.96 — Legacy arithmetic operands

Проверено / tested: legacy arithmetic coercion/order, rooted operands and SWF 4
division-by-zero spelling. AGG/Cairo Release 257/257 each (AGG three
launch-permission reruns); restricted headless ASan/UBSan and portable focused
4/4 each. External SWF 4/8 coercion probes remain blocked by object conversion
or additional missing actions. RU/EN: [AVM1_NUMERIC_ACTIONS.md](AVM1_NUMERIC_ACTIONS.md).

## v0.97 — Numeric valueOf-only object conversion

Проверено / tested: loaded AVM1 numeric valueOf-only lookup, noncallable/missing
methods, object-result primitive gates and recursion recovery. AGG/Cairo Release
258/258 each after launch-permission reruns (3 and 2 tests); restricted headless
ASan/UBSan and portable focused 4/4 each. Four prior exact external SWF matches
reverified. equals_swf4 now completes but unversioned installed NaN/Infinity
globals still differ from its reference. RU/EN: [AVM1_NUMERIC_ACTIONS.md](AVM1_NUMERIC_ACTIONS.md).

## v0.98 — AVM1 string-only object conversion

Проверено / tested: loaded AVM1 toString-only conversion, non-string fallback,
boxed String bypass, counted results and recursion/error recovery. AGG/Cairo
Release 259/259 each (AGG two launch-permission reruns); restricted headless
ASan/UBSan and portable focused 4/4 each. MovieClip paths, Add2 hint behavior
and standard constructor/global version gates remain open.
RU/EN: [AVM1_OBJECT_COERCION.md](AVM1_OBJECT_COERCION.md).

## v0.99 — Standard numeric member names

Проверено / tested: global and standard resource numeric/string member identity,
Object indexed bridge/prototype/accessor/flag behavior and graph transfer. Native
table integer/named separation retained. AGG/Cairo Release 260/260 each after
launch-permission reruns (3 and 1 tests); restricted headless ASan/UBSan and
portable focused 5/5 each. Full standard type/API inventory remains open.
RU/EN: [AVM1_NUMERIC_MEMBERS.md](AVM1_NUMERIC_MEMBERS.md).

## v0.100 — Legacy counted UTF-16 string actions

Проверено / tested: nine legacy string/integer actions, callback order and
converted-string roots across real script-triggered traced GC. AGG/Cairo Release
261/261 each (AGG six launch-permission reruns); restricted headless ASan/UBSan
and portable focused 4/4 each. Non-ASCII pre-SWF-6 length/extract are explicitly
unsupported; default-hint Add2 and remaining actions are open.
RU/EN: [AVM1_LEGACY_STRINGS.md](AVM1_LEGACY_STRINGS.md).

## v0.101 — Primitive coercion roots

Проверено / tested: transient primitive/string roots across script-triggered
traced GC and right-first Add2 conversion. The new regression reproduced the
former failure and now passes thirty repeated coercion cycles. AGG/Cairo
Release 262/262 each (AGG five launch-permission failures and dependent timezone
profile rerun); restricted headless ASan/UBSan and portable focused 4/4 each.
Default-hint/version conformance and whole stages remain open.
RU/EN: [AVM1_OBJECT_COERCION.md](AVM1_OBJECT_COERCION.md).

## v0.102 — AVM1 primitive hint policy

Проверено / tested: valueOf-only ordinary/numeric hints, versioned Date default
hint, preserved default object results and early nonprimitive relational false.
AGG/Cairo Release 263/263 each (AGG two launch-permission reruns); restricted
headless ASan/UBSan and portable focused 5/5 each. Loose equality, player NaN,
MovieClip paths and per-function version provenance remain open.
RU/EN: [AVM1_OBJECT_COERCION.md](AVM1_OBJECT_COERCION.md).

## v0.103 — Unordered relational result type

Проверено / tested: undefined Less2/Greater NaN results, right-first Greater
coercion and corresponding early-false/GC paths. AGG/Cairo Release 264/264 each
(AGG two launch-permission reruns); restricted headless ASan/UBSan and portable
focused 4/4 each. Large external relational SWFs still differ in root/version
behavior; they are not passing acceptance evidence.
RU/EN: [AVM1_NUMERIC_ACTIONS.md](AVM1_NUMERIC_ACTIONS.md).

## v0.104 — SWF 5 loose equality and player NaN behavior

Проверено / tested: SWF 5 preconversion/callback counts, valueOf-only recursive
Equals2, loaded Flash Player 7/8 NaN equality, separate strict/legacy rules and
undefined prototype clearing. AGG/Cairo Release 265/265 each (AGG one
launch-permission rerun); restricted headless ASan/UBSan and portable focused
8/8 each. Three large external equality SWFs finish but still differ in top-level
this/root setup. Prototype attributes, MovieClip path equality and player-profile
selection remain open. RU/EN: [AVM1_OBJECT_COERCION.md](AVM1_OBJECT_COERCION.md).

## v0.105–v0.113 — Rooted reference execution and display target actions

Проверено / tested: stage background frame controls and C89 host color API;
bounded root-timeline runner; four character-code actions; rooted local and
target-prefixed frame Call; host URL request bridge; separate dot/slash clip
paths with legacy callback restoration; counted target resolution; SetTarget/
SetTarget2 activation roots, variable scope and native frame controls; twelve
classic indexed display fields and read-only C89 target introspection.
RU/EN details: [stage](STAGE_BACKGROUND.md), [runner](SWF_REFERENCE_RUNNER.md),
[strings](AVM1_LEGACY_STRINGS.md), [frame Call](AVM1_FRAME_CALL.md),
[URL](AVM1_URL.md), [paths](MOVIECLIP_PATHS.md), [target scope](AVM1_TARGET_SCOPE.md),
[display properties](AVM1_DISPLAY_PROPERTIES.md).

v0.113 evidence: 276/276 core tests in AGG/Cairo, additional AGG runner test,
four focused portable/restricted-sanitizer tests each. Five launch failures
required restored execute bits and successful reruns. Ten original pinned SWF
4–8-scope probes (actual matching assets are SWF 5–8) complete with exact outputs;
large equal/less tests use actual imported roots, without patched movie headers.
Dimensions/system fields, full named-member/rename semantics, historic Unicode
case/codec tables, function source/version provenance, URL loaders/forms and
full SWF resources remain open. All nine roadmap stages remain open; stage 8
still has no implemented native JIT backend.

## v0.114 — native sparse slice / разреженный slice

Removed the 65,536 result-range cap from real/borrowed slice, with ordered live
prototype reads and candidate refresh after getters. Native work and nested
AVM1 callbacks share the instruction limit. Allocation failure tests verify
source preservation and execution-scope restoration. See
[RU/EN details](ARRAY_SPARSE_SLICE.md). Other Array limits and all stages remain open.

Evidence: 278 core tests in both Linux AGG and Cairo Release, plus the AGG
runner; four focused slice/Array tests in restricted ASan/UBSan and portable
profiles. Two AGG launch-permission failures passed after restoring execute
bits. The final added callback-budget and inherited-setter cases passed in
all four profiles. These checks do not certify complete Array or Flash semantics.

## v0.115 — large join / большой join

Removed the real/borrowed join length cap, retaining live inherited reads,
counted separator bytes and recursion cleanup. Native slot/output work shares
the execution limit with callbacks. [RU/EN details](ARRAY_LARGE_JOIN.md).
Evidence: 280 core tests in AGG/Cairo plus the AGG runner, four focused tests
in restricted sanitizer/portable profiles. The allocation test was corrected
from a large fixture whose allocation count exceeded its injection-loop bound
to exhaustive failure injection on a compact fixture; final tests pass in all
four profiles. Two AGG execute-bit failures passed after restoring permissions.
All stages and other Array semantic/size limitations remain open.

## v0.116 — inherited concat / наследуемые индексы concat

Concat now reads inherited indices in array arguments through the shared sparse
copy path, refreshing after getters. Plain borrowed receivers spread by length;
plain arguments stay single values, checked against pinned Ruffle source.
[RU/EN details and remaining historic gaps](ARRAY_CONCAT_SPARSE.md).
Evidence: 282 core tests in AGG/Cairo plus the AGG runner, four focused tests
in restricted sanitizer/portable profiles. Five AGG execute-bit launch failures
passed after permissions were restored. Final cases for later-argument length
changes and uint32 overflow passed in all four profiles. Exhaustive allocation
failures through success retain the source and restore execution nesting.
All roadmap stages remain open; no native JIT or other-OS completion is claimed.

## v0.117 — rejected splice arguments / отклонённые аргументы splice

Missing/undefined starts and explicit undefined/negative deletion counts now
return undefined without splice mutation. Missing starts do not read length.
Zero/null and omitted deletion remain valid; the already-supported undefined
slice endpoint has a regression check. [RU/EN details](ARRAY_UNDEFINED_BOUNDS.md).
Evidence: 283 core tests in AGG/Cairo plus the AGG runner; four focused Array
tests in restricted sanitizer/portable profiles. Three AGG execute-bit launch
failures passed after permission restoration. Final null/omitted/huge-range
cases passed in all four profiles. Initial development compiler errors in
undefined/null value initialization were fixed before running final binaries.
Historic integer/evaluation-order details and all roadmap stages remain open.

## v0.118 — splice coercion order / порядок преобразований splice

Coerce start before length and fast-path selection; avoid a second call to the
original start object when falling back to inherited reads. Removed values are
own result data without inherited setter calls. Errors precede length reads.
[RU/EN details](ARRAY_SPLICE_COERCION.md). Evidence: 284 core tests in AGG/Cairo
plus the AGG runner, four focused Array tests in restricted sanitizer/portable
profiles. One AGG file-writer launch lacked execute permission and its dependent
reader was skipped; both passed after permissions were restored. Delete-count
coercion-driven prototype changes and other historic Array gaps remain open.
All roadmap stages remain open.

## v0.119 — prepared splice bounds / подготовленные границы splice

A shared private preparation captures start, length and deletion once before
choosing the copy path. Delete-count-installed getters now use generic reads
without repeated conversions or length reads. Fast copies exclude late indices
outside the captured source interval. [RU/EN details](ARRAY_SPLICE_BOUNDS.md).
Evidence: 284 core tests in AGG/Cairo plus the AGG runner, four focused Array
tests in restricted sanitizer/portable profiles. Two AGG JPEG tests lacked
execute bits and passed after permission restoration. Getter installation,
source growth/shrinkage and bounds retention are checked. Historic integer,
hole, watcher and result-prototype semantics remain open; all stages are open.

## v0.120 — retained Array result prototype / встроенный прототип результатов

Standard installation publishes a retained original Array prototype as a GC
root. Six native result builders use it independently of custom source or
replacement public prototypes; explicit construction reads the public getter
once. [RU/EN details](ARRAY_RESULT_PROTOTYPE.md). Evidence: 285 core tests in
AGG/Cairo plus the AGG runner, seven focused Array/String tests in restricted
sanitizer/portable profiles (sanitizer still excludes stack/leak certification).
All pass without launch reruns. A real collection after public-prototype
replacement verifies retention and finalization once at teardown. Four newly
fetched original SWF 6/8 probes stop at unsupported FileAttributes/Metadata
tags before execution; no reference success is claimed for them. Imported
uninstalled-context fallback, Array() call semantics and all stages remain open.

## v0.121 — neutral SWF document tags / нейтральные служебные теги

Validate first-position FileAttributes (zero/HasMetadata only) and one declared
scalar UTF-8 Metadata string. Store flags and owned metadata in the clip graph;
new C89 document query leaves output unchanged on errors. Network/AVM2/hardware
policies remain unsupported. [RU/EN details](SWF_DOCUMENT_METADATA.md).
Evidence: 288 core tests in AGG/Cairo plus the AGG runner, four focused tests
in restricted sanitizer/portable profiles. Three AGG bitmap launch-permission
failures passed after restoring execute bits. Final document/API/allocation
tests pass in all four profiles. Ten earlier original SWF probes again complete
with exact outputs. Four new original SWF 6/8 probes now reach execution through
real timelines: Array/Object/InitArray mismatches and unhandled FSCommand remain;
array_trivial's matching Trace followed by failure does not count as acceptance.
Graph transport, real GC, malformed input and allocation failures are covered.
All roadmap stages remain open.

## v0.122 — runner host policy / тестовая политика хоста

Optional quit acknowledgement accepts only the exact counted FSCommand URL
with zero flags and continues bounded execution without external operations.
Default runner behavior is retained; unknown URLs/flags fail. The strict C89
runner build and generated runner test pass. Two original pinned assets now
finish successfully with exact output: add_swf5 (229 bytes, action mode) and
array_trivial SWF 6 (1447 bytes, real root timeline). Twelve probes pass under
explicitly documented modes/policies; actual player-quit behavior is not claimed.
[RU/EN details](SWF_REFERENCE_RUNNER.md). Core code is unchanged from the v0.121
288-test acceptance subset. Array/Object/InitArray gaps and all stages remain open.

## v0.123 — addProperty names/flags / имена и флаги addProperty

Coerce supplied names before descriptor validation, retaining numeric/object
and counted-NUL names. Null setters set read-only; writable replacement clears
that bit. Descriptor allocation failure restores new flag records before stored
values are removed. [RU/EN details](OBJECT_ADD_PROPERTY_NAMES.md). Evidence:
290 core tests in AGG/Cairo plus the AGG runner, four focused Object/Function/
Array checks in restricted sanitizer/portable profiles. Two AGG GC binaries
lacked execute permission and passed after restoration. Exhaustive allocation
retries preserve prior value/flags. Other descriptor/version rules and historic
Array join semantics remain open, as do all roadmap stages.

## v0.124 — loaded-SWF own-data join / исторический join

Loaded join reads own stored elements/length, uses signed wrapping length and
versioned string parts/separators. The existing AVM1 string helper is shared
with standard join/addProperty without changing public C conversion. Unloaded
contexts keep property-aware join. [RU/EN details](ARRAY_LEGACY_JOIN.md).
Evidence: 291 core tests in AGG/Cairo plus the AGG runner; four focused checks
in restricted sanitizer/portable profiles. One AGG GC callback test launch
needed execute-bit restoration and passed. An initial test exposed accidental
use of unversioned host conversion; shared AVM1 conversion fixes the SWF 4..8
spelling checks. All thirteen original probes complete with exact outputs under
documented policies, including array_prototyping SWF8 (121 bytes). Other Array
methods, function-version provenance and every roadmap stage remain open.

## v0.125 — initializer counts / счётчики инициализаторов

Loaded InitArray/InitObject coerce counts, preserve values when signed range
is invalid, truncate valid fractions and map NaN to zero. Valid counts beyond
the remaining materialization cap fail explicitly as unsupported.
[RU/EN details](AVM1_INITIALIZER_COUNTS.md). Evidence: 292 core tests in AGG/Cairo
plus the AGG runner, four focused checks in restricted sanitizer/portable
profiles. Two AGG channel/filter launch failures passed after execute-bit
restoration. The unit test checks preserved stack Trace for both initializers.
Original init_array_invalid remains blocked earlier by required ActionEnd;
no fourteenth oracle success is claimed yet. All roadmap stages remain open.

## v0.126 — bounded AVM1 blocks / ограниченные блоки

SWF frame import and execution accept empty blocks and implicit End exactly at
complete record boundaries; source bytes remain unchanged. Public inspect and
unloaded raw execution stay strict. Branch/invalid payload/graph transfer with
GC checks: [RU/EN details](AVM1_BOUNDED_BLOCKS.md). Evidence: 293 core tests in
AGG/Cairo plus the AGG runner; four focused tests in restricted sanitizer and
portable profiles. Three AGG channel test launches passed after execute-bit
restoration. All fourteen original probes now complete with exact expected
bytes, including init_array_invalid SWF8 (16 bytes, timeline mode). Semantic
version provenance across clip transfer and all roadmap stages remain open.

## v0.127 — initializer GC roots and names / корни и имена

InitObject roots the partial result and temporary names/values through script
coercion and setters; InitArray roots its result through indexed assignment.
Loaded Object keys use versioned AVM1 string conversion.
[RU/EN details](AVM1_INITIALIZER_ROOTS.md). Evidence: 294 core tests in AGG/Cairo
plus the AGG runner and four focused checks in restricted sanitizer/portable
profiles. Four AGG bitmap/filter launch failures passed after restoration and
retries. The final GC test was rebuilt and passed in all four profiles after
strengthening its partially populated object fixture: every script collection
collects at least one object, twenty times. Full literal setter semantics,
missing operands, constructor/version provenance and all stages remain open.

## v0.128 — initializer stack underflow / нехватка операндов

Loaded literals use undefined for missing counts, elements and pair operands;
Array results retain own undefined slots, Object names remain versioned.
Unloaded embedding retains strict errors. [RU/EN details](AVM1_INITIALIZER_UNDERFLOW.md).
Evidence: 295 core tests in AGG/Cairo plus the AGG runner, four focused checks
in restricted sanitizer/portable profiles. Four AGG AVM1 launch failures passed
after execute-bit restoration. Materialization, full constructor/descriptor
semantics, version provenance and all roadmap stages remain open.

## v0.129 — own Array result definitions / собственные индексы

InitArray and String.split bypass inherited accessors/readonly assignment and
define own stored slots. Existing slice/splice/concat share the private helper;
split records final length directly. [RU/EN details](ARRAY_RESULT_OWN_SLOTS.md).
Evidence: 296 core tests in AGG/Cairo plus the AGG runner; five focused checks
in restricted sanitizer/portable profiles. Six AGG Array/font/function launch
failures passed after execute-bit restoration. All fourteen original selected
SWF probes still complete with exact outputs. Full Array descriptors, version
provenance and all roadmap stages remain open.

## v0.130 — plain getter/setter Objects / обычные объекты дескрипторов

addProperty accepts plain Object descriptors; non-function getters yield
undefined, non-function setters ignore writes, and mixed descriptors invoke
the function side. [RU/EN details](OBJECT_DESCRIPTOR_OBJECTS.md). Evidence:
297 core tests in AGG/Cairo plus the AGG runner; five focused checks in
restricted sanitizer/portable profiles. Three AGG Array and two Cairo AVM1
launch failures passed after execute-bit restoration. The descriptor test
includes queue transfer and GC before reading/writing in the receiving context.
Protected replacement, full prototype/Array descriptor rules and all stages
remain open.

## v0.131 — loaded slice own data / исторический slice

Loaded slice captures own data length, uses signed wrapping Int32 endpoints,
ignores inherited/accessor elements and materializes own undefined slots.
Unloaded sparse/property-aware behavior stays available.
[RU/EN details](ARRAY_LEGACY_SLICE.md). Evidence: 298 core tests in AGG/Cairo
plus the AGG runner; five focused checks in restricted sanitizer/portable
profiles. All fourteen selected original SWF probes still complete with exact
output. Original array_slice is SWF15 and is not accepted or patched. Full Array
semantics, version provenance and every roadmap stage remain open.

## v0.132 — loaded concat own data / исторический concat

Loaded concat uses signed own-data length at each source turn, copies own stored
slots and defines explicit undefined results for missing data. Plain Object
arguments remain singletons; ordinary borrowed receivers spread. Unloaded
property-aware sparse behavior remains available.
[RU/EN details](ARRAY_LEGACY_CONCAT.md). Evidence: 299 core tests in AGG/Cairo
plus the AGG runner; five focused checks in restricted sanitizer/portable
profiles. Three AGG bitmap launch failures passed after execute-bit restoration.
Loaded allocation retries preserve source/root state and collect after every
attempt. All fourteen selected original SWFs still complete with exact outputs.
Full Array/version/prototype semantics and every roadmap stage remain open.

## v0.133 — signed splice endpoints / signed-границы splice

Loaded splice converts start/deleteCount through AVM1 signed wrapping Int32
exactly once, preserving conversion order and rejected-count no-mutation.
Unloaded mode retains truncation. [RU/EN details](ARRAY_LEGACY_SPLICE_BOUNDS.md).
Evidence: 300 core tests in AGG/Cairo plus the AGG runner; six focused checks
in restricted sanitizer/portable profiles. Four AGG ActionScript launch failures
passed after execute-bit restoration. Legacy fixtures now exclude their main
when reused, avoiding non-main implicit-return warnings. Splice length remains
property-aware/unsigned; historical removed slots, movement/descriptors and
all roadmap stages remain open.

## v0.134 — own removed splice slots / собственные удалённые элементы

Loaded splice removed results contain own undefined slots for missing/accessor/
inherited data. Generic removed copying bypasses getters; fast copying fills
missing slots, charges the shared budget and retains the partial result graph
with an allocation-free root. [RU/EN details](ARRAY_LEGACY_SPLICE_REMOVED.md).
Evidence: 302 core tests in AGG/Cairo plus the AGG runner; six focused checks
in restricted sanitizer/portable profiles. Five AGG Array/version launch failures
passed after execute-bit restoration. Fast allocation retries preserve source
and root/depth state through success with GC; the initial GC fixture was fixed
to pin its host method Array. All fourteen selected original SWFs still complete
with exact outputs. Historical source movement/write and signed own-data length,
generic mutation atomicity and all roadmap stages remain open.

## v0.135 — splice own signed length / собственная signed-длина

Loaded splice ignores virtual/inherited length, captures own data with Int32
wrapping after start and before deleteCount, and explicitly rejects negative
signed mutation lengths before deletion coercion/mutation. Unloaded mode stays
property-aware/unsigned. [RU/EN details](ARRAY_LEGACY_SPLICE_LENGTH.md).
Evidence: 303 core tests in AGG/Cairo plus the AGG runner; six focused checks
in restricted sanitizer/portable profiles. Five AGG Array/bitmap and three Cairo
bitmap launch failures passed after execute-bit restoration. Negative signed
mutation indices remain unsupported; this early rejection is not claimed as
full historical behavior. Source set_data/movement and all stages remain open.

## v0.136 — retained accessor data / data под getter

addProperty retains prior own stored values separately from getter/setter and
preserves them on descriptor replacement. Loaded Array reads/length use this
data; plain getters fall back to it. Existing hidden descriptor roots preserve
strings and cycles through graph transport without a wire-structure change.
[RU/EN details](OBJECT_ACCESSOR_DATA.md). Evidence: 304 core tests in AGG/Cairo
plus the AGG runner; seven focused checks in restricted sanitizer/portable
profiles. Traced NUL strings, owner cycles and virtual length survive GC and
queue transfer. All fourteen original selected SWFs still match exactly.
Ordinary assignment latent-data updates, replacement flags, native accessor/
method data and full version semantics remain open, as do all roadmap stages.

## v0.137 — accessor assignment data / data при присваивании

Successful ordinary setters update retained data, including non-function
setter Objects; callable getters still execute and plain getters return stored
data. Counted strings/cycles survive GC and transfer; readonly/error cases
preserve data. An allocation-free descriptor root spans setter execution.
[RU/EN details](OBJECT_ACCESSOR_ASSIGNMENT.md). Evidence: 305 core tests in
AGG/Cairo plus the AGG runner; six focused checks in restricted sanitizer/
portable profiles. Four AGG bitmap and three Cairo Function/inheritance launch
failures passed after execute-bit restoration. All fourteen selected original
SWFs still match exactly. Array mutation set_data, replacement flags, inherited
setter data, thrown-setter/version rules and all stages remain open.

## v0.138 — InitObject empty names / пустые имена

Loaded InitObject coerces names, then ignores an empty result; unloaded host
mode retains empty keys. Earlier underflow/GC expectations for SWF6 were
incorrect and are corrected. [RU/EN details](AVM1_INITIALIZER_EMPTY_NAMES.md).
Evidence: 306 core tests in AGG/Cairo plus the AGG runner; five focused checks
in restricted sanitizer/portable profiles. Eight AGG Array/bitmap and four
Cairo Array launch failures passed after execute-bit restoration. Fifteen
original SWFs now complete with exact expected output, including newly selected
init_object_invalid SWF8 (16 bytes). add_property/init_object_order are SWF15
and do not count as supported successes. General empty-name property behavior
and all roadmap stages remain open.

## v0.139 — preserved virtual flags / flags замены

addProperty preserves existing own-property flags, allows DONT_DELETE descriptor
replacement while keeping deletion protection, and marks only new null-setter
properties readonly. Writable existing null setters use the script data bridge.
[RU/EN details](OBJECT_ADD_PROPERTY_FLAGS.md). Evidence: 307 core tests in
AGG/Cairo plus the AGG runner; six focused checks in restricted sanitizer/
portable profiles. One AGG bitmap launch failed and passed after execute-bit
restoration. Full suites used serial CTest scheduling for this change.
All fifteen selected original SWFs still match exactly. Corrected names and
allocation fixtures now retain existing flags. Real Array index/length guards,
readonly callbacks, inherited setter data and all roadmap stages remain open.

## v0.140 — inherited setter ownership / владелец setter

CAPI setter dispatch scopes actual lookup ownership with allocation-free roots
for owner, receiver and capture. Inherited script setters execute with receiver
without changing prototype data; nested own setters restore prior metadata.
Existing descriptors need no new wire fields.
[RU/EN details](OBJECT_INHERITED_SETTER_DATA.md). Evidence: 308 core tests in
AGG/Cairo plus the AGG runner; seven focused checks in restricted sanitizer/
portable profiles. Two AGG property/prototype launch failures passed after
execute-bit restoration. Nested setters, counted NUL, GC/queue transfer and
owner restoration after errors pass; all fifteen original SWFs still match.
Readonly callback rules, self-detachment/replacement, Array mutation set_data,
versions and every roadmap stage remain open.

## v0.141 — loaded readonly setter execution / readonly callback

Loaded script setters execute on readonly descriptors while current own flags
control retained data after callback. Clearing readonly inside the setter enables
storage; inherited readonly data permits own shadowing. Unloaded C checks remain
strict. A scoped owned counted key survives callback mutation/nesting; copy
failure precedes metadata changes. [RU/EN details](OBJECT_READONLY_SETTER.md).
Evidence: 309 core tests in AGG/Cairo plus the AGG runner; seven focused checks
in restricted sanitizer/portable profiles. Three AGG GC launch failures passed
after execute-bit restoration. Numeric/countеd NUL callbacks and metadata restore
pass; all fifteen original SWFs still match. Readonly watcher order, self-replaced
property storage, real Array virtual guards/version rules and all stages stay open.

## v0.142 — setter replacement / замена setter

Successful own script setters store into the current receiver property after
callback deletion/replacement, without another setter invocation; current own
readonly suppresses storage. Counted bytes and both descriptor graphs remain
owned/rooted. [RU/EN details](OBJECT_SETTER_REPLACEMENT.md). Evidence: 310 core
tests in AGG/Cairo plus the AGG runner; seven focused tests in restricted
heap/global ASan+UBSan and portable Linux profiles. One AGG blur-filter launch
failure passed after execute-bit restoration. Fifteen original SWFs still match
exactly. Native C accessor replacement remains UNSUPPORTED; callback side effects
are not rolled back. Array mutation set_data and all stages stay open.

## v0.143 — loaded reverse own data / reverse собственных данных

Loaded reverse reads own signed length and raw element data, ignores prototypes
and accessors, deletes paired positions before storing without setter callbacks,
and materializes missing undefined values. Protected virtual data retains own
flags. [RU/EN details](ARRAY_LEGACY_REVERSE.md). Evidence: 311 core tests in
AGG/Cairo plus the AGG runner; five focused checks in restricted heap/global
ASan+UBSan and portable Linux profiles. One AGG bitmap-allocation launch failure
passed after execute-bit restoration. All fifteen original SWFs still match
exactly. The mutation size limit/native accessor model, other mutators and every
roadmap stage remain open.

## v0.144 — loaded shift/pop raw data / удаление элементов

Loaded shift/pop use own raw data without getter/prototype lookup. Borrowed
length remains unchanged; only native Arrays shrink. Protected native tail
indices may remain beyond the smaller length instead of clamping it.
[RU/EN details](ARRAY_LEGACY_REMOVE.md). Evidence: 312 core tests in AGG/Cairo
plus the AGG runner; six focused checks in restricted heap/global ASan+UBSan
and portable Linux profiles. One AGG broker-lifetime launch failure passed after
execute-bit restoration. All fifteen original SWFs match exactly. Negative signed
lengths, shift size limits, native accessor data and all stages remain open.

## v0.145 — empty Object assignment / пустое имя свойства

Loaded ordinary Object writes ignore empty keys before property callbacks,
while SetMember still coerces the key once. Preexisting empty host properties
remain readable; single counted NUL keys remain writable.
[RU/EN details](OBJECT_EMPTY_ASSIGNMENT.md). Evidence: 313 core tests in
AGG/Cairo plus the AGG runner; five focused checks in restricted heap/global
ASan+UBSan and portable Linux profiles. No launch failures in these suites.
All fifteen original SWFs still match exactly. SetVariable/local scope, function
versions and every roadmap stage remain open.

## v0.146 — ASSetPropFlags set precedence / приоритет установки

The AS builtin clears before setting overlapping flags; its set bits win.
The direct C flag extension remains unchanged.
[RU/EN details](STANDARD_PROPERTY_FLAGS.md). Evidence: 314 core tests in
AGG/Cairo plus the AGG runner; four focused checks in restricted heap/global
ASan+UBSan and portable Linux profiles. Exhaustive 512 flag combinations pass
in unloaded mode and each SWF4..8; counted NUL, readonly and own selection pass.
Four AGG and two Cairo launch failures plus an AGG runner PermissionError passed
after execute-bit restoration. Fifteen original SWFs still match exactly.
Selector/default coercions, version masks and all stages remain open.

## v0.147 — ASSetPropFlags selectors/defaults / выбор свойств

Only NULL selects all own fields. Undefined is converted with loaded AVM1
string rules (empty in SWF4..6, "undefined" in SWF7..8); missing masks are zero,
and missing object/list returns undefined without mutations.
[RU/EN details](STANDARD_PROPERTY_FLAGS.md). Evidence: 314 core tests in
AGG/Cairo plus the AGG runner; four focused checks in restricted heap/global
ASan+UBSan and portable Linux profiles. No launch failures. Existing C89 tests
cover each selector/default path and all 512 mask combinations in each mode.
Fifteen original SWFs still match. Full receiver/mask conversion and all stages
remain open.

## v0.148 — loaded watcher names/data / watcher в SWF

Loaded watch/unwatch coerce names before callback validation, allow empty and
virtual names, and read old values through stored own/prototype data without
getters/metatable hooks. Native field/data restrictions remain explicit.
[RU/EN details](OBJECT_LEGACY_WATCH.md). Evidence: 315 core tests in AGG/Cairo
plus the AGG runner; five focused checks in restricted heap/global ASan+UBSan
and portable Linux profiles. Three AGG bitmap launch failures passed after
execute-bit restoration. Numeric/object/empty/counted NUL, GC and inherited
setter ownership pass; fifteen original SWFs still match. Readonly and exception
ordering, native accessor data, case/version rules and all stages stay open.

## v0.149 — watcher before readonly / watcher до readonly

Loaded ordinary/indexed writes run watchers before current readonly checks.
Callbacks can alter flags, indexed setter dispatch consumes prepared data once,
and lookup ownership is rooted through detachment.
[RU/EN details](OBJECT_READONLY_WATCH.md). Evidence: 316 core tests in
AGG/Cairo plus the AGG runner; six focused checks in restricted heap/global
ASan+UBSan and portable Linux profiles. Three AGG Array launch failures passed
after execute-bit restoration. Named/numeric/countеd NUL, virtual setter flags,
root unwind and post-write GC pass; all fifteen original SWFs still match.
Native Array guard and watcher exception ordering, case/version and all stages
remain open.

## v0.150 — registerClass name validation / имя класса

Constructor validation precedes name conversion; loaded registration uses the
AVM1 string bridge and permits empty symbols. Null/undefined removes entries.
[RU/EN details](OBJECT_REGISTER_CLASS_NAMES.md). Evidence: 317 core tests in
AGG/Cairo plus the AGG runner; seven focused checks in restricted heap/global
ASan+UBSan and portable Linux profiles. Invalid constructors skip name callbacks;
empty/undefined/counted NUL, GC and queue transfer with restored execution pass.
Four AGG launch failures, one dependent reader and one subprocess PermissionError
passed on explicit rerun after restoring executable bits. Fifteen original SWFs
still match; case-sensitive environment separation, function versions and all
stages remain open.

## v0.151 — single property-name coercion / однократное имя

Own/enumeration queries coerce a counted key once with loaded AVM1 rules, and
return false without an argument. Enumeration presence and flags share that
key instead of invoking toString twice.
[RU/EN details](OBJECT_PROPERTY_QUERIES.md). Evidence: 318 core tests in
AGG/Cairo plus the AGG runner; four focused checks in restricted heap/global
ASan+UBSan and portable Linux profiles. Changing callback names, missing versus
undefined, hidden flags and counted NUL pass across unloaded/SWF4..8. Two AGG
bitmap launch failures passed after execute-bit restoration. Fifteen original
SWFs still match. Case/version/native fields and all stages remain open.

## v0.152 — loaded unshift raw data / unshift собственных данных

Loaded unshift moves raw own data without accessor/watcher callbacks, materializes
holes even with no arguments and preserves borrowed length. Native readonly
length allows out-of-length raw slots. Length coercion shares traversal work
accounting in loaded unshift/shift/pop.
[RU/EN details](ARRAY_LEGACY_UNSHIFT.md). Evidence: 319 core tests in
AGG/Cairo plus the AGG runner; six focused checks in restricted heap/global
ASan+UBSan and portable Linux profiles. Protected virtual data, counted NUL/GC,
native/borrowed lengths and combined valueOf+traversal budget pass. Three AGG
bitmap/shape/mutex launch failures passed after execute-bit restoration. Fifteen
original SWFs still match. Signed/size limits, native accessor data and all
roadmap stages remain open; partial mutation is not rolled back.

## v0.153 — loaded push raw data / push собственных данных

Loaded push writes raw own data without descriptor deletion or accessor/watch
callbacks and updates raw length under own flags. Native readonly length permits
raw slots beyond it. [RU/EN details](ARRAY_LEGACY_PUSH.md). Evidence: 320 core
tests in AGG/Cairo plus the AGG runner; six focused checks in restricted
heap/global ASan+UBSan and portable Linux profiles. Virtual length/index, readonly
data, no watchers and counted NUL/GC pass. One AGG error-transfer launch failure
and its dependent subprocess PermissionError passed after execute-bit restoration.
Fifteen original SWFs still match. Signed/native accessor limits, case/version
and all stages remain open; no rollback on partial mutation is promised.

## v0.154 — generic splice raw moves / общий перенос splice

Loaded generic splice moves by own presence/raw data, bypasses callbacks/watch,
handles both directions and retains borrowed tails beyond new length. Native
generic protected tails do not clamp length. Getter-only C accessor raw writes
retain their immutable contract; writable native accessor data is unsupported.
[RU/EN details](ARRAY_LEGACY_SPLICE_MUTATION.md). Evidence: 321 core tests in
AGG/Cairo plus the AGG runner; nine focused checks in restricted heap/global
ASan+UBSan and portable Linux profiles. An initial getter-only length regression
was corrected; all repeated suites pass without launch failures. Virtual flags,
prototype holes, borrowed/native tails and counted strings after traced GC pass.
Fifteen original SWFs still match. Native fast splice watch/flags, signed/size
limits, native accessor data and all stages remain open.

## v0.155 — native splice flags/watch / native флаги splice

Loaded indexed flags/readonly length route native splice through live generic
raw operations, respecting source deletion before later destination writes.
The ordinary unflagged fast path skips watchers while retaining staging/OOM
checks. [RU/EN details](ARRAY_LEGACY_SPLICE_FLAGS.md). Evidence: 322 core tests
in AGG/Cairo plus the AGG runner; nine focused checks in restricted heap/global
ASan+UBSan and portable Linux profiles. All eight indexed masks, protected tails,
readonly length, watcher bypass and inherited getter holes pass. The final pinned
prototype fixture passed all four profiles. Two AGG bitmap/broker launch failures
passed after execute-bit restoration. Fifteen original SWFs still match. Routed
flagged array size limits, sort mutation/case/version and all stages remain open.

## v0.156 — native sort primitive keys / примитивные ключи sort

Loaded native fast sort/sortOn skips commit watchers and converts primitive/field
keys with the AVM1 string bridge. SWF4 Boolean and pre-SWF7 missing fields use
versioned strings. [RU/EN details](ARRAY_LEGACY_SORT_KEYS.md). Evidence: 323 core
tests in AGG/Cairo plus the AGG runner; four focused checks in restricted
heap/global ASan+UBSan and portable Linux profiles. Unloaded/SWF4..8 watcher,
Boolean and missing sortOn field ordering pass. Four AGG gradient/table/codec
launch failures passed after execute-bit restoration. All fifteen original SWFs
still match. Generic property/prototype reads/writes, callback order, flags/holes
and all roadmap stages remain open.

## v0.157 — generic sort own snapshot / собственный снимок sort

Loaded generic sort/sortOn snapshots own raw element data and signed length,
materializes undefined holes and writes raw data without index getters/setters/
watchers. Snapshot has an explicit GC root through callbacks/copyback.
[RU/EN details](ARRAY_LEGACY_SORT_DATA.md). Evidence: 324 core tests in
AGG/Cairo plus the AGG runner; five focused checks in restricted heap/global
ASan+UBSan and portable Linux profiles. Borrowed virtual length/index, inherited
holes, readonly data, no index callbacks and post-GC data pass. Five AGG Array/GC
launch failures passed after execute-bit restoration. Fifteen original SWFs
still match. Native sparse holes, callback/flag/return rules, native accessor data
and all stages remain open.

## v0.158–v0.160 — loaded sorting corrections / исправления сортировки

Loaded Array.sort handles DESCENDING after comparison by reversing the complete
result, including equal keys. Undefined uses versioned AVM1 string keys and is
passed to custom comparators; the SWF6 v0.157 expectation is corrected. Loaded
sortOn returns the original receiver, including generic borrowed copyback.
[Direction/return details](ARRAY_LEGACY_SORT_COMPARATOR.md) and
[raw-data/undefined details](ARRAY_LEGACY_SORT_DATA.md) describe RU/EN behavior.
All earlier stage completion states remain open. Exact comparator order,
custom UNIQUESORT, native sparse holes and sortOn field lookup remain open.

Загруженный sort разворачивает весь результат для DESCENDING, включая равные
ключи. undefined сравнивается с учётом версии AVM1 и передаётся comparator.
sortOn возвращает исходный receiver, включая заимствованный метод.
Исправлено ожидание SWF6 из v0.157. Все стадии остаются открытыми.

Evidence through v0.160: AGG 326/Cairo 325 tests, five focused checks in
portable Linux and restricted ASan/UBSan, and fifteen byte-exact original SWFs.
AGG execute-bit launch failures passed after restoring executable bits.
Полные проверки AGG/Cairo и профильные portable/ASan/UBSan прошли;
15 исходных SWF совпали побайтово. Это не подтверждает полную совместимость.

## v0.161 — splice source retention / сохранение source index

Corrected the v0.154/v0.155 source-deletion interpretation: pinned Ruffle
2372a4e splice_internal copies values without deleting sources. Generic loaded
splice now retains source properties/flags; native length shrinking separately
removes trailing indices. Borrowed tails remain beyond the new length. All eight
indexed masks now retain their flags, and readonly blocks subsequent writes.
[RU/EN details](ARRAY_LEGACY_SPLICE_FLAGS.md). Comparator order, large/signed
Array limits and all roadmap stages remain open.

Исправлено прежнее ошибочное удаление источника: splice копирует данные,
сохраняя флаги. Только native length удаляет хвост; borrowed хвост остаётся.
Это исправляет описание и ожидания v0.154/v0.155. Все стадии открыты.

Evidence v0.161: 326 AGG and 325 Cairo tests, eight focused checks each in
portable Linux and restricted heap/global ASan+UBSan, fifteen byte-exact original
SWFs. Cairo timezone launch failure and its dependent profile test passed after
execute-bit restoration. Проверки пройдены; stage completion не заявлено.

## v0.162 — rooted loaded sort snapshot / полный снимок сортировки

Loaded sort captures all own values before key coercion; native sparse holes
become own undefined values. An explicit [FVM_Value](../include/flashvm/value.h#L26) collector frame retains the
complete original graph through callbacks and restores caller roots on all exits.
[RU/EN details](ARRAY_LEGACY_SORT_SNAPSHOT.md). Evidence: AGG 327/Cairo 326,
six focused portable/restricted heap-global ASan+UBSan tests, fifteen byte-exact
original SWFs. Seven AGG launch failures passed after execute-bit restoration.
Tests verify coercion clearing the receiver, original rows after actual post-sort
GC, callback error root/depth restoration and native undefined holes. Arbitrary
native callback GC remains limited by the existing native barrier. Callback order,
custom UNIQUESORT and all roadmap stages remain open.

Полный снимок захватывается до toString и сохраняется в корнях GC. Проверены
очистка receiver из callback, сохранение исходных объектов и sparse native holes.
Сборка выполняется после sort; GC внутри произвольного native callback не заявлен.

## v0.163 — loaded quicksort / порядок сравнений

Loaded sort/sortOn uses left-pivot quicksort with the reference LIFO comparison
order; unloaded stable merge remains unchanged. Every comparison/partition shares
the instruction budget and cancellation checks. [RU/EN details](ARRAY_LEGACY_SORT_ORDER.md).
Evidence: AGG 327/Cairo 326, six focused portable/restricted heap-global ASan+UBSan
checks, fifteen byte-exact original SWFs. Three AGG launch failures passed after
execute-bit restoration. Seven pinned comparator pairs, DESCENDING/indexed return,
third-comparison error, root/depth restoration, pre-callback budget exhaustion and
sorted worst-case bounds pass. Eager builtin/field keys, custom UNIQUESORT and all
stages remain open.

Проверены эталонные пары comparator, ошибки и предел работы quicksort.
Точная семантика преобразования ключей и все стадии пока открыты.

## v0.164 — comparison-time coercion / преобразования пар

Loaded Array.sort performs builtin AVM1 string conversion per comparison, left
before right, while NUMERIC compares two Numbers directly. Intermediate operand/
string roots remain live across later callbacks. Custom UNIQUESORT checks adjacent
final values with builtin comparison instead of invoking the custom callback.
[RU/EN details](ARRAY_LEGACY_SORT_COERCION.md). Evidence: AGG 328/Cairo 327,
seven focused portable/restricted heap-global ASan+UBSan checks, fifteen byte-exact
original SWFs. Fourteen pinned toString calls, conversion errors, equal/positive
custom uniqueness and snapshot clearing pass. A test-local expired string buffer
was replaced by a literal; all seven final focused tests passed all four profiles.
One AGG bitmap launch failure passed after restoring executable bits. sortOn field
lookup/coercion, native GC barriers and all stages remain open.

Проверены повторные преобразования каждой пары и отдельная builtin проверка
UNIQUESORT. Исправлена ошибка времени жизни строки в тесте. Все стадии открыты.

## v0.165 — own live sortOn fields / собственные данные полей

Loaded sortOn reads own stored fields at each comparison without getters/prototype
lookup, using retained script descriptor data, native Array length/index values and
lazy native method values. Field coercion is left before right; changes from
callbacks are visible later. Primitive elements use full first-field options.
[RU/EN details](ARRAY_LEGACY_SORT_FIELDS.md). Evidence: AGG 328/Cairo 327,
seven focused portable/restricted heap-global ASan+UBSan checks, fifteen byte-exact
original SWFs. Counted NUL fields, pinned ascending/descending conversions,
callback field changes, inherited getter bypass, versioned missing values,
conversion errors and primitive numeric descending pass. Two AGG launch failures
passed after execute-bit restoration. Native display fallback, SWF case/version
masks, argument overloads and all stages remain open.

Проверены собственные virtual данные, повторное чтение изменённых полей и
отсутствие getter. Native display fallback и все стадии остаются открытыми.

## v0.166 — loaded raw sort copyback / обратная запись sort

Loaded native sort/sortOn writes captured positions sequentially through shared
raw element storage, preserving current receiver length/tails and readonly length
semantics after callback changes. Unloaded staging is unchanged.
[RU/EN details](ARRAY_LEGACY_SORT_COPYBACK.md). Evidence: AGG 328/Cairo 327,
seven focused portable/restricted heap-global ASan+UBSan checks, fifteen byte-exact
original SWFs. Callback tail growth, readonly length one/zero with own outside
slots, errors after growth, indexed return with captured length, restored roots/
depth and getter/watcher bypass pass. Three AGG launch failures passed after
restoring execute bits. Sequential loaded copyback may leave partial mutation on
allocation/budget errors; full argument/flag cases and all stages remain open.

Проверены сохранение callback хвоста, READ_ONLY length и индексы за длиной.
Ошибки обратной записи могут оставить частичные изменения. Все стадии открыты.

## v0.167 — virtual Array indices / виртуальные индексы

Loaded native Array addProperty accepts numeric indices, retaining original data
and flags in script descriptors before removing indexed slots. Ordinary getters
and loaded raw methods now expose their distinct values.
[RU/EN details](ARRAY_LEGACY_VIRTUAL_INDEX.md). Evidence: AGG 329/Cairo 328,
eight focused portable/restricted heap-global ASan+UBSan checks, fifteen byte-exact
original SWFs, no launch failures. Counted NUL strings, readonly/nondelete flags,
self-cycles, raw slice/getter distinction and AVM1 getter graph transfer all pass
with traced GC in both contexts. Unloaded rejection is unchanged. Native length
virtualization, readonly native setter dispatch, version masks and all stages
remain open.

Проверены сохранение indexed data/flags, cycle и queue transfer после GC.
Виртуальная native length и все стадии остаются открытыми.

## v0.168 — readonly Array virtual setter / setter readonly индекса

Loaded native Array script setters execute for readonly virtual index data, while
retained data stays protected. Watcher ordering/raw old-value behavior is retained.
[RU/EN details](ARRAY_LEGACY_VIRTUAL_INDEX.md). Evidence: AGG 329/Cairo 328,
five focused portable/restricted heap-global ASan+UBSan checks, fifteen byte-exact
original SWFs. AVM1 setter receiver markers, counted old strings in watchers,
writable/readonly data distinction, traced GC and repeat callback execution after
channel transfer pass. Three AGG launch failures passed after execute-bit
restoration. Native readonly length growth guards, virtual length, SWF attribute
version masks and all stages remain open. Unloaded behavior is unchanged.

Проверены setter/watcher после GC и передачи, защищённые raw данные и receiver.
Нативная length и все стадии пока открыты.

## v0.169 — loaded sort allocation faults / отказы памяти

Successive C++ new/new[] boundaries are faulted through SWF8 sort, UNIQUESORT,
RETURNINDEXEDARRAY and sortOn, with fresh contexts and traced post-call GC.
Temporary roots/depth/setter metadata restore on each OOM. C++ allocation counts
return to runtime baseline after every context and zero after runtime destruction.
[RU/EN details](ARRAY_LEGACY_SORT_ALLOCATION.md). Evidence: AGG 330/Cairo 329,
nine focused portable/restricted heap-global ASan+UBSan tests, fifteen byte-exact
original SWFs, no launch failures. Partial sequential copyback is explicitly
accepted; indexed return leaves the original values unchanged. C malloc, other
lengths/callback effects, native GC barriers and all roadmap stages remain open.

Проверены каждый C++ allocation boundary до успеха, очистка корней и временной
памяти. Это не заменяет C malloc/leak-инструменты и не закрывает стадии.

## v0.170 — indexed length / индекс и readonly length

Loaded indexed assignment grows native Array length after watching and before data
flags/setters; readonly length blocks growth but permits own outside slots and
virtual setters. Shared note_index respects readonly length. Graph decode accepts
valid outside slots while retaining reserved-index validation.
[RU/EN details](ARRAY_LEGACY_INDEX_LENGTH.md). Evidence: AGG 331/Cairo 330,
nine focused portable/restricted heap-global ASan+UBSan tests, fifteen byte-exact
original SWFs. Outside child strings through traced GC/queue transfer, readonly
virtual data/setter markers, growth ordering and CRC-valid reserved-index rejection
without destination allocations pass. One AGG/four Cairo launch failures passed
after execute-bit restoration. Unloaded guards remain unchanged. Virtual length,
signed indices, ordinary truncation/nondelete, version masks and all stages remain
open. Growth before allocation failure may persist; atomicity is not claimed.

Проверены readonly length, own хвосты и согласованность decoder после передачи.
Защита зарезервированного индекса сохранена; все стадии остаются открытыми.

## v0.171 — empty watcher decode / пустое имя watcher

Graph decoding accepts empty watcher keys supported by loaded watch, preserving
descriptor/duplicate/reference validation. [RU/EN details](OBJECT_EMPTY_WATCH_TRANSFER.md).
Evidence: AGG 332/Cairo 331, eight focused portable/restricted heap-global ASan+UBSan
checks, fifteen byte-exact original SWFs. SWF4..8 pre-load empty data, AVM1 handler,
self userData, traced GC/queue transfer/GC, aliasing, ignored empty assignments,
unwatch true/false and restored watch/GC state pass. Three AGG resource launch
failures plus their subprocess check and two Cairo launch failures passed after
restoring execute bits. Format/ABI, attribute version masks and all roadmap stage
completion states remain unchanged.

Пустой watcher сохраняется после передачи и удаляется корректно. Исходное
правило игнорирования assignment пустого имени сохранено; все стадии открыты.

## v0.172 — length truncation / сокращение Array.length

Loaded native Array deletes the signed bounded tail before readonly length
storage. Nondelete slots remain outside length; slots beyond the old signed
length are untouched. Work-budget failure retains prior deletions. Unloaded
behavior is preserved. [RU/EN details](ARRAY_LEGACY_LENGTH_TRUNCATE.md).
Tests cover SWF4..8, readonly/nondelete flags, the 2^31 boundary, partial budget
failure, root restoration and NUL tails through traced GC/channel transfer.
Evidence: AGG 333/Cairo 332, 23 focused checks each on Linux portable and
restricted heap/global ASan+UBSan profiles, and fifteen byte-exact original SWFs.
Three AGG launch failures passed after restoring executable permissions.
Full ToInt32 input conversion, negative stored length and virtual native length
remain open, as do all roadmap stages.

Порядок удаления хвоста и записи readonly length исправлен. Защищённые
свойства не удерживают длину; все стадии роудмапа остаются открытыми.

## v0.173 — sort argument dispatch / аргументы sort

Loaded sort wraps numeric options through Int32 and masks known bits; a second
Number overrides the first Number. Nonnumeric comparator options are ignored.
Other primitive first arguments return undefined without sorting; empty sortOn
returns undefined. Unloaded validation is preserved.
[RU/EN details](ARRAY_LEGACY_SORT_ARGUMENTS.md). SWF4..8 tests cover fractions,
high/wrapping options, NaN/infinities, ignored primitives and numeric overloads.
Full sortOn dispatch, noncallable Object behavior and all stages remain open.
Evidence: AGG 334/Cairo 333 tests, nine focused checks each in Linux portable
and restricted heap/global ASan+UBSan profiles, fifteen byte-exact original SWFs.
Four AGG launch failures passed after restoring executable permissions.

Исправлены числовые flags и часть перегрузок загруженной сортировки;
полнота Array и завершение стадий не заявлены.

## v0.174 — sortOn overloads / перегрузки sortOn

Loaded field/option Arrays read retained own data without getters. All field
names are converted before option entries; a common primitive option is coerced
once, mismatched Arrays/non-Array Object options are ignored, and a single
primitive field accepts only Number options. Empty field Arrays return this;
non-Array Object fields select ordinary comparison. Preparation shares the work
budget. [RU/EN details](ARRAY_LEGACY_SORT_ON_ARGUMENTS.md).
SWF4..8 tests cover overloads, virtual indices, getter bypass, wrapping flags,
empty fields, fallback and restored root/depth state. The 64-field cap, full
signed native length, arbitrary native GC and all roadmap stages remain open.
Evidence: AGG 335/Cairo 334 tests, ten focused checks each in Linux portable
and restricted heap/global ASan+UBSan profiles, fifteen byte-exact original SWFs.
Three AGG launch failures passed after restoring executable permissions.

Исправлены перегрузки и порядок подготовки полей/flags загруженного sortOn;
проверены сохранённые данные виртуальных индексов без вызова getter.

## v0.175 — no-op sort dispatch / ранний выход сортировки

Loaded unsuitable primitive sort arguments, argument-free sortOn and empty
field Arrays return before borrowed length reads/snapshots/copyback. This
preserves receiver data and avoids budget/cap failures on no-op overloads.
[RU/EN details](ARRAY_LEGACY_SORT_NOOP.md). SWF4..8 tests cover native length
100000, borrowed length getters, budget 1, missing indices and original data.
Additional coercion tests pin all field conversions before options, mutation
of the later option, errors without sorted copyback, retained callback effects
and restored root/depth/setter state. All roadmap stages remain open.
Evidence: AGG 337/Cairo 336 tests, twelve focused checks each in Linux portable
and restricted heap/global ASan+UBSan profiles, fifteen byte-exact original SWFs.
Four AGG and two Cairo launch failures passed after restoring execute bits.

Ранний выход выполняется без чтения и перезаписи receiver; проверены порядок
пользовательских преобразований и их побочные эффекты при ошибках.

## v0.176 — plain sort comparator / обычный Object comparator

Loaded sort accepts a noncallable Object comparator and treats its undefined
call result as equal keys without invoking call/valueOf properties. Descending,
indexed output and builtin uniqueness retain their existing rules. Unloaded
noncallable guarding is preserved. [RU/EN details](ARRAY_LEGACY_SORT_PLAIN_COMPARATOR.md).
SWF4..8/unloaded tests cover trap methods, flags 0/2/8/10/4/12, ordering, index
no-copyback, distinct/duplicate values and restored root/depth state. Full
Array/AVM1 semantics and all roadmap stages remain open.
Evidence: AGG 338/Cairo 337 tests, thirteen focused checks each in Linux portable
and restricted heap/global ASan+UBSan profiles, fifteen byte-exact original SWFs.
Three AGG launch failures passed after restoring execute bits.

Обычный Object больше не вызывает UNSUPPORTED в загруженном sort; его
свойства call/valueOf не участвуют в сравнении.

## v0.177 — borrowed sortOn capture / захват receiver после подготовки

Loaded sortOn prepares fields/options once before native or borrowed receiver
capture. Private synchronous metadata forwarding carries copied strings/flags
into the snapshot sorter without managed edges or retained pointers. Callback
changes to length/data are included. Non-Array Object field fallback now works
on borrowed receivers. Public C APIs and unloaded semantics are preserved.
[RU/EN details](ARRAY_LEGACY_SORT_ON_BORROWED_PREPARE.md). Tests cover SWF4..8,
Object/Array growth, field/option mutations, exactly-once conversion, errors in
both phases retaining effects without sorted copyback, post-call traced GC and
restored state. Full Array/AVM1 semantics and all stages remain open.
Evidence: AGG 339/Cairo 338 tests, sixteen focused checks each in Linux portable
and restricted heap/global ASan+UBSan profiles, fifteen byte-exact original SWFs.
The original object_prototypes SWF remains mismatched for primitive prototype
data, prototype deletion and property-name case; it is not a passing oracle.

Заимствованный sortOn захватывает длину и элементы после преобразования всех
полей/flags; пользовательские изменения участвуют в текущей сортировке.

## v0.178 — numeric globals by version / версия числовых globals

Native NaN/Infinity getters use the current loaded version: SWF4 undefined,
SWF5..8 IEEE values. Loaded writes are ignored; unloaded host values remain
mutable, traced and transportable. Staged accessor/property maps publish together;
new numeric callback IDs 158..160 preserve existing IDs.
[RU/EN details](GLOBAL_NUMERIC_VERSION.md). Tests cover install-before/after-load,
SWF4..8, mutable Object/NUL values, loaded writes, traced GC/channel transfer and
destination version changes. Original equals_swf4 now matches all 4049 output
bytes; the original SWF/expected output were not modified. Other globals/case,
attribute masks, separate function/clip versions and all stages remain open.
Evidence: AGG 340/Cairo 339 tests, four focused checks each in Linux portable
and restricted heap/global ASan+UBSan profiles including allocation failure,
and sixteen byte-exact original SWFs. Two AGG launch failures passed after
restoring execute bits.

Исправлены NaN/Infinity для SWF4; исходный equals_swf4 добавлен к побайтным
эталонным проверкам. Незагруженные host значения сохраняются после GC/передачи.

## v0.179 — numeric global attributes / атрибуты NaN и Infinity

NaN/Infinity carry DONT_ENUM without DONT_DELETE, including unloaded host mode.
The attribute map is staged/published with descriptors and globals. Extended
global_numeric_version checks own/nonenumerable membership, transported flags,
explicit nondelete protection, clearing flags, enumeration, deletion and ordinary
data recreation after deletion/post-GC. [RU/EN details](GLOBAL_NUMERIC_VERSION.md).
Other global/version attribute masks and all roadmap stages remain open.
Evidence: AGG 340/Cairo 339 tests, seven focused checks each in Linux portable
and restricted heap/global ASan+UBSan profiles, sixteen byte-exact original SWFs.
Four AGG/two Cairo launch failures passed after restoring execute bits.

NaN/Infinity скрыты из перечисления, допускают удаление без DONT_DELETE;
проверены изменение flags, передача и обычное свойство после удаления.

## v0.180 — Flash UCS2 casing / регистр загруженных строк

Loaded String casing and CASEINSENSITIVE sorting use pinned Flash one-unit
mappings rather than Unicode scalar/context/expansion rules. Surrogates remain
unchanged; host Unicode 3.2 behavior is retained. Bundled upstream tables and
MIT license, plus an offline generator, reproduce the C++98 header.
[RU/EN details](STRING_LEGACY_CASE.md). Tests cover SWF4..8/host sharp-S, dotted I,
sigma, ligature, supplementary/lone surrogates, NUL, retained post-GC results and
dotted-I UNIQUESORT. A separate public-API SWF8 probe matched both upper/lower
outputs for all 65536 units against independently parsed pinned upstream data.
Property-name case, independent original Flash Player verification and all
roadmap stage completion states remain open.
Evidence: AGG 341/Cairo 340 tests, seventeen focused checks each in Linux portable
and restricted heap/global ASan+UBSan profiles, sixteen byte-exact original SWFs.
Five AGG launch failures passed after restoring execute bits.

Загруженные строки и сортировка используют Flash UCS2 mappings; выполнена
полная сверка диапазона 16-bit units с таблицей pinned Ruffle, без заявления
полной совместимости всех API или завершения стадии.

## v0.181 — borrowed String receiver / преобразование receiver String

Loaded String methods use AVM1 string coercion for non-boxed receivers instead
of host primitive/result conversion. Nonstring toString results use type labels
without valueOf fallback. Typed String and unloaded paths remain unchanged.
[RU/EN details](STRING_LEGACY_RECEIVER.md). SWF4..8 tests cover numeric/undefined/
Object/counted-NUL results, callback errors, exactly-once conversion, character
access/search/concat/split, post-GC casing, Function fallback and restored state.
Full method argument coercions, boxed overrides, separate function/clip versions
and all roadmap stages remain open.

Заимствованные строковые методы используют AVM1 string coercion без host
valueOf fallback; проверены пользовательские результаты и восстановление состояния.

Evidence for v0.181: AGG 342/Cairo 341 tests, five focused checks each in Linux
portable/restricted heap-global ASan+UBSan, sixteen byte-exact original SWFs.
Four AGG launch failures passed after restoring execute bits.

## v0.182 — signed String indices / знаковые индексы строк

Loaded character/portion/fromCharCode indices use AVM1 numeric coercion and
wrapping signed Int32. Substr uses a signed wrapping relative end; missing
portion arguments return undefined before receiver coercion. SWF5 nonnegative
out-of-range charCodeAt returns zero; negatives remain NaN. Host rules are
preserved. [RU/EN details](STRING_LEGACY_INDICES.md). Tests cover SWF4..8/host,
fractions/overflow/infinity, SWF6+ octal syntax, Object fallback, SWF5 boundaries,
negative substr count, empty arguments and restored state. Search/split argument
rules, boxed overrides and all roadmap stages remain open.
Evidence: AGG 343/Cairo 342 tests, six focused checks each in Linux portable and
restricted heap/global ASan+UBSan, sixteen byte-exact original SWFs. Five AGG
launch failures passed after restoring execute bits. The initial octal test
expectation was corrected to SWF6+; final fixtures pass in all four profiles.

Исправлены AVM1 ToInt32, исторический substr и charCodeAt SWF5; незагруженный
контракт сохранён, полнота String и завершение стадий не заявлены.

## v0.183 — String searches / поиск в строках

Loaded needle coercion and signed positions follow AVM1; missing needles return
undefined after receiver coercion. Undefined positions retain defaults, negative
reverse and too-large forward positions return -1, including empty needles.
NaN/infinities use zero rather than a reverse-end fallback. Host rules remain.
[RU/EN details](STRING_LEGACY_SEARCH.md). SWF4..8/host tests cover missing/undefined/
Object needles, receiver ordering/errors, exceptional/wrapping positions and
restored state. Split limits, boxed overrides and all roadmap stages remain open.
Evidence: AGG 344/Cairo 343 tests, seven focused checks each in Linux portable
and restricted heap/global ASan+UBSan, sixteen byte-exact original SWFs.

Исправлены преобразования и границы поиска; проверен вызов receiver даже при
отсутствии needle, включая ошибку пользовательской функции.

## v0.184 — loaded String.split / разделитель и limit

Loaded split uses signed AVM1 limits clamped at zero and versioned delimiter
coercion. SWF5 defaults missing delimiters to comma and treats empty delimiters
as whole-string requests. Absent-effective-delimiter output ignores limit.
Host rules remain unchanged. [RU/EN details](STRING_LEGACY_SPLIT.md).
SWF4..8/host tests cover default/empty/undefined delimiters, signed/wrapping limits,
boolean/Object coercions, limit-before-delimiter ordering/errors and restored
state. The 65536-part cap, boxed overrides and all roadmap stages remain open.
Evidence: AGG 345/Cairo 344 tests, eight focused checks each in Linux portable
and restricted heap/global ASan+UBSan, sixteen byte-exact original SWFs. Three
AGG launch failures passed after restoring execute bits.

Исправлены предел и исторические правила SWF5; преобразование delimiter не
пропускается при limit 0, включая пользовательские ошибки.

## v0.185 — String function/constructor/concat / преобразования String

Loaded String calls, construction and concat arguments share AVM1 string coercion
with SWF4 boolean and SWF4..6 undefined rules and Object type-label fallback.
Missing constructor/function arguments remain empty; concat captures the receiver
before converting arguments sequentially. Host behavior is preserved.
[RU/EN details](STRING_LEGACY_CONVERSION.md). SWF4..8/host tests cover all three
paths, undefined/boolean/Object, exactly-once callbacks, missing inputs, NUL results
after traced GC, callback errors and restored state. Boxed overrides, separate
function/clip versions and all roadmap stages remain open.
Evidence: AGG 346/Cairo 345 tests, eleven focused checks each in Linux portable
and restricted heap/global ASan+UBSan, sixteen byte-exact original SWFs. Two AGG
launch failures passed after restoring execute bits.

Функция, конструктор и concat используют единое AVM1 преобразование аргументов;
проверены результаты, callback ошибки и сохранение строк с NUL после GC.

## v0.186 — borrowed String value methods / valueOf и toString

Loaded String value methods return undefined for non-String receivers without
coercion. Boxed receivers return raw counted values regardless of instance method
overrides. Invalid owners/corrupt String state and unloaded guards are preserved.
[RU/EN details](STRING_LEGACY_VALUE.md). SWF4..8/host tests cover Object/Number/
Boolean/Array/Function receivers, trap conversions, both methods, overridden NUL
values, traced GC and restored state. Full boxed coercion/prototype/case rules
and all roadmap stages remain open.

Borrowed value methods для не-String больше не возвращают INVALID_ARGUMENT
в загруженном режиме; проверены отсутствие преобразований и raw boxed value.

Evidence for v0.186: AGG 347/Cairo 346 tests, twelve focused checks each in Linux
portable/restricted heap-global ASan+UBSan, sixteen byte-exact original SWFs.
Two AGG launch failures passed after restoring execute bits.

## v0.187 — own boxed String length / собственное length

Loaded String construction defines own writable UTF16-count length data with
DONT_ENUM | DONT_DELETE instead of a computed getter. Public length does not
alter stored text or methods; READ_ONLY protects the data. Unloaded construction
and existing graph/ABI layouts are preserved. [RU/EN details](STRING_LEGACY_LENGTH.md).
SWF4..8/host tests cover installation-before-load, flags, numeric/readonly/Object
writes, text independence, cycles/NUL through traced GC/channel transfer, aliasing,
nondelete protection and own deletion. Prototype length, host-before-load instances,
boxed overrides and all roadmap stages remain open.

Собственное length загруженного boxed String стало data property; проверены
защита flags и независимые текст/данные после GC и передачи.

Evidence for v0.187: AGG 348/Cairo 347 tests, fourteen focused checks each in Linux
portable/restricted heap-global ASan+UBSan, sixteen byte-exact original SWFs.
Four AGG launch failures passed after restoring execute bits.

## v0.188 — generic String prototype / обычный Object прототип

Loaded String prototypes are ordinary Objects without native text/length.
Untouched host prototypes transition on successful SWF loading after allocating
lookups, before allocation-free SWF publication. Identity/user properties persist;
invalid loads and explicitly replaced/customized length shapes are preserved.
Validation accepts both layouts; wire/ABI versions are unchanged.
[RU/EN details](STRING_LEGACY_PROTOTYPE.md). SWF4..8 tests cover installation
order, invalid SWFs, identity/NUL marker, missing length/value methods/casing,
GC/channel/GC, restored constructor alias and String construction. Customized
overrides, pre-load host instances, property case and all stages remain open.

Исправлен native тип String.prototype и переход стандартного host прототипа
при загрузке SWF; сохранены identity, свойства и alias восстановленного класса.

Evidence for v0.188: AGG 349/Cairo 348 tests, seventeen focused checks each in Linux
portable/restricted heap-global ASan+UBSan, sixteen byte-exact original SWFs.
Three AGG launch failures passed after restoring execute bits.

## v0.189 — String load allocation failures / отказы памяти при загрузке

No VM implementation changes. The new allocation test sweeps C++ new/new[]
failures through SWF decoding and String prototype activation, preserving old
state on OOM, then retrying successfully. Identity/NUL marker, traced GC,
validation/root/depth state and balanced C++ allocations pass in AGG, Cairo,
Linux portable and restricted heap/global ASan+UBSan profiles. Last full VM
validation remains v0.188: AGG 349/Cairo 348 and sixteen original SWFs. C malloc
failure coverage and all roadmap stage completion states remain open.
[RU/EN details](STRING_LEGACY_PROTOTYPE.md).

Проверены границы C++ allocation, отсутствие частичной активации при OOM и
успешный retry того же контекста. Код VM не изменялся; все стадии открыты.

## v0.190 — borrowed numeric value methods / Number и Boolean

Loaded numeric valueOf/toString return undefined for wrong native receiver types
without evaluating receiver conversions or Number radix. Typed stored data,
invalid-owner/corrupt-state checks and unloaded guards are preserved.
[RU/EN details](NUMERIC_LEGACY_VALUE.md). Tests cover SWF4..8/host multiple receiver
types, trap conversion/radix methods, both projections, valid overridden values,
traced GC and restored state. Prototype layouts, full radix semantics, separate
function/clip versions and all roadmap stages remain open.

Числовые borrowed value methods не преобразуют receiver другого типа;
проверены undefined, отсутствие вызовов radix и сохранение boxed data.

Evidence for v0.190: AGG 351/Cairo 350 tests, six focused checks each in Linux
portable/restricted heap-global ASan+UBSan, sixteen byte-exact original SWFs.
Three AGG launch failures passed after restoring execute bits.

## v0.191 — Number radix selection / выбор основания

Loaded Number.toString uses AVM1 radix coercion, truncates valid bases and falls
back to decimal for invalid values without wrapping. Unloaded guards remain.
[RU/EN details](NUMBER_LEGACY_RADIX.md). Tests cover SWF4–8/host, invalid and
fractional bases, octal strings, callback counts/errors and restored state.
Nondecimal formatting limitations and all roadmap stages remain open.

В загруженном SWF исправлены выбор десятичной системы при недопустимом radix
и version-dependent преобразование аргумента; ошибки callback сохраняются.

Evidence: AGG 352/Cairo 351 full tests; three focused checks each in Linux
portable and restricted heap/global ASan+UBSan (no stack/leak coverage);
sixteen byte-exact original SWFs. No launch failures in these runs.

## v0.192 — Boolean versioned conversion / преобразования по версии

Boolean function/constructor and AVM1 branches share truth conversion: numeric
strings in SWF4–6, nonempty strings in SWF7–8, objects true without callbacks.
Loaded Boolean() returns undefined; new Boolean() stores false. Host behavior
is preserved. [RU/EN details](BOOLEAN_LEGACY_CONVERSION.md). Tests cover missing
arguments, strings, null/undefined, NaN/Infinity, trap object conversions and GC.
Prototype layouts, clip/function versions and all roadmap stages remain open.

Исправлены version-dependent строки и различие function/constructor без
аргументов; правила truth conversion объединены с интерпретатором.

Evidence: AGG 353/Cairo 352 full tests, six focused checks each in Linux portable
and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen byte-exact
original SWFs. Four AGG launch failures passed after restoring execute bits.

## v0.193 — Number function/constructor / числовые преобразования

Loaded Number() and new Number() use the shared AVM1 numeric conversion rather
than host fallback. Missing/undefined arguments, octal strings and object-valued
valueOf results follow loaded versions; callback errors propagate. Host behavior
is preserved. [RU/EN details](NUMBER_LEGACY_CONVERSION.md). Tests cover both entry
points, SWF4–8/host, callback counts/errors, traced GC and restored state.
Prototype layouts, function/clip versions and all roadmap stages remain open.

Исправлены Number function/constructor: общий AVM1 helper сохраняет различия
SWF4–8 и не запускает лишний host toString после object-valued valueOf.

Evidence: AGG 354/Cairo 353 full tests, five focused checks each in Linux portable
and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen byte-exact
original SWFs. Four AGG and one Cairo launch failures passed after restoring
execute bits.

## v0.194 — Math operands and arity / аргументы Math

Loaded Math methods coerce the first two arguments in order even for unary
operations/random, ignore later arguments and apply SWF4–6 arity checks.
min/max use two operands; numeric coercion is versioned. Host Math and separate
global predicates retain their previous behavior. [RU/EN details](MATH_LEGACY_ARGUMENTS.md).
Tests cover callback order/counts/errors, unchanged random state after failure,
ignored third operands, min/max, missing/undefined operands and octal strings.
Random distribution, exact numeric rounding, metadata and all stages remain open.

Исправлены первые два аргумента, отсутствие лишних callbacks, min/max и arity
старых SWF. Ошибка random сохраняет предыдущее состояние генератора.

Evidence: AGG 355/Cairo 354 full tests, four focused checks each in Linux portable
and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen byte-exact
original SWFs. Three AGG and three Cairo launch failures passed after restoring
execute bits. The final expanded Math fixture passed separately in all profiles.

## v0.195 — numeric predicates / isNaN и isFinite

Loaded isNaN/isFinite coerce supplied arguments with AVM1 rules, preserving
versioned undefined/object-valued valueOf results without host string fallback.
Missing-argument results and unloaded host behavior remain unchanged. Callback
errors propagate. [RU/EN details](NUMERIC_LEGACY_PREDICATES.md). Tests cover both
functions, SWF4–8/host, missing/undefined operands, callbacks/errors and restored
state. Property metadata, function/clip versions and all stages remain open.

Исправлены преобразования переданного аргумента isNaN/isFinite; отсутствие
аргумента сохраняет отдельное поведение, callback errors не теряются.

Evidence: AGG 356/Cairo 355 full tests, five focused checks each in Linux portable
and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen byte-exact
original SWFs. Four AGG launch failures passed after restoring execute bits.

## v0.196 — ordinary numeric prototypes / прототипы без boxed data

Loaded Number/Boolean prototypes are ordinary objects; value methods return
undefined. Installation after load creates that layout; load after installation
preserves identity/properties and atomically activates unchanged host layouts.
Number/Boolean preparation precedes String commit, leaving no allocating step
after any mutation. Validation accepts both layouts. Graph/API versions remain.
[RU/EN details](NUMERIC_LEGACY_PROTOTYPE.md). Tests cover installation order,
invalid loads, old instances, NUL marker, GC/channel/GC, constructor aliases and
joint allocation-failure recovery/balanced allocations. Array/other prototypes,
customized native layouts, C malloc failures and all stages remain open.

Исправлены Number.prototype/Boolean.prototype и совместная активация примитивных
прототипов без частичных изменений при OOM; boxed экземпляры сохраняются.

Evidence: AGG 357/Cairo 356 full tests, five focused checks each in Linux portable
and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen byte-exact
original SWFs. No launch failures in the full runs.

## v0.197 — ordinary Array prototype / прототип Array

Loaded Array.prototype is ordinary Object without native length. Both install
orders preserve identity/methods/properties and the cached result prototype;
existing Arrays remain native. Generic push creates ordinary writable length.
Array preparation joins the atomic primitive activation, with retained keys
for allocation-free commit. [RU/EN details](ARRAY_LEGACY_PROTOTYPE.md). Tests cover
invalid loads, NUL marker, old instances, slice results, GC/channel/GC, restored
class construction and joint OOM recovery/allocation balance. Customized layouts,
other prototypes, C malloc failures and all roadmap stages remain open.

Исправлены Array.prototype и его совместная активация без native length;
проверены методы generic объекта и прототипы результата slice.

Evidence: AGG 358/Cairo 357 full tests, thirty-two focused checks each in Linux
portable and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen
byte-exact original SWFs. One AGG and two Cairo launch failures passed after
restoring execute bits.

## v0.198 — ordinary Date prototype and method arguments / Date

Loaded Date prototype is ordinary Object without timestamp, with both installation
orders and atomic joint activation. Instance methods coerce at most seven operands
before checking the receiver, stopping at undefined; other native types return
undefined and errors propagate. Existing timestamp engine receives numeric
projections, retaining unloaded behavior and callback/wire IDs.
[RU/EN details](DATE_LEGACY_PROTOTYPE.md). Tests cover old instances, wrong/valid
receivers, callbacks/limits/errors, preserved timestamp after failed setTime,
versioned strings, GC/channel/GC, class aliases and joint OOM recovery.
Constructor/UTC coercion, Date() global semantics, calendar fidelity, customized
layouts and all roadmap stages remain open.

Исправлены Date.prototype и порядок аргументов instance methods; getter также
преобразует аргументы, ошибка setter сохраняет старое timestamp.

Evidence: AGG 359/Cairo 358 full tests, five focused checks each in Linux portable
and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen byte-exact
original SWFs. Two Cairo launch failures passed after restoring execute bits.

## v0.199 — Date constructor/UTC operands / конструктор и UTC

Loaded Date construction/UTC share the seven-value AVM1 operand prefix, stopping
at undefined and avoiding repeat callbacks. UTC with fewer than two projected
operands returns undefined; empty construction selects current time. Callback
errors propagate. Host behavior and callback/wire IDs remain unchanged.
[RU/EN details](DATE_LEGACY_CONVERSION.md). Tests cover both paths, cutoff/counts,
numeric references, missing/undefined/ignored errors, octal timestamps, current
time selection, errors and GC/channel restored class calls/construction.
Date() global semantics, precise time/calendar behavior and all stages remain open.

Конструктор Date и UTC приведены к общей обработке аргументов; восстановленный
класс сохраняет distinct вызов UTC и создание native экземпляра.

Evidence: AGG 360/Cairo 359 full tests, five focused checks each in Linux portable
and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen byte-exact
original SWFs. Three AGG launch failures passed after restoring execute bits.

## v0.200 — Date function vs constructor / обычный вызов Date

Loaded Date() returns local-time text and ignores arguments; construction remains
separate. Unloaded host fallback is retained. Staged function registration selects
the class invocable callback separately; new stable callback 752 transports the
captured class while 751 remains construction. Graph/API formats are unchanged.
[RU/EN details](DATE_LEGACY_CALL.md). Tests cover host/SWF4–8, trap arguments,
direct class invocation, AVM1 CallFunction/NewObject, retained strings after
traced GC and GC/channel restored call/construct paths. Exact text/calendar/
clock fidelity, remaining Date semantics and all stages remain open.

Исправлен Date() в загруженном SWF: строка текущего времени без coercion;
проверено отдельное создание native Date и перенос обоих callback.

Evidence: AGG 361/Cairo 360 full tests, six focused checks each in Linux portable
and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen byte-exact
original SWFs. One AGG launch failure passed after restoring execute bits.

## v0.201 — fractional Date state and text / дробные Date

Loaded single-timestamp construction retains finite bounded fractions; setTime
floors negative/positive fractions after its range guard. Loaded text uses an
unpadded day. Host truncation/spelling remain. Graph decoder accepts bounded
fractional Date states while retaining NaN/type/range validation and wire layout.
[RU/EN details](DATE_LEGACY_FRACTIONAL.md). Tests cover constructor/setter differences,
GC/channel preservation, local day spelling, nonfinite/range setters, CRC-valid
invalid Date records with rollback and wrong-state encoder rejection. Constructor
unbounded state, calendar/version fields, exact Player comparison and all stages
remain open.

Исправлены дробный bounded timestamp, отрицательное округление setTime и день
в строке Date; перенос не отклоняет допустимое дробное native состояние.

Evidence: AGG 362/Cairo 361 full tests, ten focused checks each in Linux portable
and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen byte-exact
original SWFs. Two AGG and two Cairo launch failures passed after restoring
execute bits. Expanded invalid-Date fixture passed separately in all profiles.

## v0.202 — fractional Date field projections / поля Date

Loaded millisecond getters truncate signed remainders before normalization;
hours use the half-millisecond boundary projection, shared with local Date text.
Timestamp data and unloaded behavior remain unchanged. [RU/EN details](DATE_LEGACY_FIELDS.md).
Tests cover SWF4–8 exact UTC fractions/hour/day boundaries, positive zero,
integer local milliseconds and hour/text consistency. Original Date SWF has
header 17 and is excluded unchanged from the SWF≤8 corpus; source and its 5.5-ms
output support the projection rules. Actual Player boundary verification,
calendar setters/version arithmetic, timezone fidelity and all stages stay open.

Исправлены целые milliseconds и историческая граница hours; первоначальное
ожидание равенства local/UTC milliseconds заменено корректной проверкой диапазона.

Evidence: AGG 363/Cairo 362 full tests, eight focused checks each in Linux portable
and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen byte-exact
original SWFs. No launch failures in the full runs.

## v0.203 — Date property attributes / атрибуты Date

Loaded Date prototype methods use flags 3; UTC uses readonly/nondelete flags 7.
Shared installation supplies only missing method flags, preserving module-staged
metadata. Loading after installation prepares Date attribute snapshots before
any primitive mutation; nondefault custom flags/descriptors/replaced values
remain. Commit swaps maps without allocation. [RU/EN details](DATE_LEGACY_ATTRIBUTES.md).
Tests cover installation order, host defaults, custom flags, writable prototype
methods/delete guards, UTC writes/deletes/calls, GC/channel and OOM preserving
old flags before retry. Other builtin metadata and all stages remain open.

Исправлены Date flags и общий этап, перезаписывавший staged metadata. Уточнён
host default UTC: 1. Проверены snapshot commit и сохранение пользовательских flags.

Evidence: AGG 364/Cairo 363 full tests, nine focused checks each in Linux portable
and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen byte-exact
original SWFs. Three AGG launch failures passed after restoring execute bits.

## v0.204 — numeric method/constant flags / Number и Boolean flags

Loaded Number/Boolean methods use flags 3; canonical Number constants use
readonly/nondelete flags 7. Both installation orders stage flags atomically;
nondefault attributes/descriptors and changed constants remain. Commit swaps
prepared maps without allocating. [RU/EN details](NUMERIC_LEGACY_ATTRIBUTES.md).
Tests cover host defaults, writable protected methods, five constants, NaN
write/delete guards, changed MAX_VALUE, nondefault MIN_VALUE flags, GC/channel
and OOM preserving old flags before retry. Other metadata and all stages stay open.

Исправлены Number/Boolean metadata и canonical constants. No-op установка
нулевого default не считается отличающимся пользовательским состоянием.

Evidence: AGG 365/Cairo 364 full tests, ten focused checks each in Linux portable
and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen byte-exact
original SWFs. Two AGG and two Cairo launch failures passed after restoring
execute bits.

## v0.205 — base/String native method flags / Object, Array, String

Loaded Object/Array/String methods use flags 3; registerClass uses 7 and writable
fromCharCode uses 3. Both installation orders prepare defaults atomically,
preserving changed flags/descriptors/data; Object commit swaps attributes and
Array/String retain ordinary-layout activation. [RU/EN details](BASE_LEGACY_ATTRIBUTES.md).
Tests cover writes/delete guards/static protection, installation order/custom
flags, GC/channel and joint OOM preserving old base/String flags before retry.
Version availability, raw __proto__, other metadata and all stages remain open.

Исправлены attributes уже установленных methods и static entries без изменения
availability по версии; shared helper меняет только canonical default slots.

Evidence: AGG 366/Cairo 365 full tests, thirty-seven focused checks each in Linux
portable and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen
byte-exact original SWFs. Two Cairo focused and one Cairo full launch failures
passed after restoring execute bits.

## v0.206 — Object locale projection / Object.toLocaleString

Loaded toLocaleString projects its receiver through AVM1 instead of the old
ordinary-string alias; operands are ignored. Selected toString runs once without
operands, counted strings/type labels/errors follow coercion and recursion
restores state. Borrowed Object.toString recognizes functions. Callback 627 is
new; legacy 611/612 retain the ordinary string callback. [RU/EN details](OBJECT_LEGACY_LOCALE.md).
Tests cover host/SWF4–8, NUL, nonstring returns, errors, noncallable method data,
function receiver, GC/graph callback restoration, recursion and legacy IDs.
Raw __proto__, case/version availability and all stages remain open.

Исправлен существовавший alias locale method, а не добавлен отсутствующий API;
проверены coercion, исключения и bounded recursion без утраты callback identity.

Evidence: AGG 367/Cairo 366 full tests, six focused checks each in Linux portable
and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen byte-exact
original SWFs. Five AGG and seven Cairo launch/permission failures (including
two dependent process checks) passed after restoring execute bits.

## v0.207 — Array locale inheritance / locale method Array

Loaded Array prototype inherits Object locale projection rather than an own join
alias; call operands are ignored and current toString handles receiver conversion.
Canonical host alias/cache removal is staged before mutation; retained join
Function references stay callable and custom shapes remain. Prototype-free
results use locale projection directly. [RU/EN details](ARRAY_LEGACY_LOCALE.md).
Tests cover own shape, cache removal, old references, ignored separators, NUL/
nonstring/error callbacks, GC/channel, bare results, custom flags/data and joint
OOM alias preservation/retry. Raw __proto__, case/version visibility and all
roadmap stages remain open.

Исправлено наследование Array.toLocaleString; сохранены host alias и явные
пользовательские изменения, а кеш штатного alias удаляется без allocation.

Evidence: AGG 368/Cairo 367 full tests, seven focused checks each in Linux portable
and restricted heap/global ASan+UBSan (no stack/leak coverage), sixteen byte-exact
original SWFs. Expanded custom-shape fixture passed separately in all profiles;
no launch failures in the full runs.


## v0.232 — blank class sprites and super text

Class-only DefineSprite streams may declare blank frames while containing only
End tags. Their declared duration is retained through GC and graph transfer;
partially populated timelines still reject mismatched frame counts. Callable
super facades use Object text instead of Function text when Object.toString
formats them. The unchanged pinned function_suppress_and_preload SWF now passes
with byte-exact output, zero exit and empty stderr: selected corpus 18/22.
Remaining probes: object_prototypes, this_swf5/6/7 (ActionWith unsupported).
Linux AGG and Cairo each pass 433 tests after retrying environment execute-bit
launch failures; five focused heap/global ASan+UBSan checks pass. Stack and leak
instrumentation remain unavailable in this environment. All roadmap stages
remain open; JIT and non-Linux execution are not claimed.


## v0.237 — current AVM1 checkpoints

| Part | Status | Evidence and limits |
| --- | --- | --- |
| Loaded named-call this and intrinsic prototype edges | Tested | AVM1_THIS_BINDING.md, OBJECT_RAW_PROTOTYPE.md; general property casing remains open. |
| Retained With scopes and definition clips | Tested | AVM1_WITH_SCOPE.md, AVM1_FUNCTION_BASE_CLIP.md; removed/readded clip references remain open. |
| Missing register destinations | Tested in focused fixtures | AVM1_REGISTER_MISSES.md; global-register persistence/private count contract remain open. |
| Original SWF corpus | Tested for 23 cases through v0.236 | Unmodified SWF<=8 files and byte-exact trace comparison; not complete AVM1 coverage. |
| JIT and cross-platform acceptance | Open | Common C execution services/native-body ABI exist; all requested backends and non-Linux runtime acceptance remain open. |

Все девять стадий остаются открытыми. Эти контрольные точки уточняют проверенные
части, но не заменяют полную приёмку роудмапа.


## v0.238 — context-global register values

Loaded legacy and zero-private-bank functions now share context-owned registers,
including prepared native bodies. AVM1_GLOBAL_REGISTERS.md documents C89 value
access, owned strings, GC roots and context isolation. Private count boundaries
and broader historical register semantics remain open.

Общие регистры сохраняются между активациями и доступны через C-слой. Данные
принадлежат контексту; GC и отказы памяти проверяются вместе с новой службой.
Полная семантика частных наборов и общая приёмка роудмапа остаются открытыми.


## v0.239 — loaded private register span

Loaded Function2 now allocates its declared count exactly, including slot zero.
AVM1_PRIVATE_REGISTER_COUNT.md records boundary fixtures and the distinction
between private misses and zero-bank global fallback. Older statements about an
open private-count contract are superseded for these checked loaded cases.

Границы частного набора проверяются на числе ячеек 0, 1, 2 и 255. Это уточнение
проверенных регистровых правил, а не завершение стадии AVM1.

## v0.240 — shared method invocation service

CallMethod/NewMethod now share a value-based C89 service with future generated
bodies. See [EXECUTION_CALL_METHOD.md](EXECUTION_CALL_METHOD.md) for dispatch,
GC, allocation checks and retained compatibility limitations.

Вызов метода и создание через метод вынесены в общий C-слой. Все девять
стадий роудмапа остаются открытыми.

## v0.241 — loaded method-name values

Loaded method names use version-aware string coercion and distinguish null from
undefined. Nullish NewMethod receivers and nonobject constructor members return
undefined. [AVM1_METHOD_NAME_VALUES.md](AVM1_METHOD_NAME_VALUES.md) records
callback/GC/exception checks and remaining dispatch/count limitations.

Проверены значения имён методов для SWF4–8 и исполнение преобразования имени
через подготовленное нативное тело; общая совместимость AVM1 остаётся открытой.

## v0.242 — deletion, legacy comparison and logical C services

Interpreter and future generated bodies share value-based deletion, old numeric
comparison and logical operations. See [EXECUTION_VALUE_OPERATIONS.md](EXECUTION_VALUE_OPERATIONS.md)
for conversion order, roots, C89 checks and remaining scope/casing limitations.

Крупные ветви удалены из основного цикла; байткод и стек остаются в адаптере,
а семантика доступна через общий C-интерфейс. Девять стадий остаются открытыми.

## v0.243 — coercible method argument counts

CallMethod/NewMethod use a rooted C89 count service, unsigned truncation/wrapping
and available-value clipping. [AVM1_METHOD_ARGUMENT_COUNT.md](AVM1_METHOD_ARGUMENT_COUNT.md)
records bounds, callback/failure checks and the still-open other call variants.

Для SWF4–8 проверяется преобразование счётчика и нехватка значений без чрезмерного
выделения памяти. Это уточнение вызовов методов, не завершение стадии AVM1.

## v0.244 — named call/constructor counts

CallFunction and loaded NewObject share the rooted C count-conversion service.
[AVM1_NAMED_ARGUMENT_COUNT.md](AVM1_NAMED_ARGUMENT_COUNT.md) records checked
SWF4–8 cases, retained unloaded-host bounds and open name/dispatch policies.

Подключены оставшиеся именованные виды вызовов к преобразованию счётчика;
это проверенная часть стадии 2, не закрытие общей приёмки.

## v0.245 — shared string coercion and named-call names

Loaded named calls/constructors, method names and ToString share the C89
string-conversion service. [AVM1_NAMED_NAME_VALUES.md](AVM1_NAMED_NAME_VALUES.md)
records callback order, result ownership, GC/exception checks and open lookup policy.

Преобразование имени выполняется до счётчика, а полученная строка удерживается
до дальнейших callbacks. Это частичная проверка стадии 2; JIT ещё отсутствует.

## v0.246 — resolved named-call C dispatch

CallFunction/NewObject share a C89 dispatcher taking resolved values and binding
presence. [EXECUTION_RESOLVED_CALL.md](EXECUTION_RESOLVED_CALL.md) records roots,
constructor bounds, fallback checks and unchanged compatibility limitations.

Поиск области видимости отделён от общего вызова; стек/байткод не входят в ABI.

## v0.247 — source archive reproducibility

A reusable source/history export script replaces host-state-dependent ad hoc ZIP
packing. See [SOURCE_ARCHIVE.md](SOURCE_ARCHIVE.md) for reproducibility evidence,
reachable-history scope and remaining cross-toolchain/platform limits. Runtime
compatibility and all nine roadmap stages remain at their open v0.246 status.

## v0.248 — encoded operand/framing macro names

[ENCODED_OPERAND_CONSTANTS.md](ENCODED_OPERAND_CONSTANTS.md) records documented
uppercase widths/sign encodings/SWF framing constants replacing numeric literals.
Runtime compatibility and all roadmap-stage acceptance states remain unchanged.

## v0.249 — archive Git object-format configuration

The source exporter preserves SHA-1/SHA-256 repository configuration. Two-export
identity, extracted HEAD/object format and fsck checks cover the SHA-256 correction;
project SHA-1 exports retain reproducibility. Runtime evidence remains v0.248:
454 AGG/Cairo tests per profile, 23 original traces per profile, seven focused
heap/global ASan+UBSan checks. No roadmap stage is closed by this packaging fix.

## v0.250 — unqualified Delete2 and C scope deletion

Previously unsupported Delete2 now handles simple scoped names and Boolean
results. [AVM1_DELETE2.md](AVM1_DELETE2.md) records getter-free shadowing,
GC/allocation/exception checks and the still-unsupported qualified path cases.

Добавлена проверенная часть удаления переменных; все стадии остаются открытыми.

## v0.251 — qualified Delete2 and rooted script getters

Delete2 handles dot/colon object-member chains through a C89 value service.
[AVM1_DELETE2_PATH.md](AVM1_DELETE2_PATH.md) records traversal roots, trusted getter
GC entry, preserved host barriers and still-open display-path/scope retry cases.

Добавлены составные имена и корни GC при обходе; полная совместимость путей
и все стадии роудмапа остаются открытыми.

Expanded reference evidence at v0.251: 24/25 original SWF<=8 probes match.
The delete SWF7 uses its upstream num_frames=3 policy. The remaining
prototype_delete SWF8 mismatch is MovieClip.prototype string projection and stays
open; no file/header/oracle is changed to bypass it. Upstream delete2 SWF16 and
global_proto_decls_delete SWF15 are preserved but outside the accepted version set.

## v0.252 — MovieClip class-prototype string projection

The retained builtin prototype follows Object text/custom toString policy while
real clips remain display references. [MOVIECLIP_CLASS_PROTOTYPE_TEXT.md](MOVIECLIP_CLASS_PROTOTYPE_TEXT.md)
records marker ownership, GC/channel checks and unchanged/open type/display policy.
The earlier prototype_delete trace mismatch is addressed without modifying its oracle.

Current expanded oracle checkpoint: 25/25 unchanged SWF<=8 probes match on both
AGG and Cairo. The new delete probe uses three ticks as declared by its upstream
configuration; prototype_delete now has exact text, zero exit and empty stderr.

## v0.253 — trusted script setter collector entry

Prepared native script setters may collect under the known rooted addProperty
bridge. [SCRIPT_SETTER_COLLECTOR.md](SCRIPT_SETTER_COLLECTOR.md) records copied
arguments, descriptor/owner retention, preserved C barriers and fault restoration.

Проверена ещё одна часть корней GC и повторного использования нативных тел;
это не завершение общей приёмки GC, JIT или платформ.

## v0.254 — primitive conversion C services

Number/Integer, Boolean and TypeOf handlers expose common C89 value interfaces.
[EXECUTION_CONVERSIONS.md](EXECUTION_CONVERSIONS.md) records version policies,
integer zero/wrapping, callback roots and retained type-classification limitations.

Интерпретатор и будущий JIT используют одни преобразования; это часть
декомпозиции, а не реализация генератора машинного кода.

### v0.255 — explicit-base display deletion

[`fvm_exec_delete_path`](../include/flashvm/execution.h#L495) resolves slash-containing prefixes through the shared
MovieClip resolver and deletes a counted final member without reading it.
[DELETE_DISPLAY_PATH.md](DELETE_DISPLAY_PATH.md) records tests and the remaining
interpreter lexical-scope/path-selection boundary. Display resolver constants are
named/documented. Общая служба расширена; полная семантика Delete2 ещё открыта.

### v0.256 — scoped Delete2 display paths

[SCOPED_TARGET_PATHS.md](SCOPED_TARGET_PATHS.md) records a common C89 complete-path
retry service and interpreter integration for slash-containing Delete2 prefixes.
Explicit display root/this inputs preserve target/receiver independence and roots.
This supersedes v0.255's slash-prefix rejection in Delete2. Non-slash Delete2 and
general GetVariable/SetVariable retain documented limitations. Поиск внешних
областей подключён для этого подмножества путей; полной совместимости ещё нет.

### v0.257 — shared Delete2 and final-member presence

[DELETE_REFERENCE.md](DELETE_REFERENCE.md) documents the single C89 Delete2
handler and scoped-member read service. Presence is distinct from undefined/null/
primitive values, preventing an incorrect outer deletion. Versioned two-step
reference parsing supersedes v0.256's broader direct-path interpretation; SWF4
literal dotted prefixes and SWF5+ slash cases have explicit fixtures. General
variable lookup and historical casing/this-cell rules remain open. Обработчик
вынесен из цикла; полная совместимость AVM1 и готовность JIT не заявляются.

### v0.258 — shared GetVariable path phase

[VARIABLE_PATH_PHASE.md](VARIABLE_PATH_PHASE.md) records C89 qualified/slash
reference resolution shared by counted interpreter reads and Delete2 owner reads.
Simple/literal fallback preserves previous binding lookup; presence, aliasing,
versioned separators, GC and allocation behavior have focused fixtures. Common
syntax/bounds use FVM_REFERENCE_PATH_* macros. SetVariable/named CallFunction and
full legacy case semantics remain open. Общий разбор подключён к чтению, но вся
семантика областей/переменных и стадии 1–9 ещё не завершены.

### v0.259 — getter-free shared variable assignment

[VARIABLE_ASSIGNMENT.md](VARIABLE_ASSIGNMENT.md) documents C89 SetVariable
assignment, managed lexical binding selection without old-value getters, scoped
qualified writes and rooted setter callbacks. Bare slash names remain literal;
empty names are ignored. Version/path/With/setter/GC/OOM fixtures accompany it.
Implicit-this mutation, full legacy casing/removed-target behavior and complete
AVM1 conformance remain open. Присваивание вынесено из цикла; стадии 1–9 открыты.

### v0.260 — plain variable lookup and captured With receiver

[VARIABLE_LOOKUP.md](VARIABLE_LOOKUP.md) documents the C89 plain-name/read receiver
service and compatible scope lookup facade. Capturing With class before getters
fixes receiver selection after scope-chain detachment and GC; direct C and nested
interpreter fixtures cover it. Versioned this spelling, undefined presence and
error/OOM root restoration are exercised. Full this-cell/casing/qualified-call and
removed-target equivalence remain open. Основной поиск вынесен из интерпретатора;
все девять стадий остаются открытыми.

### v0.261 — persistent loaded catch assignment

[LOADED_CATCH_ASSIGNMENT.md](LOADED_CATCH_ASSIGNMENT.md) records loaded named
catch binding through common variable writes, persistent local/With/global and
qualified assignments, rooted setter GC and binding-error propagation. Host-mode
temporary restoration remains separate. The external corpus gains unchanged SWF8
catch_references_registers; SWF15 Try originals stay excluded. Source-based
fixtures do not claim full Flash conformance. this-cell/encoding/base-target and
all roadmap gates remain open. Присваивание catch уточнено по версии исполнения.

### v0.262 — shared declarations and With-aware function publication

[VARIABLE_DECLARATIONS.md](VARIABLE_DECLARATIONS.md) records C89 initialized/
uninitialized declaration and named function binding over managed activation inputs.
Own/inherited With distinctions, top-level qualified names, existing undefined,
rooted coercion/new-function setters and OOM publication are exercised. Host own-
data declarations remain separate. Complete local prototype/casing, cached named-
call fallback and qualified-call receivers remain open. Объявления вынесены в
общую службу; полный AVM1, JIT и все стадии роудмапа ещё не завершены.

### v0.263 — scoped named calls and defining-method ownership

[CALL_FUNCTION_PATHS.md](CALL_FUNCTION_PATHS.md) records the common C89 named-call
service, qualified receiver/prototype selection and loaded undefined results for
missing or noncallable names. Deleted script-cache entries no longer resurrect
functions in loaded calls. Host fallback remains compatible. Direct C, interpreter,
GC, exception, inherited-super and allocator fixtures cover the implemented paths.
Full virtual-super lookup, metatable/scope equivalence and all roadmap stages
remain open. Вызовы по составным именам вынесены в общий C-слой.

### v0.264 — scoped literal construction and prototype-getter root

[NEW_OBJECT_NAMES.md](NEW_OBJECT_NAMES.md) records the common C89 named constructor
service, literal loaded scope lookup and undefined nonconstructor results. Host
qualified/native registry behavior remains separate. A reproduced ASan use-after-
free during a script constructor's prototype getter is fixed by retaining the
fresh instance until invocation. C89/interpreter, GC, thrown-body and allocator
fixtures exercise the supported branches. Full boxing/scope/encoding and all
roadmap gates remain open. Конструктор и промежуточный экземпляр защищены от GC.

### v0.265 — common string length and character services

[STRING_CHARACTER_SERVICES.md](STRING_CHARACTER_SERVICES.md) records three C89
unary services and their ordinary/multibyte action adapters. NUL/surrogate/Uint16
behavior, aliases, coercion-GC/exception and allocation restoration are exercised;
root layouts, substring origin and Unicode bounds use documented macros. The
loaded SWF4–5 ASCII-only restriction is preserved: historical byte/locale details
remain open. Candidate string_ops_swf6 is actually SWF15 and is excluded without
header/oracle edits. Все стадии 1–9 остаются открытыми.

### v0.266 — named WTF-8/UTF-16 representation constants

[STRING_CODEC_CONSTANTS.md](STRING_CODEC_CONSTANTS.md) records documented sequence,
surrogate, continuation and payload macros in the shared codec, plus the borrowed
terminated-size marker. Representation/decoding/transport behavior is unchanged;
this is a readability checkpoint, not new compatibility coverage. Historical
encodings and all nine roadmap gates remain open. Константы вынесены в `.h`.

### v0.267 — shared StringAdd and explicit string comparisons

[STRING_BINARY_SERVICES.md](STRING_BINARY_SERVICES.md) records two C89 services
and four interpreter adapters, with separate input/text roots, exact counted-byte
concatenation and preserved comparison order. Direct C, traced-string GC, callback
exception, alias, UTF-16 order and allocator/depth-boundary fixtures accompany
the decomposition. Numeric/dynamic operators remain separate. Legacy locale
semantics and every roadmap completion gate stay open. Двухместные строковые
обработчики доступны через общий C-интерфейс.

### v0.268 — complete value-based GetVariable entry

[GET_VARIABLE_SERVICE.md](GET_VARIABLE_SERVICE.md) records loaded name coercion,
qualified/plain lookup and the SWF4 MovieClip result filter through a C89 service.
C/interpreter numeric and counted names, target-only roots through conversion GC,
exceptions and allocation restoration are covered. The generated SWF4 target-scope
fixture now uses explicit clip paths; modern this assertions and independent SWF
oracles remain intact. Other display kinds, Enumerate, full this/encoding semantics
and all roadmap stages remain open. GetVariable вынесен в отдельный C-обработчик.

### v0.269 — plain `_global` version and binding precedence

[GLOBAL_BINDING_LOOKUP.md](GLOBAL_BINDING_LOOKUP.md) records loaded SWF6+ namespace
fallback after ordinary bindings, undefined-presence shadowing, and versioned
case spelling. Host reserved-name priority remains compatible. C89/interpreter
fixtures cover namespace availability and target/global/lexical shadows. Qualified
path and Delete2 alias rules, the failing original swf4_vars probe, historical
system properties and all roadmap gates remain open. Уточнён простой поиск `_global`.

### v0.270 — concrete MovieClip namespace in target/With scopes

[MOVIECLIP_GLOBAL_SCOPE.md](MOVIECLIP_GLOBAL_SCOPE.md) refines namespace lookup:
loaded SWF6–8 concrete clips supply _global after own slots and before prototypes
or global scope. With scopes share the rule; class prototypes are excluded. The
v0.269 generated concrete-clip global-shadow assertion is corrected against the
primary display-object search order. C89, own/undefined/inherited, class/case and
allocator metadata fixtures cover the implemented scope paths. Direct GetMember,
qualified paths, Delete2 and all full roadmap gates remain open.

### v0.271 — shared member/path/Delete2 namespace policy

[GLOBAL_MEMBER_PATHS.md](GLOBAL_MEMBER_PATHS.md) records intrinsic MovieClip
namespace reads before prototypes, virtual-presence versus own-descriptor
separation, versioned qualified paths and Delete2 fallback. Explicit global starts
honor normal bindings; native MovieClip prototypes also participate. C89/action,
own/undefined/inherited, namespace-start and allocation fixtures accompany it.
Generated SWF5 namespace expectations are corrected; independent oracle data is
untouched. Ordinary property case folding, other display fields and all roadmap
gates remain open. Общие правила `_global` применены к членам и путям.

### v0.272 — ordinary SWF4 names and loaded root/parent intrinsics

[DISPLAY_PATH_BINDINGS.md](DISPLAY_PATH_BINDINGS.md) records ordinary timeline
this below SWF5, shared root/parent/global intrinsic lookup, own-slot precedence,
parentless undefined and private preload identity. Loaded execution bypasses the
host root/parent compatibility descriptors; custom accessors remain visible.
C89/action, legacy assigned-name, modern root-shadow and four-path allocator
fixtures cover the change. Other system fields, levels/casing, mutable this and
all roadmap gates remain open. Уточнены версии и собственные привязки путей.

### v0.273 — MovieClip limits, display indices and transport identities

[MOVIECLIP_SEMANTIC_CONSTANTS.md](MOVIECLIP_SEMANTIC_CONSTANTS.md) records named
frame/depth/action/tick/geometry bounds, units, property IDs, display roots and
stable callback transport IDs. Equal values retain separate semantic namespaces;
wire identities and existing bounds remain unchanged. Index coercion uses its
retained input snapshot. This readability checkpoint does not complete remaining
system/display fields, literal cleanup, compatibility or any roadmap stage.

### v0.274 — virtual path presence in With scopes

[VIRTUAL_PATH_SCOPES.md](VIRTUAL_PATH_SCOPES.md) records assignment receiver
selection, non-own deletion barriers and DefineLocal2 presence. Initialized
declarations retain own-only placement. C89 SWF4–8, actual With actions and
allocation failures cover the shared services. Removed clips, other system
fields, mutable this and all roadmap gates remain open. Неявные свойства
учитываются без вызова getter при выборе области видимости.

### v0.275 — canonical-name and ordering constants

[STRING_CODEC_CONSTANTS.md](STRING_CODEC_CONSTANTS.md) records shared semantic
UTF-16 constants for canonical property names and allocation-free comparison.
Existing representation and order remain unchanged; broad legacy string
conformance and all roadmap gates remain open. Макросы заменяют границы и маски.

### v0.276 — builtin String semantic constants

[STRING_CODEC_CONSTANTS.md](STRING_CODEC_CONSTANTS.md) records named String
wrap/encoding/casing bounds, split allocation limit and stable callback IDs.
Existing wire values and version rules remain unchanged. Full string/standard
object compatibility and all nine roadmap stages remain open.

### v0.277 — loaded SetVariable name conversion

[SET_VARIABLE_NAMES.md](SET_VARIABLE_NAMES.md) records version-aware name
conversion in the common C service, retained inputs through GC, counted NUL,
conversion exceptions and allocation failures. Real SWF4–8 action dispatch
accepts numeric names; unloaded host calls retain their String requirement.
Mutable this, removed clips and target mutation remain open. Преобразование
выполняется до записи; все стадии роудмапа остаются открытыми.

### v0.278 — qualified DefineLocal2 undefined results

[VARIABLE_DECLARATIONS.md](VARIABLE_DECLARATIONS.md) records value-based qualified
initialization checks, getter/setter dispatch, exceptions and SWF4 display-value
filtering. C89/action/allocator fixtures cover the change. The old generated
undefined-getter assertion is corrected against the pinned primary implementation.
Simple declarations remain presence-based. Все стадии роудмапа остаются открытыми.

### v0.279 — primitive receiver boxing for member access

[PRIMITIVE_BOXING.md](PRIMITIVE_BOXING.md) records C89 value-based object
conversion, loaded global constructors, temporary primitive/nullish member
receivers and prototype setter calls. GC, exceptions, metadata priority,
constructor ordering, action dispatch and allocation failures are covered.
Native raw-table keys retain their extension policy. With/call boxing and scalar
native-constructor results remain separate boundaries. Стадии 1–9 открыты.

### v0.280 — common primitive boxing in With

[PRIMITIVE_BOXING.md](PRIMITIVE_BOXING.md) records shared constructor selection
and bare wrapped objects when a loaded class is unavailable. Actual With actions,
outer-parent GC, constructor exceptions and allocation failures are covered.
Nullish body skipping and host constructor policy remain unchanged. Call boxing
and remaining scope/conformance gates remain open. Все стадии 1–9 открыты.

### v0.281 — single-read named method calls

[NAMED_MEMBER_CALLS.md](NAMED_MEMBER_CALLS.md) records rooted defining owners,
single getter evaluation, missing/noncallable undefined results and no stale
loaded script-cache fallback. Method boxing shares current global constructors;
invalid NewMethod constructors and anonymous noncallables yield undefined. C89,
action, detached-prototype GC, exception and allocation fixtures cover the change.
Super/casing and other conformance boundaries remain open. Все стадии открыты.

### v0.282 — shared CastOp and discarded primitive boxing

[CAST_SERVICE.md](CAST_SERVICE.md) records C89 casts, original-value preservation,
loaded primitive boxing side effects, constructor GC/exceptions and allocation
failures. The interpreter retains only operand adaptation. General constructor
and prototype coercions in InstanceOf remain open, alongside all nine stages.
Приведение примитива вызывает упаковку, но возвращает null.

### v0.283 — own-data InstanceOf and rooted class/prototype coercion

[INSTANCE_OF_SERVICE.md](INSTANCE_OF_SERVICE.md) records noncallable class objects,
raw own prototype lookup, versioned field spelling, both boxing phases and
separate interface edges. C89, action, GC/exception, three-phase allocator and
host-policy fixtures cover the change. Interface snapshots, full property folding,
super and removed clips remain open. Проверка не вызывает getter prototype.

### v0.284 — first-install interface snapshots and graph v9

[INTERFACE_SNAPSHOTS.md](INTERFACE_SNAPSHOTS.md) records SWF7–8 prototype capture,
first/empty-list retention, count conversion and version gating. Mode-aware GC
and graph identity preserve snapshots through memory/file/localhost network
channels. Graph v9 is emitted only for new snapshot state; ordinary graphs remain
byte-compatible v8 and schemas 1–8 still decode. Allocation rollback and malformed
flags are covered. Historical player/count differences and full roadmap gates
remain open. Снимки интерфейсов сохраняются при смене поля конструктора и переносе.

### v0.285 — value-based Extends

[EXTENDS_SERVICE.md](EXTENDS_SERVICE.md) records ordered primitive boxing,
ordinary superclass prototype getters, fresh own metadata and final subclass
setters. Direct C and Action fixtures cover SWF4–8; GC, exception and allocation
fixtures cover intermediate lifetimes. Host strict class policy is preserved.
Полная совместимость и все девять стадий остаются открытыми.

### v0.286 — named AVM1 operand layouts

Documented uppercase constants in operand_constants.h and literal_constants.h
replace literal widths/offsets for comparisons, arithmetic, members, deletion,
swap, URL operands, method calls and Array/Object literal roots. The signed
literal count limit now uses the existing shared Int32 bound. Values, action
semantics and independent raw fixtures are unchanged. Смысловые макросы разделяют
назначение одинаковых чисел; это улучшение читаемости, не закрытие стадии.

### v0.287 — shared Increment/Decrement

[NUMERIC_STEP_SERVICE.md](NUMERIC_STEP_SERVICE.md) records the common C89 numeric
step service, its versioned conversion, alias/error policy and documented unit.
Direct C, actual Action, collecting/throwing valueOf and allocation fixtures
exercise SWF4–8 behavior and root restoration. Existing numeric coercion policy
is preserved. Машинный JIT и все стадии приёмки остаются открытыми.

### v0.288 — documented coercion syntax constants

AVM1 coercion_constants.h names decimal/octal/hex radices, the hexadecimal letter
value and raw prefix width, the bounded exponent spelling buffer, counted method
names and each currently accepted leading whitespace code point. SWF5/6/7 gates
use existing version macros. The accepted set and conversion behavior are
unchanged; full historical Unicode/coercion equivalence remains open.
Числовые коды снабжены комментариями; разные назначения имеют отдельные имена.

### v0.289 — value-based enumeration and loaded sentinel policy

[ENUMERATION_SERVICE.md](ENUMERATION_SERVICE.md) records the shared C89 key
snapshot service, loaded nonobject/empty-stack behavior and undefined sentinel.
Enumerate stringifies its variable name once under roots; primitive enumeration
does not call boxing constructors. Direct C, Action/GC and allocation fixtures
cover SWF4–8, counted names and failure atomicity. Existing native key ordering
is preserved; historical ordering and removed clips remain open.
Примитивы больше не приводят к ошибке перечисления в загруженном SWF.

### v0.290 — RandomNumber Action and shared context RNG

[RANDOM_NUMBER_SERVICE.md](RANDOM_NUMBER_SERVICE.md) records the newly supported
Action, value-based C service, one-pass versioned bound conversion and saturating
Int32 limit. Math.random retains its existing sequence and shares the same state.
C89/Action/GC/exception/allocation fixtures cover SWF4–8; Math graph transport
resumes bounded draws correctly. Historical player RNG sequences and locale
behavior remain open. Добавлен отсутствовавший код Action, а не только адаптер.

### v0.291 — GetTime and separate monotonic adapters

[GET_TIME_SERVICE.md](GET_TIME_SERVICE.md) records the new Action and allocation-free
C89 elapsed-time service. Deterministic SWF4–8 fixtures cover origins, load retention,
fractional truncation, unsigned 32-bit wrap, rollback, read failure and recovery.
A real Linux adapter fixture and allocation/root checks accompany the change.
Date retains calendar time. Other target adapters await real builds and suspend/
resume behavior remains open. Добавлен отсутствовавший таймер, стадии не закрыты.

### v0.292 — TargetPath and bounded dispatch inventory

[TARGET_PATH_SERVICE.md](TARGET_PATH_SERVICE.md) records the new Action/C service,
rooted primitive boxing, native counted paths and failure/alias policy. Direct C,
Action/GC/exception and allocation fixtures cover SWF4–8. The separate
[dispatch inventory](AVM1_DISPATCH_INVENTORY.md) audits 100 pinned catalog entries:
92 source references and eight absent actions. Source presence is not semantic
certification. Другие display-типы, удалённые клипы и все стадии остаются открытыми.

### v0.293 — WaitForFrame and WaitForFrame2

[FRAME_AVAILABILITY_SERVICE.md](FRAME_AVAILABILITY_SERVICE.md) records the common
C89 availability service, distinct direct/value bounds, strict frame strings and
Int32 compatibility arithmetic. Actual Action tests cover whole-record skips,
variable payloads, nested bodies, terminal overshoot and invalid lengths. GC,
exception, alias/allocation and intrinsic-getter fixtures accompany SWF4–8.
The pinned dispatch catalog has 94 source references and six missing entries.
Current native timelines are fully loaded; partial streaming remains absent.
Проверка наличия ветки не закрывает семантическую приёмку или стадии роудмапа.

### v0.294 — atomic native MovieClip detachment

[MOVIECLIP_REMOVAL_ATOMICITY.md](MOVIECLIP_REMOVAL_ATOMICITY.md) records prepared-map
publication, counted current-name cleanup, missing-name safety and slot identity
checks. C89 host/SWF4–8 fixtures and allocation/GC tests cover the change while
preserving existing authored-depth native policy. Action RemoveSprite and full
rename/unload/removed-target semantics remain open. Схема переноса не меняется.

### v0.295 — counted clip replacement / Полные имена при замене клипа

Depth replacement and scene rename preserve embedded-NUL binding lengths and
unrelated prefix aliases; replacement tolerates a missing _name. Covered by
movieclip_remove_names and movieclip_remove_allocation, including host/SWF4–8
replacement and direct scene rename. See MOVIECLIP_REMOVAL_ATOMICITY.md.
Поиск связи при замене и переименовании больше не усекает имя по NUL.
Full rename semantics, RemoveSprite and all roadmap stages remain open.

### v0.297 — explicit forced clip detachment / Явное отсоединение клипа

The C89 [fvm_exec_detach_clip](../include/flashvm/execution.h#L323) service exposes native forced scene removal without
bytecode or script method lookup. Host/SWF4–8 and positive/negative-depth fixtures
cover override bypass, invalid objects and repeated calls; allocation injection
checks link/root preservation through this public entry. See CLIP_DETACH_SERVICE.md.
Принудительное отсоединение доступно из C; Action RemoveSprite, исторические
ограничения глубин, события и восстановление цели остаются открытыми.

### v0.298 — shared removal implementation / Декомпозиция отсоединения

The native callback and C service now share the single transaction in
movieclip_remove.cpp, using common raw-state/depth helpers in movieclip_storage.hpp.
No graph/callback identifiers, depth policies or Action coverage change.
Транзакция вынесена из основного MovieClip-файла; проверки состояния и глубин общие.
See CLIP_DETACH_SERVICE.md for scope and validation limits.

### v0.299 — named execution roots / Имена корней общих обработчиков

Nine remaining handlers use documented role/count macros; recursive equality has
its own root layout and named recursion bound. Call-frame's unused third root is
removed. Callback arities remain separate from GC sizes; C ABI and action coverage
are unchanged. See EXECUTION_ROOT_LAYOUTS.md for roles and validation boundaries.
Оставшиеся числовые индексы корней заменены смысловыми именами; все стадии открыты.

### v0.300 — missing unary AVM1 operands / Унарные операции на пустом стеке

Audited loaded unary operations now convert undefined instead of failing before
the shared C service. Raw-byte fixtures cover SWF4–8 and strict host execution;
allocation injection verifies root/execution restoration. See AVM1_UNARY_MISSING.md.
Загруженный SWF получает исторические преобразования undefined; другие случаи
недостатка операндов, полная семантика AVM1 и все стадии остаются открытыми.

### v0.301 — missing binary operands / Недостающие бинарные значения

Twenty-four audited loaded binary actions now supply undefined below existing
top operands, preserving right/left position and shared C coercion semantics.
Raw-byte fixtures cover zero/one values, SWF4–8, strict host mode, collecting
valueOf and allocation failures. See AVM1_BINARY_MISSING.md. Other stack policies
and all roadmap stages remain open. Порядок аргументов проверен отдельно.

### v0.302 — missing stack/control operands / Стек и управление без значения

Loaded Pop/Duplicate/Swap/Return/Throw/If/Trace now follow audited undefined
missing-pop behavior. Raw bytes cover host strictness and SWF4–8, pending thrown
undefined, function return, trace text and malformed If records.
See AVM1_CONTROL_MISSING.md. Остальные политики стека и все стадии открыты.

### v0.303 — missing member/string operands / Члены и строки без значений

Loaded StringExtract/MBStringExtract, GetMember/SetMember and Delete now prepare
undefined below existing operands. Fixtures cover all missing counts, host/SWF4–8,
collecting name coercion after dropping globals, and three-operand allocation
failures. See AVM1_MEMBER_STRING_MISSING.md. Full semantics and all stages stay open.

### v0.304 — missing variable/target operands / Имена переменных и целей

Six loaded variable/declaration/target actions now supply undefined on missing
operands; host name/stack checks stay strict. Raw SWF4–8 fixtures observe live
SetTarget2 reset/invalidation and caller restoration, plus named scope operations.
See AVM1_VARIABLE_TARGET_MISSING.md. Full scope/target semantics remain open.

### v0.305 — missing display/URL/With operands / Свойства, URL и With

Four loaded actions prepare missing undefined values while retaining payload
validation order and host strictness. Raw SWF4–8 tests distinguish target paths,
URL sink arguments and skipped With bodies. Display/URL layout constants are
named; an unused URL root is removed. See AVM1_DISPLAY_URL_WITH_MISSING.md.
Полные семантики и все стадии роудмапа остаются открытыми.

### v0.306 — shared frame-request preparation / Общая подготовка кадра

GotoFrame2 conversion now uses the C89 [fvm_exec_frame_request](../include/flashvm/execution.h#L446) service with rooted
coercion, alias/error preservation and separate scene-bias policy. Timeline wire
widths/root layouts use named macros. Raw Call/GotoFrame2 underflow fixtures cover
SWF4–8 alongside direct C, collecting/throwing callbacks and allocation injection.
See FRAME_REQUEST_SERVICE.md. Complete frame semantics and all stages remain open.

### v0.307 — missing class operands / Недостающие операнды классов

Loaded Extends/CastOp/InstanceOf supply missing undefined values with preserved
operand roles. Raw host/SWF4–8 fixtures verify primitive boxing, superclass getter
GC/throws and root/execution restoration. C services, interface counts and ABI
remain unchanged. See AVM1_CLASS_MISSING.md. All stages remain open.

### v0.308 — missing ImplementsOp operands / ImplementsOp без фиксированных значений

Loaded missing count/constructor values become undefined; zero count preserves
prototype snapshots and does not box primitive constructors. Raw host/SWF4–8 and
allocation-failure fixtures verify continuation, root restoration and no Number
callback. See AVM1_IMPLEMENTS_MISSING.md. Historical policy gaps/all stages stay open.

### v0.331 Transform schema constants

[TRANSFORM_CONSTANTS.md](TRANSFORM_CONSTANTS.md) records named native property
selectors, affine snapshot slots and preserved callback transport identities.
The raw-ID regression protects historical identities and rejects unused ranges;
this refactoring adds no compatibility capability and closes no roadmap stage.

В v0.331 числовая схема Transform получила смысловые макросы в отдельном .h.
Проверка исторических ID независима от новых макросов. Возможности и формат
переноса не изменены; стадии роудмапа остаются открытыми.

### v0.332 MovieClip.transform assignment

Implemented: typed Transform-to-native-clip assignment and explicit C89 local
matrix/color copy. Source/destination identity and unrelated scene state are
preserved; copying does not retain the source. New setter callback 1402 is
transportable. Source queries retain the existing native geometry getter policy,
so exact raw Flash display-state snapshot parity is still open. Historical
version/attribute availability and full Transform semantics are not certified.
See [CLIP_COPY_TRANSFORM.md](CLIP_COPY_TRANSFORM.md).

Реализовано присваивание типизированного Transform через общий C89-сервис;
матрица и цвет публикуются вместе, источник не удерживается. Точное совпадение
с сырыми снимками Flash, версиями доступности и всеми атрибутами ещё открыто.

### v0.333 Native point execution service

Implemented extraction: localToGlobal/globalToLocal share the C89
[fvm_exec_clip_point](../include/flashvm/execution.h#L76) service with generated callers. Separate native adapters keep
the same callback-table slots; field/getter coercion, physical ancestry and ordered
setter failures retain previous behavior. This is not a compatibility upgrade to
Flash's own-stored numeric field, twip or singular-fallback policies. See
[CLIP_POINT_SERVICE.md](CLIP_POINT_SERVICE.md); all roadmap stages remain open.

Реализована декомпозиция преобразования точки и общий интерфейс для C/JIT.
Прежняя семантика сохранена; точное поведение Flash для полей точки и twips
по-прежнему требует реализации и эталонных проверок.

### v0.334 Loaded point-field policy

Implemented: own stored numeric x/y without getter/inherited/coercion lookup,
invalid/missing-argument no-op and singular inverse identity fallback in loaded
SWF4–8. Shared direct C/native entry; host-only strict behavior retained.
Exact twips, nonfinite conversion, old case-folded spelling and raw geometry
snapshot parity remain open. See AVM1_POINT_FIELDS.md; no stage is closed.

Загруженные SWF используют собственные числовые поля точки, без getters и
преобразования типов; неподходящие аргументы игнорируются. Хостовый режим
сохранён. Точные twips, NaN/Infinity и старые правила регистра ещё открыты.

### v0.335 Loaded point input representation

Implemented: truncating/saturating signed 32-bit input twips and NaN/Infinity
normalization for loaded point conversion, with host-double policy preserved.
This replaces the preceding input-nonfinite limitation; full matrix/output twip
arithmetic and Flash Player oracle comparison remain open. Constants use scoped
macros. See AVM1_POINT_TWIPS.md; no roadmap stage is closed.

Числовой вход точки теперь нормализуется в signed 32-bit twips, включая
NaN/Infinity. Матрица и результат ещё не имеют полной fixed-point семантики;
эталонные проверки Flash и остальные стадии остаются открытыми.

### v0.336 Loaded point coordinate spelling

Implemented: pinned pre-SWF7 case folding of stored own coordinate names and
preserving their spelling on ordered writes; no inherited/getter lookup, no
prefix/NUL matching. SWF7–8 and host exact spelling remain. Case-equivalent host
slot ambiguity, geometry-driven name replacement, fixed-point world matrices
and output twips remain open. See AVM1_POINT_CASE.md; all stages stay open.

Исправлен регистр полей точки SWF4–6 и сохранение написания при записи через
общий C-сервис. Точные матрицы/выходные twips и перечисленные сложные случаи
по-прежнему открыты; завершение стадий не заявляется.

### v0.337 Context-free fixed matrix services

Implemented native C89 arithmetic: signed 16.16 matrix composition and signed
twip point application, with explicit modular sums, floor-shifted products,
range/alias validation and no context/allocation/GC. Independent integer-oracle
fixtures and 32-bit/wide-word checks accompany the services. See FIXED_MATRIX.md.
These primitives do not yet change scene storage or loaded point behavior;
full fixed-point scene integration and all roadmap stages remain open.

Реализован независимый C89-слой exact fixed-point произведений для матриц и
точек, без VM-контекста и аллокаций. Сцена и интерпретатор пока его не вызывают;
совместимость Flash и завершение стадий этим шагом не объявляются.

### v0.338 Binary32 scene point application and inverse

Implemented: context-free C89 binary32 point/inverse services, nearest/even
linear/translation twips, modular translation and checked singular epsilon.
Loaded point conversion uses them after input twip normalization; failed inverse
preserves the original normalized integer point. Host double semantics stay.
This corrects the representation distinction: raw SWF 16.16 and runtime scene
binary32 are separate models, not interchangeable helpers. Native ancestry/source
snapshots still use the old double model. See SCENE_MATRIX.md; no stage is closed.

Реализованы отдельные C89-сервисы binary32 application/inverse, подключённые к
загруженным точкам. Уточнено различие сырых SWF 16.16 и матриц сцены binary32.
Композиция предков, raw snapshots, другие подсистемы и стадии ещё открыты.

### v0.339 Per-ancestor scene matrix composition

Implemented: context-free C89 binary32 composition and rooted physical world
query [fvm_exec_clip_world_matrix](../include/flashvm/execution.h#L64). Loaded point ancestry now composes per level;
host point conversion keeps double behavior. Root-lock independence, bounded
cycles, alias/errors and getter-driven load mode stability are covered by new
fixtures. Local getter/decomposition snapshots, scrollRect/Stage, other display
objects and remaining subsystems/stages stay open. See CLIP_WORLD_MATRIX.md.

Композиция предков точки вынесена в общие C-сервисы; loaded-путь теперь
округляет каждый уровень. Хостовый режим сохранён, выбор режима защищён от
загрузки SWF из getter. Raw snapshots и перечисленные ограничения не закрыты.

## v0.341: common host inverse projection

Host pointer and drag adapters share the context-free C89 inverse point/vector
service; see AFFINE_PROJECTION.md for contracts and numerical limits. Direct
C89, alias/error and allocation-disabled cases supplement existing adapter
coverage. Перетаскивание сохраняет прежнюю double-семантику; точная совместимость
Flash и завершение этапов roadmap этим изменением не подтверждаются.

## v0.342: host point algebra extraction

Host point conversion now calls common C affine inversion/application while
retaining inverse-then-apply rounding and overflow propagation. Standalone
C89 and direct/native host regression cases are in AFFINE_PROJECTION.md.
Семантика загруженного SWF не меняется; этапы roadmap остаются открытыми.

## v0.343: literal execution services

Array/Object literal construction is shared by the interpreter and direct C
callers. Host/SWF4–8, own slots, counted keys, duplicate/empty keys, collecting
name callbacks, input-buffer mutation, exceptions and allocation failures have
regression cases in LITERAL_SERVICES.md. Семантика счётчика/стека остаётся
в адаптере; полной совместимости Flash и закрытия этапов это не означает.

## v0.344: literal count service

Versioned literal-count coercion is shared with C/generated callers, including
signed rejection, NaN/fractions and the materialization bound. C89 cases plus
collecting valueOf, exceptions, aliases and allocation-failure coverage are
recorded in LITERAL_SERVICES.md. Чтение операндов и изменение стека остаются
в интерпретаторе; этапы roadmap не закрыты.

## v0.345: named-constructor count preparation

C89 count preparation is shared with NewObject: host bound 65536, loaded UInt32
conversion/capping and bound 65535. Boundary construction, callbacks/GC, errors
and allocation failures are covered in NEW_OBJECT_NAMES.md. Сохранён порядок
преобразования имени и счётчика; этапы roadmap остаются открытыми.

## v0.346: experimental native compiler

First implemented/locally verified Linux x86-64 System V call-based JIT subset:
explicit C89 compilation/binding, native branches/loops, shared numeric/variable
services, rooted transient stack, checkpoints and W^X memory port. JIT.md lists
accepted operations, executable regressions and limitations. This supersedes
older historical statements that no native backend exists; full JIT coverage,
automatic selection, other CPU/OS backends and roadmap stages remain open.
Первый backend исполняет машинный код, но готовность полного JIT не заявляется.

## v0.347: runtime execution modes and diagnostic replay

Interpreter/JIT entry options and a same-thread switching API now select root
and function execution. A bounded context-owned native cache falls back on
unsupported bodies. Opt-in [FVM_EXCEPTION](../include/flashvm/flashvm.h#L50) replay recreates interpreter activation,
logs checkpoints and preserves the original thrown graph/fault/budget after
retry success, a different exception or OOM. EXECUTION_MODES.md records contracts,
executable cases, duplicated-effect semantics and backend/profile limitations.
Режимы и диагностика реализованы для первого backend; полный JIT остаётся открытым.

Контрольная точка v0.348: добавлены Linux ABI encoders x86, ARMv7 A32, ARM64,
RV32I и RV64I, а также исключение тел с breakpoint из JIT, примеры workers и
нескольких VM. См. JIT_ARCHITECTURES.md. Новые ISA проверены в Unicorn; полные
сборки/запуски VM на чужих CPU и ОС не проверены. Стадии 8/9 остаются открытыми.

v0.348 adds five Linux machine encoders and interpreter-only breakpoint bodies,
plus worker/multiple-VM examples. New ISA evidence is synthetic-helper emulator
execution, not full foreign-CPU/OS acceptance; stages 8/9 remain open.

## v0.349: platform validation infrastructure

Implemented: native AGG/Cairo/minimal release runner, failure-aware evidence,
explicit-device Android CTest/ADB adapter and cross-build exclusion of host-only
Python process harnesses. Host adapter tests cover quoting, failed push, timeout,
remote nonzero status and invalid paths. Cross-configuration inspection proves
all 675 minimal-profile target commands use the selected adapter and file-process
fixture ordering remains present. This is not Android execution evidence.
Real Windows/macOS/Android acceptance and all roadmap stages remain open.
See PLATFORM_VALIDATION.md for use and exact runtime evidence.

Добавлены повторяемые прогоны и адаптер Android; проверены ошибки транспорта
на хосте и регистрация кросс-тестов. Реальный запуск Android этим не подтверждён,
полнота Flash и стадии 1–9 не объявлены завершёнными.

## v0.350: native references

Implemented and verified on native Linux x64: SetVariable, DefineLocal/DefineLocal2,
GetMember/SetMember, Delete/Delete2. Shared C services preserve interpreter target,
activation, versioned coercion and operand policy. Differential host/SWF4–8,
setter GC/exception and allocation-boundary tests are in JIT_REFERENCES.md.
Six restricted heap/global ASan+UBSan checks pass; full Action coverage and real
foreign-target/platform acceptance remain open. Все стадии roadmap ещё открыты.

## v0.351: native numbers and unary operations

Implemented/locally verified: float/double Push and ToInteger, ToNumber, ToString,
TypeOf, Increment, Decrement, Not. Interpreter/native IEEE decoding now shares the
same arithmetic helpers. Raw independent literal values and host/SWF4–8 comparisons
cover manual/automatic native entries, missing inputs, collecting/throwing coercion
and allocation failures. See JIT_NUMBERS.md. Nine restricted ASan+UBSan checks
pass. Full Action/Flash coverage, foreign-runtime execution and stages 1–9 remain
open. Это расширение нативного подмножества, а не завершение JIT или выпуска.

## v0.352: native register banks

Implemented: Push-register and StoreRegister over the prepared private/global
banks, including Function2 preloads and explicit rooted host/native root banks.
Host/SWF4–8, manual/automatic, boundary/missing-value, GC-only-register retention
and counted-string allocation tests are in JIT_REGISTERS.md. Constant pools,
function definitions/calls, complete Action coverage and foreign runtime/platform
acceptance remain open. Все девять стадий не объявляются завершёнными.

## v0.353: native constant pools

Implemented/tested: ConstantPool and constant8/constant16 Push, captured activation
pools, invocation-local runtime selection and nested native/root scope restoration.
Host/SWF4–8 differential, branch/cache isolation, returned-string lifetime,
allocation and malformed/bounded-input fixtures are in JIT_POOLS.md. Ten restricted
ASan+UBSan checks pass. Other Actions, full Flash/reference equivalence and real
foreign-target/platform acceptance remain open. Все стадии остаются открытыми.

## v0.354: native method dispatch

CallMethod/NewMethod use shared rooted AVM1 services, preserving count/name
validation, ordered arguments, nullish-owner behavior and constructor semantics.
JIT_METHODS.md records host/SWF4–8, explicit/automatic, GC, exception and
allocation checks. Именованные вызовы, остальные инструкции и все стадии
роудмапа, включая реальные запуски других платформ, остаются открытыми.

## v0.355: native named calls

CallFunction/NewObject use shared rooted lexical/target lookup and invocation.
JIT_NAMED_CALLS.md records versioned host/SWF4–8 comparisons, local/qualified
function names, literal loaded constructor names, collecting name/count coercion,
exceptions and allocation failures. Автоматический JIT проверен для обоих тел
вложенного вызова. Все стадии и реальные запуски других платформ ещё открыты.

## v0.356: native target selection

SetTarget/SetTarget2 use shared versioned selection and scene validation.
JIT_TARGETS.md records host/SWF4–8 comparisons, literal/dynamic/missing/removed
paths, collecting path coercion, exceptions, compile/invoke allocation failures
and suspended-target restoration. Все стадии и приёмка других CPU/ОС открыты.

## v0.357: native string Actions

Twelve string Actions now share counted/versioned interpreter services, preserving
conversion order, rooted operands and existing SWF4–5 ASCII/character limits.
JIT_STRINGS.md records exact UTF-16, missing-input, manual/automatic, collecting/
throwing coercion, allocation and returned-text lifetime checks. Полная строковая
совместимость Flash, другие инструкции и все стадии приёмки ещё открыты.

## v0.358: native Array/Object initializers

InitArray/InitObject use shared count normalization and construction, preserving
entry order, independent missing pair members, own Array slots and counted keys.
JIT_LITERALS.md records versioned native/interpreted, collecting/throwing callback,
allocation and result-lifetime checks. Определения функций, остальные инструкции
и полная совместимость и приёмка всех стадий ещё открыты.

## v0.359: native legacy comparisons and logic

Equals/Less and And/Or use shared versioned coercion and metamethod services.
JIT_LEGACY.md records 1944 primitive combinations in three execution modes,
missing inputs, numeric conversion order, collecting/throwing left/right hooks
and allocation failures. Остальные инструкции, полная совместимость и все стадии
приёмки, включая реальные запуски других CPU/ОС, остаются открытыми.

## v0.360: native class Actions

Extends/Implements/InstanceOf/Cast share rooted class/interface services.
JIT_CLASSES.md records isolated versioned execution, interface snapshots,
collecting/throwing accessors and primitive boxing, missing operands and allocation
failures. Полная семантика Flash, остальные инструкции и все стадии открыты.

## v0.361: repeatable encoder validation gate

validate_platform.py --jit-emulator resolves the configured Release generator
from CTest, records Unicorn version and runs freshly generated ISA/ABI fixtures.
Failures and optimized Python cannot produce passing emulation evidence; five
host-only orchestration tests cover failure states and stale-fixture isolation.
PLATFORM_VALIDATION.md records usage and scope. Это инфраструктура стадий 8/9,
а не реальный запуск полной VM на других CPU/ОС или завершение стадий.

## v0.362: native display-property and path Actions

GetProperty/SetProperty/TargetPath share rooted scene and counted-path services.
JIT_DISPLAY.md records isolated host/SWF4–8 execution, target selection, ordered
collecting/throwing coercion, skipped readonly/invalid writes, counted native paths
and allocation failures. Остальные поля, полная семантика Flash и все стадии
приёмки, включая реальные запуски других CPU/ОС, остаются открытыми.

## v0.363: native effect Actions

Trace/Throw/GetTime/RandomNumber share rooted execution and exception services.
JIT_EFFECTS.md records host/SWF4–8 equivalence, collecting/throwing conversions,
trace sink failures, exact random state, clock samples and allocation failures.
Полная совместимость Flash, остальные инструкции и реальные запуски на других
ОС остаются открытыми; ни одна стадия не закрыта.

## v0.364: native enumeration Actions

Enumerate/Enumerate2 share rooted qualified/plain lookup and property-name snapshots.
JIT_ENUMERATE.md records host/SWF4–8 equivalence, counted/hidden/inherited keys,
MovieClip lookup, collecting/throwing conversions/getters, allocation failures and
exact stack bounds. Полная совместимость Flash и реальные запуски других ОС/CPU
остаются открытыми; ни одна стадия не закрыта.

## v0.365: native timeline Actions

NextFrame/PreviousFrame/Play/Stop/GotoFrame/GotoLabel/GotoFrame2 share intrinsic
timeline services, rooted request conversion and versioned target selection.
JIT_TIMELINE.md records isolated host/SWF4–8 equivalence, bounds/labels/bias,
collecting/throwing coercion, changed targets, malformed records and compile/invoke
allocation failures. Полная сцена SWF, совместимость Flash и реальные запуски
других ОС/CPU остаются открытыми; ни одна стадия не закрыта.

## v0.366: native clone, remove and drag Actions

CloneSprite/RemoveSprite/StartDrag/EndDrag share rooted native scene services.
JIT_SCENE.md records isolated host/SWF4–8 equivalence, intrinsic clone/removal,
selected-target repair, ordered collecting/throwing coercion, detached drag roots,
EndDrag exception/retry and allocation failures. Полная совместимость сцены Flash,
оставшиеся инструкции и реальные запуски других ОС/CPU остаются открытыми.
Ни одна стадия не закрыта.

## v0.367: native frame waits and counted skips

WaitForFrame/WaitForFrame2 share rooted availability queries and native conditional
branches over complete source records. JIT_WAIT_FRAMES.md records host/SWF4–8
equivalence, strict text/missing inputs, collecting/throwing conversion, compile/
invoke allocation failures, invalid targets and exact early/implicit-End budgets.
Неподдерживаемые блоки, полная совместимость Flash и реальные запуски других
ОС/CPU остаются открытыми; ни одна стадия не закрыта.

## v0.368: native URL and stored-frame dispatch

GetURL/GetURL2/Call share rooted host/frame services. Validated stored frame
blocks now follow automatic JIT selection with named-breakpoint exclusion.
JIT_DISPATCH.md records host/SWF4–8 behavior, counted requests, ordered GC/throws,
nested frame/pool/target preservation, bounded recursion/budget, fallback and
compile/invoke allocation failures. Полная совместимость Flash, browser/streaming
и реальные запуски других ОС/CPU остаются открытыми; ни одна стадия не закрыта.


v0.369: bounded stored-frame diagnostic replay preserves implicit End framing;
`execution_mode_frame_replay` checks host/SWF4–8 and success/throw retries.
Диагностический повтор сохраняет границы кадра с неявным End, исходное исключение,
бюджет и корни. This correction does not close any roadmap stage; все стадии открыты.


v0.370: DefineFunction/DefineFunction2 compile to rooted native creation/publication.
Shared interpreter/native materialization retains executed constant pools, lexical
closures, parameter registers and preload metadata; nested unsupported bodies fall
back independently. JIT_DEFINITIONS.md / .ru.md record tests and remaining gaps.
Нативные определения функций проверяются с GC/setter-исключениями, повреждёнными
записями и отказами памяти. With/Try и полная совместимость остаются открытыми;
ни одна стадия не закрыта.


v0.371: native With owns compiled child bodies and shares rooted operands,
registers, executed pools and instruction accounting. Nested Return propagates;
lexical scopes and code activity unwind on errors/GC/OOM. Aggregate native bytes
include children; 64-level nesting and breakpoint/cache behavior are tested.
JIT_WITH.md / .ru.md record evidence and limits. Try/remaining Actions, full
conformance and real foreign-platform acceptance remain open; все стадии открыты.


v0.372: native Try/Catch/Finally shares compiled block state with With, roots
suspended baselines/returns/exceptions/host bindings, restores rich faults and
preserves versioned catch-name/register rules. Root JIT selection now contains
allocation failure before breakpoint lookup. JIT_TRY.md / .ru.md document tests,
non-script error behavior and remaining conformance/platform gaps. Ни одна стадия
не закрыта; полная совместимость и реальные запуски других ОС остаются открытыми.


v0.373: borrowed loaded negative-length splice uses signed own insertion keys,
captured conversion bounds and rooted empty removals; native negative storage
and signed overflow remain unsupported. Этапы остаются открытыми.
See [EN](ARRAY_NEGATIVE_SPLICE.md) / [RU](ARRAY_NEGATIVE_SPLICE.ru.md).

Validation v0.373: 769 AGG / 769 Cairo / 750 minimal Release checks pass after
private-header rebuild and ELF permission repairs/reruns; five restricted
heap/global ASan+UBSan splice checks pass (stack ASan/LSan disabled).

Validation v0.374: all 771 AGG / 771 Cairo / 752 minimal Linux Release checks
have passing evidence after ELF execution-permission repairs and failed-test
reruns. Five restricted heap/global ASan+UBSan checks pass (stack ASan and LSan
disabled): both new end-operation tests, legacy push/unshift and negative splice.

Validation v0.375: 773 AGG / 773 Cairo / 754 minimal Linux Release checks
have passing evidence (AGG/Cairo ELF permission repairs and failed-test reruns;
minimal passed the full run directly). Five restricted heap/global ASan+UBSan
checks pass: both negative-slice tests, both negative-end tests and legacy slice.
Stack ASan and LeakSanitizer remain disabled in this environment.

Validation v0.376: all 775 AGG / 775 Cairo / 756 minimal Linux Release checks
have passing evidence after nine ELF permission repairs and failed-test reruns
(4 AGG, 2 Cairo, 3 minimal). Five restricted heap/global ASan+UBSan checks pass,
including both new large-mutation checks, legacy unshift/splice flags and negative
end operations. Stack ASan and LeakSanitizer remain disabled. The new scoped
constant header also passes a strict C89 syntax probe.

Validation v0.377: all 777 AGG / 777 Cairo / 758 minimal Linux Release checks
have passing evidence after five ELF permission repairs (2/2/1) and six failed-test
reruns, including the dependent timezone profile runner. Six restricted heap/
global ASan+UBSan checks pass: both new large-sort checks, legacy allocation,
comparator, snapshot and no-op checks. Stack ASan and LeakSanitizer remain
disabled. The revised scoped constant header passes strict C89 syntax checking.
Original external SWF traces were not rerun; no new external oracle pass is claimed.

Validation v0.378: all 781 AGG / 781 Cairo / 762 minimal Linux Release checks
have passing evidence after six ELF execution-permission repairs and failed-test
reruns (two per profile). Seven restricted heap/global ASan+UBSan checks pass:
four new Unicode path/target checks plus existing resolver, JIT target and point
case checks. Stack ASan and LeakSanitizer remain disabled. Both revised scoped
constant headers pass strict C89 syntax checking. No new external SWF oracle
or foreign-OS runtime acceptance is claimed.

Validation v0.379: all 785 AGG / 785 Cairo / 766 minimal Linux Release checks
have passing evidence after nine executable-permission repairs on eight ELF
files and targeted reruns (four repair operations AGG, three Cairo, two minimal).
Eight restricted heap/global ASan+UBSan checks pass: the four new dimension
checks plus standard MovieClip, AVM1/JIT display properties and geometry
allocation. Stack ASan and LeakSanitizer remain disabled. No new external SWF
oracle or foreign-OS runtime acceptance is claimed. All nine stages remain open.

Validation v0.380: all 789 AGG / 789 Cairo / 770 minimal Linux Release checks
have passing evidence after three ELF execution-permission repairs and targeted
reruns (one AGG, two Cairo; minimal passed initially). Eight restricted heap/
global ASan+UBSan checks pass: four new registry/scene/JIT cases plus existing
C89 registry, name/transfer, sprite resources and duplicate-version checks.
Stack ASan and LeakSanitizer remain disabled. No new original external SWF
oracle or foreign-OS run is claimed. All nine roadmap stages remain open.

Validation v0.381: all 792 AGG / 792 Cairo / 773 minimal Linux Release checks
have passing evidence; AGG/Cairo passed initially, minimal required one ELF
execution-permission repair and targeted rerun. Eight restricted heap/global
ASan+UBSan checks pass: three new graph/native checks, existing membership
callbacks/allocation/data and large-sort/negative-end Array regressions.
Stack ASan and LeakSanitizer remain disabled. The new native polling and revised
membership constants headers pass a strict C89 syntax probe. No new original
external SWF oracle or foreign-OS acceptance is claimed. All nine stages remain open.

Validation v0.382: all 796 AGG / 796 Cairo / 777 minimal Linux Release checks
have passing evidence after three ELF execution-permission repairs and targeted
reruns (two AGG, one minimal; Cairo passed initially). Eight restricted heap/
global ASan+UBSan checks pass: four new work/allocation/callback/native cases
plus legacy split/search/receiver and character-allocation checks. Stack ASan
and LeakSanitizer remain disabled. The revised String constants header passes
a strict C89 syntax probe. No new original external SWF oracle or foreign-OS
run is claimed. All nine roadmap stages remain open.

Validation v0.383: all 799 AGG / 799 Cairo / 780 minimal Linux Release checks
have passing evidence after five ELF execution-permission repairs and targeted
reruns (two AGG, three Cairo; minimal passed initially). Eight restricted heap/
global ASan+UBSan checks pass: three new declaration/work cases, existing
snapshot allocation/transport, membership data/large-graph and collecting
membership-callback regressions. Stack ASan and LeakSanitizer remain disabled.
No new original external SWF oracle or foreign-OS run is claimed.
All nine roadmap stages remain open.

Validation v0.384: all 803 AGG / 803 Cairo / 784 minimal Linux Release checks
have passing evidence after nine ELF execution-permission repairs and targeted
reruns (four AGG, four Cairo, one minimal). Eight restricted heap/global
ASan+UBSan checks pass: four new radix/callback/allocation/native cases plus
legacy radix/conversion, C89 standard Number and native numeric regressions.
Stack ASan and LeakSanitizer remain disabled. The new scoped radix constants
header passes a strict C89 syntax probe. No original external SWF oracle or
foreign-OS acceptance was added. All nine roadmap stages remain open.

Validation v0.385: all 807 AGG / 807 Cairo / 788 minimal Linux Release checks
have passing evidence after six ELF execution-permission repairs and targeted
reruns (one AGG, two Cairo, three minimal). Eight restricted heap/global
ASan+UBSan checks pass: four new dimension write/allocation/callback/native
cases plus previous dimension reads, AVM1 display properties, native indexed
reads and geometry allocation. Stack ASan and LeakSanitizer remain disabled.
The revised MovieClip constants header passes a strict C89 syntax probe.
No new original external SWF oracle or foreign-OS run is claimed.
All nine roadmap stages remain open.

Documentation v0.404: standalone EN/RU README files in
`examples/embedding/function_rpc/` describe purpose, build, process/thread/LAN
execution and local CTest commands. No runtime compatibility status changes.

### v0.409 — UTF-16 count memory / Память подсчёта UTF-16

Implemented allocation-free count queries and boxed String length validation;
see [UTF16_STRINGS.md](UTF16_STRINGS.md). Проверка без выделений добавлена;
этапы 1–9 остаются открытыми. Linux minimal Release: 822/822 CTests passed. Generated native-test launchers
restore executable mode before exec because the workspace resets file modes;
test bodies and assertions are unchanged. Other-platform acceptance remains open.

### v0.410 — UTF-16 buffer preflight / Проверка ёмкости UTF-16

Valid short buffers now publish required length without allocation or writes;
malformed input and overlapping copy behavior are preserved.
[Details / Подробности](UTF16_STRINGS.md). All nine stages remain open.

Validation v0.410 / Проверка: Linux minimal Release 822/822; AGG Release
4/4 focused string tests; heap/global ASan+UBSan 4/4. Generated native launchers
restore workspace executable permissions; stack ASan and LSan remain disabled.
No other-platform runtime or complete stage acceptance is claimed.

### v0.411 — one UTF-16 snapshot allocation / Одно выделение снимка

The sufficient-capacity C API copy reserves the measured UTF-16 size exactly,
removing geometric reallocation and transient old/new decoded arrays. Snapshot
semantics for overlapping input/output remain. A 257-unit regression allowing
exactly one allocation fails on v0.410 and passes after this change.
Копирование резервирует точный размер снимка одним выделением памяти; перекрытие
буферов поддерживается. Все девять стадий остаются открытыми.

Validation v0.411 / Проверка: minimal Release 822/822; AGG Release 4/4;
heap/global ASan+UBSan 4/4 string tests. Strict C89 public-header syntax passed.
Native test launchers restore executable modes; stack ASan/LSan are disabled.
Other platforms and complete Flash compatibility remain unverified.

### v0.412 — loaded parseInt / Загруженный parseInt

Separate SWF4–8 parsing now uses radix-before-text coercion, explicit-base
validation, raw hex/octal and counted-prefix rules; unloaded host behavior stays.
[EN](GLOBAL_PARSING.md) / [RU](GLOBAL_PARSING.ru.md). All stages remain open.
User reconfirmed SWF ≤8 only on 16 October; AVM2/AS3/SWF9+ are outside this scope.

Validation v0.412 / Проверка: Linux minimal Release 823/823 CTests; AGG Release
and heap/global ASan+UBSan each passed all three global-parsing executables.
Native launchers restore workspace executable modes; stack ASan/LSan disabled.
Other-platform runtime and all nine stage acceptance remain open.

### v0.413 — loaded parseFloat / Загруженный parseFloat

Separate SWF4–8 decimal accumulation now preserves pinned decimal rounding,
multiple-dot, missing-argument and wrapped-exponent behavior with counted scans.
[EN](GLOBAL_PARSING.md) / [RU](GLOBAL_PARSING.ru.md). All stages remain open.

Validation v0.413 / Проверка: minimal Release 824/824; AGG Release and
heap/global ASan+UBSan each passed all four global-parsing executables.
Native mode-restoring launchers used; stack ASan/LSan disabled.
Other-platform runtime acceptance and all nine stages remain open.

### v0.414 — parsing work/GC/JIT / Бюджет, GC и JIT разбора

Loaded numeric scans share nested AVM1 work and saturated counters. Exact quota,
allocation-failure cleanup and real interpreted/attached/automatic native call
regressions added. [EN](GLOBAL_PARSING.md) / [RU](GLOBAL_PARSING.ru.md).
All nine stages remain open; no complete decoder/coercion budget is claimed.

Validation v0.414 / Проверка: minimal Release 827/827; AGG Release 7/7 and
heap/global ASan+UBSan 7/7 parsing/JIT tests. Native mode-restoring launchers
used; stack ASan/LSan disabled. All nine stage acceptances remain open.

### v0.415 — numeric leading whitespace / Ведущие пробелы чисел

Loaded Number/ToNumber and parseFloat now share Flash's four-unit leading-space
policy; host rules stay. SWF4 invalid-zero vs SWF5–8 NaN, counted surrogate/NUL,
traced GC and actual native entry regressions added.
[EN](GLOBAL_PARSING.md) / [RU](GLOBAL_PARSING.ru.md). All nine stages remain open.

Validation v0.415 / Проверка: minimal Release 829/829; AGG Release 9/9 and
heap/global ASan+UBSan 9/9 parsing/whitespace/JIT tests. Native mode-restoring
launchers used; stack ASan/LSan disabled. Other-platform acceptance remains open.

### v0.416 — shared decimal coercion / Общее десятичное преобразование

Loaded Number/ToNumber/numeric operands share reference-ordered decimal
accumulation with parseFloat; strict SWF5–8, relaxed SWF4 and raw integer radix
policies retained. Primitive decimal conversion removes temporary allocations.
[EN](GLOBAL_PARSING.md) / [RU](GLOBAL_PARSING.ru.md). All nine stages remain open.

Validation v0.416 / Проверка: minimal Release 832/832; AGG Release 12/12 and
heap/global ASan+UBSan 12/12 parsing/decimal/whitespace/JIT tests. Native launchers
restore workspace executable modes; stack ASan/LSan disabled. No other-platform
runtime acceptance or complete stage closure is claimed.

### v0.417 — apply preparation roots / Корни подготовки apply

Boxed receiver and partially captured arguments survive real script-getter GC.
Counted strings, cycles, errors/exceptions and retry covered in host/SWF4–8.
[EN](FUNCTION_APPLY.md) / [RU](FUNCTION_APPLY.ru.md). All stages remain open.

Validation v0.417 / Проверка: minimal Release 833/833; AGG Release 2/2 and
heap/global ASan+UBSan 2/2 apply/function tests. Generated native launchers restore
workspace executable modes; stack ASan/LSan disabled. Foreign runtime acceptance
and all nine stages remain open.

### v0.418 — loaded apply length / Длина загруженного apply

Primitive lists supply zero arguments; own raw length uses version casing and
AVM1 Int32 conversion, with rooted collecting callbacks. Loaded negative/large
lengths remain explicitly bounded. [EN](FUNCTION_APPLY.md) / [RU](FUNCTION_APPLY.ru.md).
All nine stages remain open.

Validation v0.418 / Проверка: minimal Release 834/834; AGG Release 3/3 and
heap/global ASan+UBSan 3/3 apply/function tests. Native launchers restore workspace
executable modes; stack ASan/LSan disabled. Other-platform acceptance remains open.

### v0.419 — apply property capture / Чтение свойств apply

Loaded native Number/Boolean/String/Date lists use ordinary named properties,
original getter receiver and retained snapshots across mutation/GC/failure.
[EN](FUNCTION_APPLY.md) / [RU](FUNCTION_APPLY.ru.md). All stages remain open.

Validation v0.419 / Проверка: minimal Release 835/835; AGG Release 4/4 and
heap/global ASan+UBSan 4/4 apply/function tests. Native mode-restoring launchers
used; stack ASan/LSan disabled. Other-platform runtime acceptance remains open.

### v0.420 — incremental apply work / Постепенный apply с бюджетом

Loaded positive Int32 lists grow rooted capture under shared work; the former
65536 cap is removed. C/script 65537 slots, huge bounded allocation, OOM/unwind
and real native CallMethod checks added. Host/negative-length policy retained.
[EN](FUNCTION_APPLY.md) / [RU](FUNCTION_APPLY.ru.md). All stages remain open.

Validation v0.420: Linux minimal 838/838; AGG 7/7; heap/global ASan+UBSan 7/7.
Generated native-mode launchers compensate for workspace executable-mode resets.
Stack ASan and LeakSanitizer are disabled in this environment. Other platforms
and completion of all nine stages remain unverified/open.

## v0.421 — borrowed adapters and non-callable targets

Loaded SWF4–8 Function.call/apply return undefined when their borrowed receiver
has no invocation callback. Receiver boxing and apply length/index preparation
still happen first: getter errors, counted exceptions and quota exhaustion are
preserved. Host API behavior remains UNSUPPORTED for the same non-callable target;
public direct invocation and callable C/script/remote interfaces retain dispatch.
The behavior follows the pinned Ruffle function.rs reference linked above.

`function_borrowed_adapters` reproduces the old failure and checks all loaded
versions plus host behavior, actual GC in a script getter, counted exception
forwarding, retry, callable dispatch and quota-before-result ordering.
`jit_function_apply` also executes both borrowed adapters through interpreted,
attached and automatic native CallMethod paths. Complete super-adapter semantics,
full Function compatibility and all nine roadmap stages remain open.

Validation v0.421: Linux minimal 839/839; AGG 9/9; heap/global ASan+UBSan
9/9, including remote-function regression. Generated executable-mode launchers
were used; stack ASan/LeakSanitizer remain disabled. No other OS certification.

## v0.422 — super facades require direct dispatch

Loaded Function.call/apply treat a retained super facade as a non-function even
though FlashVM exposes a native callback for direct superclass invocation.
Argument preparation still precedes undefined: script index getters run, may
collect, and propagate errors/counted exceptions. Host borrowed invocation and
public direct invocation of the facade keep their previous parent dispatch.
This follows the pinned Ruffle function.rs explicit as_function/direct-super
separation; it does not certify every super or Function behavior.

`function_super_adapters` first failed against v0.421, then checks loaded SWF5–8
and host mode, both adapters, parent side effects, real getter GC, errors,
embedded-NUL exceptions, retry, direct invocation and root/work cleanup.
Negative signed apply lengths remain explicitly UNSUPPORTED: the reference casts
them to an allocation size, so treating them as zero is not supported by that
source. All roadmap stages remain open.

Validation v0.422: Linux minimal 840/840; AGG 13/13; heap/global ASan+UBSan
13/13, including direct super/owner/prototype and remote-function regressions.
Generated executable-mode launchers were used. Stack ASan/LeakSanitizer remain
disabled; no additional operating system or complete-stage acceptance is claimed.

## v0.423

v0.423 adds a shared allocation-free stored-name selector using the existing
pinned Flash UTF-16 lowercase comparator. Loaded SWF4–6 own membership, attribute
queries and ordinary prototype-chain reads accept equivalent spelling. Host and
SWF7–8 keep exact names. Data, accessor and native method tables are covered;
queries never execute getters. Wrapped native methods use their stored spelling,
so reading a case variant preserves Function identity. Existing own assignments
select stored spelling; default intrinsic __proto__ aliases select its canonical
name. This avoids introducing a duplicate during a legacy update.

`object_property_case_queries` failed on v0.422 and covers SWF4–8/host, ASCII,
U+00C4/U+00E4, embedded NUL and lone-surrogate names, inherited reads vs own
membership, hidden flags, no getter/method execution, wrapped method identity,
legacy updates and real GC. Existing prototype/query tests remain regressions.
Reference: Ruffle commit 2372a4e148a67d68efd796f4477b3cddd4f880cd,
[script_object.rs](https://github.com/ruffle-rs/ruffle/blob/2372a4e148a67d68efd796f4477b3cddd4f880cd/core/src/avm1/object/script_object.rs)
uses activation.is_case_sensitive() for property membership and access.

This is a tested subset, not full name compatibility. Case-equivalent duplicate
slots supplied through raw/internal APIs prefer exact spelling and then map order;
Flash collision order is not certified. Flag mutation/deletion, inherited setter
spelling, watchers, definition APIs, extension metatables and full super membership
still need coordinated work. Linear folded lookup is not fully work-budgeted.
The original binary SWF corpus could not be restored through the text-only reader;
no new original-SWF pass count is claimed. All nine stages remain open.

Loaded SWF5+ no longer stores a synthetic ordinary this slot: activation-cell
lookup preserves the SWF5 local special-name rule (pinned function.rs load_this
sets registers only). Existing this/interpreter/JIT tests remain unchanged. The
coordinate test now expects folded public reads in SWF4–6; its coordinate
conversion assertions are retained. The class GC fixture uses ParentClass instead
of Super, which now correctly collides with the local implicit super name.

Validation v0.423: Linux minimal 841/841; AGG 8/8; heap/global ASan+UBSan
8/8. Generated native-mode launchers compensate for workspace mode resets.
Stack ASan/LeakSanitizer remain disabled. Other platforms and all stages open.

## v0.424 — mutate the selected own spelling

Flag updates and deletion select the own stored spelling before mutation. A
legacy alternate name now modifies/removes the same data, accessor or method
as its read and membership query. DONT_DELETE is checked before erasure; successful
deletion clears matching attributes, and inherited properties remain untouched.
Selection snapshots the name before erasing tables and remains inside the C API
allocation-failure boundary. Assignment shares the selector introduced here.
Host/SWF7–8 exact spelling and the pre-existing flags-only API policy remain.

`object_property_case_mutation` reproduced v0.423's mismatched flag update. It
checks SWF4–8/host, data/accessors/methods, NUL/Unicode names, DONT_DELETE failure,
clear/retry/delete, stale flags, inherited ownership, no callback execution and GC.
Inherited setter/watch/definition/collision/budget and full super semantics are
still open; this does not complete a roadmap stage.

Validation v0.424: all 842 Linux minimal cases passed (840 initial successes;
two process tests initially hit workspace child-executable PermissionError, then
passed 2/2 after restoring mode). AGG 6/6; heap/global ASan+UBSan 6/6. Generated
mode launchers used; stack ASan/LeakSanitizer disabled. Other OS/stages open.

## v0.425 — inherited setter selection and native execution

The ordinary setter chain now finds data/accessors with the same versioned name
selector as reads. Own data still shadows inherited setters; host/SWF7–8 exact
matching remains. Setter activation snapshots the accessor's stored name, not the
requested variant. Script setter re-resolution and root ownership therefore refer
to the actual descriptor even when callbacks delete it and detach the prototype.

`object_property_case_setter` first failed on v0.424. It checks counted names with
NUL across SWF4–8/host, receiver/owner/name identity, real GC, owner detachment and
descriptor deletion, plain errors, counted exceptions and invocation/root cleanup.
`jit_property_case_setter` executes the same cases via SetMember in interpreted,
attached and automatic JIT modes and asserts native entries. The allocator sweep
`object_property_case_allocation` covers flags/delete/own data updates, failures
through success, unchanged values/flags on OOM and restored root/setter metadata.
Watchers, definition APIs, duplicate-order semantics, complete scope/name rules
and folded traversal work accounting remain open. All nine stages remain open.

Validation v0.425: Linux minimal 845/845; AGG, NO_OS_PORTS and heap/global
ASan+UBSan 7/7 each. Native entry assertions run on available Linux x64; the
NO_OS_PORTS configuration is a Linux-hosted build, not another OS run. Generated
mode launchers used; stack ASan/LeakSanitizer disabled. All stages remain open.

## v0.426 — own membership through super

Loaded super facade own-membership now delegates to its retained receiver,
matching pinned script_object.rs has_own_property. The query does not inspect
private facade metadata or enumerate/read parent properties. It preserves the
receiver's SWF casing. Host facade behavior remains unchanged. Nested/malformed
receiver-facade chains have a bounded iterative traversal instead of recursive
C++ calls; malformed cycles return [FVM_ERROR](../include/flashvm/flashvm.h#L45).

`object_super_membership` failed against v0.425 and covers loaded SWF5–8 plus
host, direct C and borrowed Object.hasOwnProperty.call, counted NUL names,
exact/folded spelling, inherited/missing properties and a throwing AVM1 getter
which membership never invokes. Real GC, malformed-cycle rejection/recovery and
queue transfer to another loaded context are checked. The destination repeats
the queries after collecting. Full super enumeration/flags/deletion/definitions,
independent Flash validation, other transports/platforms and all stages remain
open. This is a query-only compatibility change.

Validation v0.426: Linux minimal 846/846; AGG, Linux-hosted NO_OS_PORTS and
heap/global ASan+UBSan 5/5 each. Generated native-mode launchers used; stack
ASan/LeakSanitizer disabled. No independent Flash or other OS certification.

## v0.427 — watcher name selection

Loaded SWF4–6 watch replacement, dispatch, raw old-value lookup and unwatch use
Flash name equivalence. The callback receives the requested counted spelling,
not the stored property spelling. Own-property selection now happens after the
watcher returns, so callback mutation is resolved against the current table.
Host/SWF7–8 keep exact watcher names. Getter-free old-value lookup still preserves
virtual stored data, numeric slots and lazy native methods.

`object_property_case_watch` failed on v0.426's callback-name assertion. It checks
SWF4–8/host, NUL names, old/new/userData arguments, single-record replacement,
case-varied unwatch, self-removal followed by real GC, errors/counting exceptions
and running/root cleanup. Primary reference: pinned script_object.rs watch,
unwatch and call_watcher, which passes the requested name to Watcher.call.
Exception-side writeback, watcher recursion identity/collision details, complete
movie-clip watch behavior and budgeted folded traversal remain open. The existing
exception policy is retained here; no complete stage is claimed.

Validation v0.427: Linux minimal 847/847; AGG, Linux-hosted NO_OS_PORTS and
heap/global ASan+UBSan 5/5 each. Generated mode launchers used; stack ASan and
LeakSanitizer disabled. Other OS execution and all-stage acceptance remain open.

## v0.428 — case-aware virtual replacement

Loaded SWF4–6 addProperty selects an existing own stored spelling before checking
attributes and replacing its descriptor. Stored data and flags survive replacement;
a variant does not create a second virtual property beside the original data.
Host/SWF7–8 preserve distinct names. The existing null-setter and rollback rules
are retained. This follows pinned script_object.rs add_property_with_case.

`object_property_case_definition` first failed on v0.427. It checks SWF4–8/host,
NUL names, retained flags/data, a collecting script getter, no premature getter
execution and writable retained data with a null setter. An allocation sweep runs
through failure to successful definition, checking previous values/flags and roots.
`jit_property_case_watch` additionally checks requested watcher names, collecting
self-removal and errors via interpreted/attached/automatic native SetMember, with
actual native-entry assertions. Native C definitions, collisions, watcher throw
writeback, complete property semantics and all stages remain open.

Validation v0.428: Linux minimal 850/850; AGG, Linux-hosted NO_OS_PORTS and
heap/global ASan+UBSan 8/8 each. Generated mode launchers used; stack ASan and
LeakSanitizer disabled. No other OS or complete-stage certification.

## v0.429 — rooted C definitions and stored names

Rooted native method/accessor definition selects the existing own spelling in
loaded SWF4–6 before applying the existing conflict policy. Replacing a method or
accessor no longer introduces a hidden case-equivalent duplicate; a data/accessor
conflict which fails for exact spelling also fails for its equivalent name.
Host/SWF7–8 keep distinct names. C89 signatures and ABI are unchanged.

`object_property_case_native` reproduced v0.428's duplicate-method failure. It
checks SWF4–8/host, counted NUL names, replacement callbacks/capture roots, method
and accessor table identity, rejected data conflicts, actual GC and invocation of
a previously pinned Function which retains its old callback/capture. Native API
policy is an embedding contract aligned with loaded lookup; it is not an Adobe C
API claim. Stale unexported method caches, full callback lifetime/collision rules,
watcher exception semantics and all stages remain open.

Validation v0.429: Linux minimal 851/851; AGG, Linux-hosted NO_OS_PORTS and
heap/global ASan+UBSan 4/4 each. Generated mode launchers used; stack ASan and
LeakSanitizer disabled. Other OS and complete-stage acceptance remain open.

## v0.430 — method cache capture release

v0.430 invalidates stale lazy Function wrappers after a successful native method
replacement, method deletion, ordinary data overwrite or native accessor
replacement. Method-table entries shadowed by published data/accessors are also
removed. Cleanup happens after fallible publication, preserving the old entry and
wrapper on OOM. Identical callback/userdata/root definitions keep Function identity.

[GC:] A retained or pinned Function owns its own callback capture. Removing the
owner's cache does not change that exported Function or its callable behavior.
An unexported wrapper no longer keeps its obsolete capture alive solely through
a pinned owner object. This applies to host and loaded contexts; existing naming,
readonly and deletion checks still run first. No public ABI change.

`gc_method_cache` first failed on v0.429. Across host/SWF4–8 it tests all four
operations with and without a pinned old Function, identical-definition identity,
actual collection, safe live-registry checks before dereferencing, old callback
invocation while pinned and release after unpin. `gc_method_cache_allocation`
sweeps every failure through success in host/SWF6/SWF8, checking old value,
Function identity and capture retention on OOM, then release on success.

This is not complete callback or GC certification. Global registration caches,
other wrapper/resource subsystems, finalizer resurrection and concurrent RPC
lifetimes require their own acceptance. All nine roadmap stages remain open.

Validation v0.430: Linux minimal 853/853; AGG, Linux-hosted NO_OS_PORTS and
heap/global ASan+UBSan 6/6 each. Generated mode launchers used; stack ASan and
LeakSanitizer disabled. Other OS and complete-stage acceptance remain open.

## v0.431 — raw Array length in case-varied watchers

Getter-free watcher old-value lookup recognizes Array resource length with the
same counted Flash case rule as ordinary loaded names. SWF4–6 writing LENGTH
while watching length receives old length 3, requested name LENGTH and new value
5; returning 4 resizes the Array to four elements. SWF7–8 preserve distinct names;
host native-length watch policy is unchanged. NUL suffixes remain distinct.

`array_case_watch_length` failed on v0.430's old-value assertion, then checks
host/SWF4–8, callback arguments, actual getter-free resource value, real GC,
resize and NUL-suffix isolation. `jit_array_case_watch_length` repeats resize via
interpreted, attached and automatic native SetMember with native-entry assertions.
This supplements the pinned watcher/property-name reference; complete Array
accessor overrides, exception writeback, budgets and all stages remain open.

Validation v0.431: Linux minimal 855/855; AGG, Linux-hosted NO_OS_PORTS and
heap/global ASan+UBSan 5/5 each. Generated mode launchers used; stack ASan and
LeakSanitizer disabled. Other OS execution and complete-stage acceptance open.

## v0.432 — thrown watcher assignment

v0.432 completes loaded Object/Array assignment after a script watcher throws:
the assigned value becomes undefined. A successful own write then returns the
original exception; readonly data stays unchanged and still returns the exception.
Own virtual setters run with undefined and the original watcher exception wins
over a later setter exception. Inherited virtual dispatch returns the setter's
result, consuming the watcher exception when the setter succeeds; its own throw
is propagated. Host watcher failure policy is unchanged.

The source basis is Ruffle commit 2372a4e148a67d68efd796f4477b3cddd4f880cd:
[object.rs set_internal](https://github.com/ruffle-rs/ruffle/blob/2372a4e148a67d68efd796f4477b3cddd4f880cd/core/src/avm1/object.rs)
and [script_object.rs call_watcher](https://github.com/ruffle-rs/ruffle/blob/2372a4e148a67d68efd796f4477b3cddd4f880cd/core/src/avm1/object/script_object.rs).
The latter changes a thrown watch value to undefined; set_internal continues
assignment and treats inherited setters separately from own set_local.

[GC:] [FVM_WatchWriteScope](../src/core/watch_write_scope.hpp#L9) saves the thrown graph before clearing pending state.
Its explicit root frame protects counted strings, objects and cycles through
setter execution and collection. Destruction restores pending ownership before
unlinking the saved frame. It unwinds before the enclosing lookup-owner root.
Saving may allocate; failure before suspension leaves the original pending
exception intact. Ordinary non-throwing writes allocate no saved-value vector.

`object_watch_throw` first failed on v0.431. Host/SWF4–8 cover named data,
Object/Array numeric slots, readonly data, own/inherited script accessors, setter
success/throw and error priority. A self-cyclic object thrown by the watcher
survives a real collecting setter; pending state is suspended inside that setter.
Existing counted-string/interpreter/native watch fixtures now expect undefined
writeback for loaded throws. Raw runtime [FVM_ERROR](../include/flashvm/flashvm.h#L45) and allocation failures retain
fail-fast handling; their equivalence to reference errors is not certified.
Custom native length/resource setters, metatables, recursion limits and complete
watcher/SWF compatibility require further checks. All nine stages remain open.

Validation v0.432: Linux minimal 856/856; AGG, Linux-hosted NO_OS_PORTS and
heap/global ASan+UBSan 6/6 each. Generated native-mode launchers used; stack ASan
and LeakSanitizer disabled. Other operating systems and all stages remain open.

## v0.433 — Array growth excludes inherited virtual dispatch

An indexed loaded Array write now resolves whether a virtual property is inherited
before growing length. Inherited setters, including getter-only virtual properties,
do not enter Array.set_local, so they do not grow the receiver. Own writes retain
growth before readonly checks and own setter invocation. This refines the earlier
blanket growth-before-setter policy. Pinned object.rs set_internal dispatches
inherited setters before script_object.rs set_local performs native Array growth.

`array_inherited_setter_length` failed on v0.432: an inherited index 5 setter saw
length 6 instead of 0. Host/SWF4–8 checks own/inherited dispatch, real GC, setter
throws, thrown watchers and priority/consumption rules; inherited writes leave no
own slot. The native fixture repeats all loaded cases in interpreter/attached/
automatic JIT modes, asserting native entry counts and length inside the setter.
Full Array side effects, resource-specific errors, malformed graphs and work
accounting remain open. No complete stage or platform certification is implied.

Validation v0.433: Linux minimal 858/858; AGG, Linux-hosted NO_OS_PORTS and
heap/global ASan+UBSan 5/5 each. Generated native-mode launchers used; stack ASan
and LeakSanitizer disabled. Other OS and all-stage acceptance remain open.

## v0.434 — getter-only dispatch and deferred-error acceptance

A loaded named write through an inherited native getter-only virtual property
now consumes the watcher exception, as inherited call_setter with no setter does.
It leaves no own value and does not execute the getter. Own getter-only properties
still return the watcher exception. Numeric dispatch already followed this rule.
`object_watch_getter_only` reproduced v0.433's named-path mismatch and checks
SWF4–8, own/inherited/numeric/named variants, counted exceptions and real watch GC.

`jit_object_watch_throw` executes the complete data/readonly/own/inherited setter
matrix with cyclic thrown objects and collecting setters in interpreter, attached
and automatic JIT, asserting actual native entry counts. Allocation failures are
swept until the first completed throw-writeback in `object_watch_throw_allocation`:
host/SWF4–8 retain old data on OOM, preserve an already pending exception when
suspension or subsequent preparation fails, clear state and retry. Saved exception
payload and root/watch/setter cleanup are checked after every boundary. These
checks cover own raw writes, not every allocator failure inside a setter.
Other error mappings, resource setters, recursion/collision limits and all nine
roadmap stages remain open. Native-accessor policy remains an embedding contract.

Validation v0.434: Linux minimal 861/861; AGG, Linux-hosted NO_OS_PORTS and
heap/global ASan+UBSan 6/6 each. Generated native-mode launchers used; stack ASan
and LeakSanitizer disabled. Other OS execution and all-stage acceptance open.

## v0.435 — borrowed definitions on super

Loaded borrowed Object.addProperty and Object.watch acknowledge valid arguments
on a super facade without storing descriptors/watchers on it. Object.unwatch
returns false for that facade. Name coercion and argument validation still run,
including errors from a coercion callback. Loaded watch rejects a super facade
as its callback: super has direct-call machinery, not ordinary Function identity.
Host behavior is retained. Direct super.method calls still bind the underlying
receiver; this change concerns explicitly borrowed methods with this = super.

`object_super_definitions` reproduced v0.434's stored accessor. It checks SWF5–8
and host, counted NUL names, accepted/rejected arguments, exact coercion counts,
coercion exceptions, descriptor/watcher absence, callback rejection and GC.
Primary references: pinned globals/object.rs add_property/watch/unwatch and
script_object.rs add_property_with_case/watch/unwatch, which decline mutation
of NativeObject::Super. Full facade reflection, native definition APIs, accessor
callback projection and all roadmap stages remain open.

Validation v0.435: Linux minimal 862/862; AGG, Linux-hosted NO_OS_PORTS and
heap/global ASan+UBSan 5/5 each. Generated native-mode launchers used; stack ASan
and LeakSanitizer disabled. Other OS execution and all-stage acceptance open.

## v0.436 — super is not a virtual Function callback

Loaded script-property getter/setter dispatch now excludes super facades from
ordinary Function callbacks. A non-function getter uses retained property data;
a non-function setter has no executable side effect and writable data still
updates. The facade remains valid as an Object argument to addProperty. Host
behavior and explicit direct superclass invocation remain unchanged. Pinned
script_object.rs call_getter/call_setter require as_function before execution;
Property retains data independently of getter/setter objects.

`object_super_accessors` first failed on v0.435's retained-data read. Across
host/SWF5–8, a constructor side effect detects accidental parent execution during
get/set, real GC checks descriptor-held facade graphs, direct super still executes
the parent, and queue transfer to another context repeats the retained-data and
side-effect checks after GC. `jit_object_super_accessors` executes GetMember and
SetMember in interpreter, attached and automatic JIT, asserting native entries.
This covers ordinary descriptor dispatch, not complete super/reflection or RPC
semantics. Callback/resource equivalence and all nine stages remain open.

Validation v0.436: Linux minimal 864/864; AGG, Linux-hosted NO_OS_PORTS and
heap/global ASan+UBSan 6/6 each. Generated native-mode launchers used; stack ASan
and LeakSanitizer disabled. Other OS and all-stage acceptance remain open.

## v0.453 — resolver status and original native interfaces

Resolver discovery now reports presence separately from callback status. An
actual [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) from a resolver, returned method or revoked RPC interface
propagates unchanged; it cannot masquerade as an absent hook or trigger fallback.
Existing interpreter/JIT tests cover resolver and callee NOT_FOUND, including
super dispatch and callback counts. object_resolve_rpc checks SWF6/8 with two
independent runtimes, source context served exclusively by the broker thread,
original native callback/userdata, cyclic receivers, counted NUL/Unicode names,
exceptions, unsupported/not-found errors, recovery and revocation over one port.
NO_OS_PORTS skips the socket-specific test; it is not network evidence there.

The C89 property_resolve embedding tutorial returns an original C Function for
an absent sum method, checks GC capture ownership and prints sum = 42. Its RU/EN
READMEs explain building/running and link the separate process/thread/LAN RPC
tutorial. This does not establish full distributed graph or variable resolution
semantics. All nine stages and foreign OS acceptance remain open.

Validation v0.453: complete Linux minimal 895/895; AGG, Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 7/7 selected checks each. The socket
case is skipped in NO_OS_PORTS. Executable-mode launchers applied; stack ASan
and LeakSanitizer disabled. Other OS runs and all stages remain open.

## v0.454 — bare global scope excludes missing-property resolvers

Loaded ordinary variable lookup checks global property presence before reading.
Missing bare names no longer execute global __resolve; explicit C/global member
reads retain resolver behavior. Registered native fallback remains available,
while inherited undefined is an existing binding and suppresses that fallback.
The unloaded host path is unchanged. Reference: Ruffle scope.rs resolve at
[2372a4e](https://github.com/ruffle-rs/ruffle/blob/2372a4e148a67d68efd796f4477b3cddd4f880cd/core/src/avm1/scope.rs).
object_resolve_global_scope first failed on the previous callback invocation;
it checks SWF4–8, direct lookup/GetVariable/CallFunction, explicit global reads,
native fallback, inherited undefined and interpreter/attached/automatic JIT with
actual native entries. This is scope exclusion, not full scope compatibility.

Validation v0.454: Linux minimal 896/896; AGG, Linux-hosted NO_OS_PORTS and
heap/global ASan+UBSan 4/4 targeted checks each. Stack ASan/LeakSanitizer
disabled; all stages and foreign OS acceptance remain open.

## v0.455 — global undefined retains binding identity

The C global getter snapshots property-chain presence before invoking a getter.
Own/inherited undefined and a getter deleting its own binding suppress registered
native fallback for that read. A later read after deletion can find the native
Function. Versioned property selection is used instead of an exact own-data-only
map test. Missing-property resolver behavior remains available in this explicit
C API. global_undefined_binding reproduced the old fallback and checks host and
SWF4–8, own/inherited data, native getters, deletion and folded spelling. This
is a C namespace precedence fix, not complete global/variable compatibility.

Validation v0.455: complete Linux minimal 897/897; AGG, Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 3/3 targeted checks each. Stack
ASan/LeakSanitizer disabled; all stages and foreign OS acceptance remain open.

## v0.456 — native global names use loaded case selection

Registered native global reads, ordinary variable fallback and direct C/global
member calls use the existing versioned property selector: SWF4–6 fold UTF-16
case; host and SWF7–8 stay exact. Wrapping uses the stored registration name so
aliases share one Function identity. global_native_case first failed on an alias
read; it checks host/SWF4–8, ASCII and counted NUL/Unicode, lookup/call APIs,
callback counts and CallFunction in interpreter/attached/automatic JIT. This
covers reads/calls; registration collision/update policy remains separate.

Validation v0.456: complete Linux minimal 898/898; AGG, Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 3/3 targeted checks each. Stack
ASan/LeakSanitizer disabled; all stages and foreign OS acceptance remain open.

## v0.457 — snapshot direct global-call arguments

[fvm_call_bytes](../include/flashvm/value.h#L148) copies arguments into a rooted vector before clearing the output
or resolving a global Function. A result may alias an argument, and callbacks
may mutate the caller's value array without changing the active invocation.
Caller-owned external string buffers must still remain valid for the call.
Registered native callbacks retain their normal GC barrier.
global_call_arguments first failed after caller mutation; host/SWF4–8 check
native/script/getter/resolver routes, counted NUL names and traced strings,
cyclic unpinned arguments, aliased outputs, caller mutation, collecting callbacks,
plain errors/exceptions and root/depth cleanup/reclamation. Host skips __resolve.
This does not establish complete C embedding or concurrent-context safety.

Validation v0.457: complete Linux minimal 899/899; AGG, Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 3/3 targeted checks each. Stack
ASan/LeakSanitizer disabled; all stages and foreign OS acceptance remain open.

## v0.458 — replace native registrations without stale capture roots

Native registration updates retain the selected existing spelling in SWF4–6.
Publication removes a cached wrapper only when callback, userdata, capture or
collector-entry policy changed. An identical registration keeps Function identity;
an explicitly saved old Function retains its original callback/capture. Stale
cache entries no longer keep an otherwise unreachable old capture alive.
The stored name is copied before publication, so allocation failure preserves
the previous registration and cache. Host/SWF7–8 alternate names remain distinct.
global_native_replacement reproduced the stale root and covers versioned updates,
real GC, cycles, saved old Functions, new callbacks and identical registration.
global_native_replacement_allocation sweeps new/new[] boundaries through first
successful replacement, checks old identity/root retention on OOM and retry/GC.
This is not a full allocator/concurrent registration proof; all stages remain open.

Validation v0.458: complete Linux minimal 901/901; AGG, Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 4/4 targeted checks each. Stack
ASan/LeakSanitizer disabled; all stages and foreign OS acceptance remain open.

## v0.459 — wrapper identity includes collector-entry policy

Cached native Function reuse compares collector_entry as well as callback,
userdata and capture. New reads after an internal policy change get a wrapper
with the current policy; saved Functions retain their original policy. Public
native callbacks keep the normal collection barrier. native_wrapper_policy first
failed on stale cache reuse and checks host/SWF4–8, global/method wrappers,
ordinary-to-trusted-to-ordinary changes, saved Function invocation, actual GC
from the trusted fixture and clean roots/depth. The internal fixture does not
expose a public barrier opt-out or establish full concurrent collector safety.

Validation v0.459: complete Linux minimal 902/902; AGG, Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 4/4 targeted checks each. Stack
ASan/LeakSanitizer disabled; all stages and foreign OS acceptance remain open.

## v0.460 — root named-constructor arguments before global lookup

[fvm_construct_bytes](../include/flashvm/value.h#L227) snapshots and roots caller arguments before resolving a
constructor name. Global getters/resolvers can collect or mutate the caller's
array before Function construction; registered C factories also receive the
stable snapshot. The ordinary native barrier remains. Constructor output is
still an Object pointer; no overlapping output-pointer contract is added.
global_construct_arguments first failed after a native factory mutated the
caller array. Host/SWF4–8 cover native/script/getter/resolver factories, counted
NUL names/strings, cyclic unpinned arguments, mutation, collecting lookup/body,
object results, plain errors/exceptions and root cleanup/reclamation. Host skips
__resolve. Complete constructor/allocator/concurrency compatibility remains open.

Validation v0.460: complete Linux minimal 903/903 and AGG 922/922; Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 4/4 targeted checks each. Stack
ASan/LeakSanitizer disabled; all stages and foreign OS acceptance remain open.

## v0.461 — native constructor names use versioned selection

Native constructor lookup and replacement use the same loaded case selector as
properties/native global functions. SWF4–6 alternate spelling selects and updates
the existing registration; host/SWF7–8 remain exact. All allocating stored-name
copying occurs before publication, retaining the old registration/capture on OOM.
native_constructor_case reproduced unsupported alias lookup and checks host,
SWF4–8, ASCII/Unicode/NUL, registration count, factory results and cyclic capture
reclamation after replacement. native_constructor_replacement_allocation sweeps
new/new[] boundaries through first success, verifies the old factory and root on
failure, then retry and GC. This is the native embedding registry, not completion
of ActionNewObject, registerClass, allocators or concurrent context access.

Validation v0.461: complete Linux minimal 905/905. AGG passed 923/924 in
the full run; the remaining timezone driver failed to launch its binary with
PermissionError after an executable-mode reset. Restoring that mode and rerunning
the driver passed 1/1, covering all 924 cases across these runs. Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 4/4 targeted checks each. Stack
ASan/LeakSanitizer disabled; all stages and foreign OS acceptance remain open.

## v0.462 — direct Function construction snapshots arguments

[fvm_function_construct](../include/flashvm/function.h#L85) retains an unpinned input Function and snapshots/roots
arguments before native factory dispatch or script prototype access. A prototype
getter may collect or mutate the caller's array before constructor invocation.
External borrowed string buffers remain caller-owned for the complete call;
ordinary native callbacks retain their GC barrier. No overlapping output-pointer
contract is introduced. function_construct_arguments first failed after native
factory mutation and checks host/SWF4–8, direct script/native construction,
collecting prototype getters, traced NUL strings, cyclic arguments, mutation,
object returns, errors/exceptions and root/depth cleanup/reclamation. The native
constructable entry is an internal fixture for built-in factory dispatch.
Full constructor/allocator/concurrency compatibility and all stages remain open.

Validation v0.462: complete Linux minimal 906/906; AGG, Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 4/4 targeted checks each. Stack
ASan/LeakSanitizer disabled; all stages and foreign OS acceptance remain open.

## v0.463 — validate direct native factory results

Direct Function construction initializes the native factory result to undefined
and publishes only a non-null Object belonging to the calling context. Untouched,
scalar, null-Object and foreign-context results produce ERROR with a null output;
actual callback errors/exceptions remain unchanged. This matches the existing
named-factory object ownership boundary. function_construct_native_result first
failed on an invalid Object and checks host/SWF4–8, valid/invalid output shapes,
untouched output, callback errors, retained exception payloads and GC/root cleanup.
This validates well-formed API pointers, not arbitrary invalid host addresses.
All constructor, allocator, concurrency and foreign OS acceptance remains open.

Validation v0.463: complete Linux minimal 907/907; AGG, Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 3/3 targeted checks each. Stack
ASan/LeakSanitizer disabled; all stages and foreign OS acceptance remain open.

## v0.464 — invoke the retained Function argument snapshot

Direct [fvm_function_invoke](../include/flashvm/function.h#L79) now passes its retained copy to the callback, rather
than the caller's mutable array. The output is cleared after copying, so it may
alias any argument. Validation/OOM errors still clear the output; external string
buffers remain caller-owned. Existing single-frame root layout and native barrier
policy are retained. function_invoke_arguments first failed after callback mutation
and checks host/SWF4–8, native/script/trusted-internal callbacks, implicit global
or explicit unpinned receiver, both aliased argument slots, cyclic inputs, traced
NUL strings, actual GC where permitted, retained successful strings, errors,
pending cyclic exception payloads and post-call reclamation/root cleanup.
Full C embedding, allocator and concurrent collector acceptance remains open.

Validation v0.464: complete Linux minimal 908/908; AGG, Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 4/4 targeted checks each. The duplicate
error-output clear was removed afterwards and the invocation test reran successfully.
Stack ASan/LeakSanitizer disabled; all stages and foreign OS acceptance remain open.

## v0.465 — loaded script constructors ignore returned values

Loaded AVM1 script construction returns its newly allocated receiver regardless
of the script return value. Only the native factory path propagates its Object
result. The unloaded host namespace retains its previous Object substitution.
This follows FunctionObject::construct in pinned Ruffle
[function.rs](https://github.com/ruffle-rs/ruffle/blob/2372a4e148a67d68efd796f4477b3cddd4f880cd/core/src/avm1/function.rs).
function_constructor_return first reproduced replacement of the allocated this.
Host/SWF4–8 test real script bytecode returning undefined/Number/Object/Function/
Array/this, constructor side effects, direct/named C construction, NewObject and
NewMethod in interpreter/attached/automatic JIT with actual native entries and GC.
Two earlier argument-lifetime tests now expect the allocated loaded receiver;
their argument/mutation/GC assertions remain. Full class construction, constructor
identity properties, native callable construction and all stages remain open.

The first full run found two older boxing fixtures relying on script return
substitution. TargetPath now expects undefined for the ignored returned clip and
retains a direct MovieClip positive case; the instanceof callback links the tested
prototype to the actual allocated receiver. GC, exception and callback-count
assertions remain. Final validation v0.465: complete Linux minimal 909/909; AGG,
Linux-hosted NO_OS_PORTS and heap/global ASan+UBSan 8/8 targeted checks each.
Stack ASan/LeakSanitizer disabled; all stages and foreign OS acceptance open.

## v0.466 — script instance constructor identities

Before a loaded script constructor body runs, the new receiver gets own
__constructor__ and, before SWF7, constructor properties pointing to the callee.
Flags are DONT_ENUM only: both are writable/deletable. Forced stored definitions
bypass inherited setters/watchers. A shared private helper stages property/flag
maps before publication and removes exact obsolete own virtual slots afterwards;
OOM preserves the observable receiver's previous metadata. The unloaded host
namespace is unchanged. Reference: FunctionObject::define_constructor_props in
[pinned function.rs](https://github.com/ruffle-rs/ruffle/blob/2372a4e148a67d68efd796f4477b3cddd4f880cd/core/src/avm1/function.rs).
function_constructor_identity reproduced missing own metadata and checks host/
SWF4–8, pre-body visibility, inherited accessor traps, flags, hidden enumeration,
write/delete, real GC, serialized graph identity without destination installation,
and actual NewObject entries in interpreter/attached/automatic JIT. Registered
MovieClip construction, native factory identities and all stages remain open.

Validation v0.466: complete Linux minimal 910/910; AGG, Linux-hosted NO_OS_PORTS
and heap/global ASan+UBSan 6/6 targeted checks each. Stack ASan/LeakSanitizer
disabled; all stages and foreign OS acceptance remain open.

## v0.467 — registered MovieClip constructor identities

Attach, duplicate and authored sprite placement now define constructor identities
before invoking a registered class, after initObject processing. The explicit
symbol-movie version selects the pre-SWF7 own constructor property, independently
of ambient SWF and destination context; old libraries keep ambient fallback.
SWF7+ initObject constructor data remains untouched, while __constructor__ and
legacy constructor are forced hidden identities. Constructor exceptions retain
the published clip and metadata. Unregistered/default clip construction is not
changed. Reference: post_instantiation / construct_on_existing in pinned Ruffle
[display_object/movie_clip.rs](https://github.com/ruffle-rs/ruffle/blob/2372a4e148a67d68efd796f4477b3cddd4f880cd/core/src/display_object/movie_clip.rs).
movieclip_constructor_identity reproduced missing pre-body metadata. It checks
source SWF5–8 vs ambient6/8, both registration environments, init collisions,
attach/duplicate/authored placement, callback exceptions, GC and graph transfer
without destination standard installation. constructor_identity_allocation sweeps
new/new[] failures through first success for SWF4–8 data/accessor/native-method
slots, preserving old values/flags/cache identity/captures on OOM, retry, forced
replacement, no callbacks, counted strings and release of obsolete cyclic roots.
This is not full display lifecycle or all-allocator/concurrent acceptance.

Validation v0.467: complete Linux minimal 912/912 and AGG 931/931; Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 6/6 selected checks each. Stack
ASan/LeakSanitizer disabled; all stages and foreign OS acceptance remain open.

## v0.468 — stored script constructor prototypes

Loaded Function construction reads own stored prototype data, skipping accessors,
inherited fields and __resolve. The shared class-prototype reader now includes
retained script-virtual data, so instanceof/Implements use the same raw value.
A C native accessor without retained data yields undefined. Host construction
keeps ordinary prototype lookup. Explicit fn.prototype still executes getters.
Reference: ScriptObject::prototype/get_data in pinned Ruffle
[script_object.rs](https://github.com/ruffle-rs/ruffle/blob/2372a4e148a67d68efd796f4477b3cddd4f880cd/core/src/avm1/object/script_object.rs).
function_constructor_stored_prototype reproduced the wrong constructed prototype.
It checks host/SWF4–8, retained Object/primitive virtual data, throwing getters,
native accessors, inheritance, legacy spelling, resolver exclusion, GC, instanceof
and actual NewObject entries in three modes. The old NewObject fixture now checks
that explicit reads invoke its getter while construction does not; all argument,
GC and exception assertions remain. This supersedes earlier assumptions about
loaded prototype-getter execution, while their argument snapshots remain needed.
Native-method-backed prototype fields, registered clip prototype selection and
full class compatibility remain open.

Validation v0.468: complete Linux minimal 913/913; AGG, Linux-hosted NO_OS_PORTS
and heap/global ASan+UBSan 8/8 targeted checks each. Stack ASan/LeakSanitizer
disabled; all stages and foreign OS acceptance remain open.

## v0.469 — registered clip stored prototypes use source-movie policy

Known-SWF registered clip construction reads the class's own stored prototype
value, bypassing accessors/inherited fields/resolvers. Retained virtual Object
data remains the live prototype; absent/primitive data yields no Object prototype
instead of rejecting the attachment. The raw field selector accepts an explicit
source-movie version, so SWF6 alternate spelling works under an ambient SWF8 and
SWF8 remains exact under SWF6. Unknown-version unloaded host libraries retain
ordinary lookup. Reference: post_instantiation's constructor.prototype call in
pinned display_object/movie_clip.rs and ScriptObject::prototype/get_data.
movieclip_constructor_stored_prototype reproduced the incorrect receiver chain.
Source6/8 × ambient6/8 cover retained virtual Object/Number, native accessor,
inherited/mixed/missing fields, direct primitive data and throwing getter/resolver
traps across attach/duplicate/authored placement, callback counts, GC and clean
state. Transfer to an opposite-version context without standard installation
checks the new clip against the independently cloned existing clip's prototype;
the custom C native accessor case is excluded from graph transfer. The original
script attachment is dropped, as required by the existing graph contract.
This does not certify primitive __proto__ reflection, native-method-backed
prototype fields, all class lifecycle behavior or any foreign OS.

Validation v0.469: complete Linux minimal 914/914 and AGG 933/933; Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 6/6 selected checks each. Stack
ASan/LeakSanitizer disabled; all stages and foreign OS acceptance remain open.

### v0.470 — own native-method class prototype bridge

Getter-free own prototype reads now materialize the same cached Function value
as public member reads for native-method-backed fields, without invoking the
callback. Data/accessor precedence, source-version spelling and own-only lookup
remain unchanged. The helper returns [FVM_Result](../include/flashvm/flashvm.h#L42) so wrapper failures propagate
through construction, InstanceOf, ImplementsOp and registered clip selection.
Extended function_constructor_stored_prototype covers cold/warm caches, host
and SWF4–8, GC, instanceof and three NewObject modes. Extended
movieclip_constructor_stored_prototype covers source6/8 × ambient6/8,
attach/duplicate/authored placement and zero callback invocations. This custom
C method is excluded from graph-transfer assertions. Extends deliberately
retains ordinary superclass.prototype reads, as pinned Ruffle action_extends
requires. Primitive __proto__ reflection, all stages and foreign OS acceptance
remain open.

Validation v0.470: complete Linux minimal 914/914 and AGG 933/933; Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 4/4 selected checks each. Stack
ASan/LeakSanitizer disabled.

### v0.471 — loaded Number receiver before ToNumber

Loaded Number now allocates its receiver using own stored prototype data and
forced constructor identities before converting its input. Prototype accessors
are not invoked, primitive/missing prototype data gives no Object prototype,
and a valueOf mutation cannot replace the selected chain. The unloaded host
path keeps its existing lookup order. A shared private allocator roots the
class/receiver and publishes only a fully prepared object. Reference: pinned
Ruffle FunctionObject::construct/define_constructor_props and number.rs
constructor, which initializes the preallocated this.
number_constructor_stored_prototype covers SWF4–8, direct/named C construction,
three NewObject modes, valueOf mutation, native getter/method, primitive, absent
and mixed spelling. The native factory barrier rejects in-callback collection;
post-return GC is exercised. native_instance_allocation sweeps new/new[] failures
across a cold wrapper and receiver metadata, checking null output, clean state,
GC and retry. Other native constructors, including String/Boolean, require
separate validation; all stages remain open.

Validation v0.471: complete Linux minimal 916/916 and AGG 935/935; Linux-hosted
NO_OS_PORTS and heap/global ASan+UBSan 4/4 selected checks each. Stack
ASan/LeakSanitizer disabled; foreign OS acceptance remains open.

## v0.472 — loaded String and Boolean receiver preparation

Loaded String and Boolean now use the same prepared-receiver allocator as Number:
select own stored prototype data and define hidden constructor identities before
conversion. Primitive/missing prototype data yields an empty Object chain;
accessor callbacks and inherited lookup do not select the prototype. A String
argument's toString mutation cannot change the already selected receiver chain.
String keeps counted text and its own nonenumerable/nondelete length. Boolean
keeps versioned truth conversion without invoking object coercion callbacks.
Unloaded host constructor lookup order remains unchanged.

Reference: Ruffle 2372a4e148a67d68efd796f4477b3cddd4f880cd,
FunctionObject::construct/define_constructor_props and globals/string.rs and
boolean.rs constructors, which populate the preallocated receiver.
string_constructor_stored_prototype and boolean_constructor_stored_prototype
cover SWF4–8, direct/named C construction and NewObject/NewMethod in interpreter,
explicit native and automatic JIT modes, native accessor/method, stored script-accessor
data, inherited/missing/primitive/mixed-case prototype, skipped __resolve,
identities and post-return GC. String additionally checks
mutation during coercion, embedded NUL text/length, errors and exceptions.
native_instance_allocation now sweeps new/new[] failure boundaries through actual
Number/String/Boolean factories, including length publication, cold method
wrappers, null failure output, clean root/native scopes, collection and retry.
The native barrier still rejects collection inside native factories. Both new
regressions fail against the original v0.471 implementation (missing constructor
identity), and pass after the fix. This does not close constructor
compatibility or any roadmap stage.

### Русский

Загруженные String/Boolean выбирают собственный сохранённый prototype и получают
скрытые свойства конструктора до преобразования аргумента. Getter не вызывается;
примитивное/отсутствующее значение даёт пустую Object-цепочку. Изменение prototype
из toString не меняет выбранную цепь String; сохраняются NUL и собственный length.
Boolean сохраняет правила truth по версии SWF и не вызывает методы объекта.
Проверяются SWF4–8, C API, три режима NewObject/NewMethod, GC после возврата, ошибки и
исключения String и отказы выделения памяти трёх фабрик. Полная совместимость
конструкторов, другие ОС/CPU и все стадии остаются открытыми.

Validation / Проверка v0.472: complete Linux minimal 918/918 and AGG 937/937;
selected heap/global ASan+UBSan 4/4 (stack ASan and LeakSanitizer disabled).
Unicorn 2.1.4: all 26 synthetic encoder success/error checks passed for x86,
ARM/Thumb, ARM64, RV32 and RV64, including far branches and high helper addresses.
These are synthetic ABI checks, not full VM execution on foreign CPUs/OSes.

The final Boolean callback-trap refinement was rerun in minimal, AGG and sanitizer
profiles. Interrupted build outputs/executable permissions were repaired before
the final complete native runs; no behavior failures remain in those runs.

## v0.473 — loaded builtin construction and function-call semantics

Date/Error/Object/Array prepare stored prototypes and hidden constructor identities
before coercion/setters. Date snapshots its receiver before numeric projection;
Error setters see complete metadata. Loaded Object() is bare for nullish inputs;
Array() uses its retained builtin prototype; Error() initializes its caller and
returns undefined, and Error.toString returns raw message data. Appended callback
IDs preserve invocation distinctions across graph transfer. Internal Function
metadata arrays no longer execute public Array.prototype getters.

Nine targeted regressions reproduce failures on v0.472 and pass after the fixes;
seven factories now have cold-wrapper allocation-failure sweeps. See
[BUILTIN_CONSTRUCTION.md](BUILTIN_CONSTRUCTION.md) for tests, reference sources,
callback/GC policy, transfer fallback and remaining numeric-length/boxing limits.
Все стадии остаются открытыми: Date/Error/Object/Array получают prototype и
метаданные до callbacks; разделены обычные вызовы, исправлен raw message Error
и исключён getter Array.prototype из метаданных Function. Полная совместимость,
другие фабрики и реальные запуски других CPU/ОС не заявлены.

Validation v0.473: complete Linux minimal 926/926 and AGG 945/945; nine
selected heap/global ASan+UBSan checks passed (eight together, then the new
Function2 metadata check). Stack ASan and LeakSanitizer remain disabled.
Three scoped constant headers passed a strict C89 syntax probe. Executable
permissions were repaired before final native runs. A one-record malformed-wire
fixture explicitly strips new constructor edges; normal roundtrip tests keep them.
Foreign CPU/OS acceptance and all nine roadmap stages remain open.

Проверка v0.473: полные Linux minimal 926/926, AGG 945/945; девять выбранных
проверок heap/global ASan+UBSan прошли. Stack ASan/LeakSanitizer отключены.
Три новых заголовка констант прошли C89. Приёмка других CPU/ОС и все стадии открыты.

## v0.474 — primitive boxing uses current global constructors

Loaded Object(value), Function.call/apply share AVM1 current-global boxing instead
of stale native-registry/captured constructors. Missing/unusable bindings return
a bare Object for Object conversion and the global receiver for call/apply.
Inherited/case-selected bindings work; resolver lookup stays excluded; getter and
constructor errors/GC obey existing native/trusted barriers. Host behavior and
wire IDs stay unchanged, including transferred host adapters in loaded contexts
without destination standard installation. See [PRIMITIVE_GLOBAL_BOXING.md](PRIMITIVE_GLOBAL_BOXING.md).
Four drivers reproduce failures on v0.473: host/SWF4–8 matrices, three primitive
types/fourteen binding forms, all Action routes, real native entries, GC/exception
lifetime, transfer and new/new[] allocation sweeps. Full compatibility remains open.

Object(value) и call/apply в SWF используют текущие глобальные классы примитивов.
Fallback — новый bare Object либо глобальный this; __resolve пропускается.
Проверены подмены, getters, исключения, GC, перенос и OOM. Другие CPU/ОС и все
девять стадий остаются открытыми.

Validation v0.474: complete Linux minimal 930/930. AGG passed 935/949 in
the full run; 14 binaries could not launch after executable-mode resets.
After restoring their modes, the selected rerun passed 14/14: all 949 checks
have passing evidence across these runs. Four selected heap/global ASan+UBSan
checks passed, including the full allocation sweep. Stack ASan and LeakSanitizer
remain disabled. Generated logs and baseline binaries stay outside committed
source. No new foreign-OS/device or full foreign-CPU run is claimed.

Проверка v0.474: Linux minimal 930/930; все 949 AGG-проверок прошли в полном
прогоне и повторе 14 запусков после восстановления прав исполнения. Выбранные
heap/global ASan+UBSan — 4/4. Stack ASan/LeakSanitizer отключены; все стадии открыты.

### v0.475 — Function class call boundary

RU: Исправлены вызовы `Function()` для SWF 4–8 и создание без аргументов;
первый аргумент обычного вызова сохраняет тип и значение. Отдельный callback
сериализуется под ID 809. Host без SWF сохраняет прежнюю пустую функцию.
AVM1 сохраняет примитив из `new Function(value)`; object-only C API по-прежнему
отклоняет такой результат.

EN: Loaded Function calls preserve the first argument, or create a bare object
when absent. Empty construction uses the stored prototype and constructor
metadata, without creating a callable script body. Unloaded host behavior is
preserved. AVM1 native construction preserves primitive results; public object-only C
construction still rejects them.

### v0.476 — Function/Error prototype attributes

RU: call/apply в загруженном SWF имеют флаги DONT_ENUM|DONT_DELETE;
Error.toString — обычные флаги 0. Переход от host к SWF атомарно изменяет только
канонические native-методы с исходными флагами; замены, удалённые свойства,
аксессоры, изменённые атрибуты и заменённые прототипы сохраняются.

EN: Loaded Function adapters use nonenumerable/nondeletable writable slots;
Error.toString is enumerable, deletable and writable. Host installation defaults
remain unchanged. Flag activation prepares copied maps before publication and
preserves custom state. Prototype serialization retains the resulting attributes.
This is focused compatibility evidence, not full standard-library acceptance.

### v0.477 — isPrototypeOf argument conversion and ToObject normalization

RU: Проверяется преобразование аргумента isPrototypeOf через текущие глобалы,
включая аксессоры, наследование, регистр SWF4–6 и ошибки. ToObject отбрасывает
необъектные результаты нативных конструкторов. Без SWF поведение прежнее.

EN: isPrototypeOf boxes supplied primitives using current globals, preserving
side effects and failures. ToObject normalizes successful nonobject native
constructor results to undefined; NewObject/NewMethod retain raw native values.
Tests: object_prototype_global_boxing, to_object_native_primitive,
object_prototype_boxing_allocation. All roadmap stages remain open.

### v0.478 — watch callback object projection

RU: watch в SWF преобразует callback через текущий глобальный конструктор после
имени. Возвращённая Function становится наблюдателем; остальные результаты,
ошибки и исключения не заменяют старый обработчик. Host-контракт прежний.

EN: Loaded watch performs current-global callback boxing in name-first order.
Actual Function results are rooted and installed with userData, survive clearing
the boxing global and GC, and travel with the watched graph. Tests cover 14 global
variants, C/saved-method/three AVM1/JIT routes, ordering and OOM replacement.
Native registration keeps its collector barrier. Full version visibility,
resource transport and roadmap acceptance remain open.

### v0.479 — ASSetPropFlags projection and numeric operands

RU: Проверены текущие boxing-глобалы для цели, AVM1-преобразования set/clear,
порядок target→set→clear→names, ошибки, исключения, встроенный NUL и OOM без
частичного изменения атрибутов. Насыщение UInt16 не добавляет поддержку битов >7.

EN: ASSetPropFlags now projects loaded targets, evaluates set/clear through AVM1,
then converts the property list. Fractional/negative/NaN narrowing follows the
pinned reference within the supported mask. Extended version flags remain
rejected. Tests: property_flags_global_boxing/conversion/allocation.
See PROPERTY_FLAGS.md; all roadmap stages remain open.

### v0.480 — ASSetPropFlags own-name selection

RU: В SWF4–8 список имён ASSetPropFlags сравнивается без учёта регистра;
атрибуты сохраняют написание выбранного собственного поля. Проверены данные,
методы, аксессоры без вызова getters, NUL/Unicode, дубли, наследование,
перенос в SWF8 и атомарность при OOM. Обычный lookup не менялся.

EN: Flag-only lookup now folds every loaded version and stores canonical own
names, preserving attributes across case-sensitive graph import. Host matching
remains exact. Tests: property_flags_case and property_flags_case_allocation.
Case-collision ordering and extended version flags remain unverified/unsupported;
this does not close any roadmap stage.

### v0.481 — Math property metadata

RU: Методы/константы Math в SWF4–8 имеют атрибуты 7. Нетронутые host-поля
переводятся атомарно при первой загрузке; замены, аксессоры, изменённые флаги,
удалённые поля и заменённый Math не перезаписываются. Повторная загрузка
сохраняет защиту, явно снятую через ASSetPropFlags. Числовые вычисления прежние.

EN: Math metadata now protects all 26 loaded fields, with prepared first-load
activation and preservation of custom host/reload state. Tests:
math_loaded_attributes, math_custom_attributes, math_activation_allocation.
Transport preserves flags; numerical exactness and all roadmap stages remain open.

### v0.482 — сохранение встроенного состояния при reload / builtin reload state

Переход host → loaded теперь выполняется один раз: повторная загрузка SWF4–8
сохраняет изменённые флаги встроенных прототипов. Проверены все пары версий,
C/interpreter/explicit/auto JIT, GC и отказ выделения памяти с повтором.
See [BUILTIN_RELOAD.md](BUILTIN_RELOAD.md). This closes the repeated attribute
activation regression only; all nine stages and full movie lifecycle semantics
remain open.

### v0.483 — фиксированные Math constants / fixed Math constants

Loaded Math uses canonical binary64 constants, correcting LOG10E's libm-derived
one-bit rounding discrepancy. Host values and custom state remain preserved;
first-load updates are transactional under OOM. Проверены побайтовые значения,
C/AVM1/JIT, перенос графа, GC и повтор после отказа памяти.
See [MATH_ATTRIBUTES.md](MATH_ATTRIBUTES.md). Exact Math functions, cross-platform
runtime acceptance and all nine roadmap stages remain open.

### v0.484 — class attributes independent of prototypes

Number constants and Date.UTC now activate independently of customized public
prototypes. Сохраняются изменённые поля/флаги, primitive metatable и прототипы;
проверяются OOM, GC, перенос и C/AVM1/JIT. See
[STATIC_CLASS_ACTIVATION.md](STATIC_CLASS_ACTIVATION.md). This is a first-load
metadata fix, not completion of stage 1 or any other roadmap stage.

### v0.485 — independent String/Object class activation

First-load String.fromCharCode and Object.registerClass attributes now activate
independently of public prototype state. Подготовка атомарна при OOM, getter
prototype не вызывается, изменённые поля/флаги и reload сохраняются.
See [STATIC_CLASS_ACTIVATION.md](STATIC_CLASS_ACTIVATION.md). All nine stages
remain open; full customized prototype and platform acceptance is not claimed.

### v0.486 — independent prototype method attributes

Number/Date/String/Array now prepare each canonical native method's default
SWF attributes independently of optional prototype payload conversion.
Изменённый anchor-метод не мешает остальным: проверяются пользовательские
флаги/data/accessor, OOM, GC, перенос и C/AVM1/JIT. See
[PROTOTYPE_METHOD_ACTIVATION.md](PROTOTYPE_METHOD_ACTIVATION.md). Customized
payload/layout policy is preserved; all nine roadmap stages remain open.

### v0.487 — UInt16 ASSetPropFlags and version visibility

Реализованы UInt16-атрибуты и маски видимости SWF4–8 для обычных свойств,
getter, нативных методов, __resolve и super; запись снимает версионные биты,
перенос сохраняет их. Membership/enumeration и raw Array имеют отдельные правила.
See [PROPERTY_VERSION_FLAGS.md](PROPERTY_VERSION_FLAGS.md) for tests, embedding
contracts and old-reader limitations. The builtin version-annotation audit,
intrinsic field interactions and all nine roadmap stages remain open.


### v0.488 — exhaustive property attribute regression coverage

Добавлены полный перебор 65 536 UInt16-наборов атрибутов для SWF4–8,
проверки записи/readonly/удаления и повторных вызовов интерпретатора,
явного и автоматического JIT. See [PROPERTY_VERSION_FLAGS.md](PROPERTY_VERSION_FLAGS.md).
This strengthens regression evidence for stages 1/7/8; it adds no new player
feature and closes none of the nine stages. Foreign OS/architecture runtime
acceptance and the builtin version-annotation audit remain open.


### v0.489 — signed Array constructor length

Загруженные Array(number)/new Array(number) используют clamped Int32,
включая дробные/отрицательные значения, NaN и бесконечности. Знаковая длина
сохраняется в native storage и графовом переносе, читается без unsigned-cast;
проверены readonly, рост индексов, GC и OOM/retry. See
[ARRAY_SIGNED_LENGTH.md](ARRAY_SIGNED_LENGTH.md) for RU/EN contracts and limits.
Raw unsigned length assignment remains distinct. Negative native end/splice
operations, virtual length and all nine roadmap stages remain open.


### v0.490 — native Array operations on negative length

Native push/pop/shift/unshift теперь используют знаковую длину, raw данные,
рост до записи и последующее сокращение length с отдельными readonly/nondelete
правилами. Проверяются virtual data, отсутствие getter/setter/watch вызовов,
версионные флаги, GC/перенос, C/AVM1/JIT, OOM и бюджет. See the v0.490 section
of [ARRAY_NEGATIVE_ENDS.md](ARRAY_NEGATIVE_ENDS.md). Negative native splice,
signed overflow and all nine roadmap stages remain open.


### v0.491 — native negative splice and captured-bound routing

Native splice поддерживает отрицательную длину и знаковые ключи. Captured
negative bounds принудительно выбирают generic путь даже после coercion,
изменившего живую длину, или при unsigned raw storage. Проверяются readonly/
nondelete, virtual data, version bits, C/AVM1/JIT, GC/перенос, OOM и бюджет.
See [ARRAY_NEGATIVE_SPLICE.md](ARRAY_NEGATIVE_SPLICE.md). Signed overflow,
arbitrary/virtual native length and all nine roadmap stages remain open.


### v0.492 — retained numeric Array length

Loaded numeric length assignment retains fractional, signed, nonfinite and
out-of-Uint32 Numbers, with separate wrapping Int32 traversal/truncation bounds.
Сохраняются primitive metatable/GC-циклы и графовый перенос; readonly/nondelete,
version flags и методы, записывающие/не записывающие length, проверены отдельно.
See [ARRAY_NUMERIC_LENGTH.md](ARRAY_NUMERIC_LENGTH.md) for RU/EN contracts,
coverage and wire-reader compatibility. Nonnumeric/virtual length and all nine
roadmap stages remain open.


### v0.493 — budgeted fast native splice staging

Fast loaded splice now charges stored-index copying and inserted arguments,
sharing the AVM1 budget and worker cancellation scope. Проверены C/direct invoke/
интерпретатор/JIT, sparse/ignored tails, real worker stop, staged-source preservation,
GC и OOM/retry. See [ARRAY_SPLICE_BUDGET.md](ARRAY_SPLICE_BUDGET.md).
Argument-coercion side effects remain visible after a staging error. Generic
mutations retain their existing partial-write policy; all nine stages remain open.

### v0.526 — Android parallel test transport

Tested / проверено: unique per-invocation executable staging with shared fixture
CWD, cleanup after partial push/execution failure, preserved remote nonzero exit
status, and failure on cleanup errors after successful execution. Nine mocked
host tests include overlapping invocations of the same target. See
PLATFORM_VALIDATION.md / PLATFORM_VALIDATION.ru.md. No new SWF behavior; actual
Android/Windows/macOS acceptance and all nine completion stages remain open.

### v0.527 — typed native Array length

Implemented / реализовано: original native Array.length retains String, Boolean,
null, undefined and Object, with separate AVM1 Int32 truncation, readonly/version
policy, rooted coercion and graph identity. Tests: array_typed_length and roots,
allocation and wire variants; see [RU/EN contract](ARRAY_TYPED_LENGTH.md).
Deleted/recreated/virtual length assignment and full roadmap acceptance remain open.

### v0.528 — exact recreated/virtual length writes

Implemented / реализовано: Array length preparation before readonly/setters,
virtual length definition, retained raw data and live descriptor dispatch.
Tests: array_length_reassignment and roots/allocation variants; see
[RU/EN contract](ARRAY_LENGTH_REASSIGNMENT.md). All nine roadmap stages remain open.

### v0.529 — original native length descriptor reentry and GC

Tested / проверено: live descriptor dispatch after original native coercion,
obsolete cache clearing on deletion, independent alias/shared-edge controls,
C/interpreter/JIT and errors. Minimal 1095/1095 after generated-ELF permission
repair/rerun; nine targeted ASan/UBSan cases (stack instrumentation on, LSan off).
See [RU/EN contract](ARRAY_LENGTH_CACHE_GC.md). All nine stages remain open.

### v0.530 — recorded v0.529 Linux matrix

Tested / проверено: minimal 1095, AGG/Cairo 1115 each; fresh 26-case Unicorn
gates and direct ELF audits per profile; nine targeted ASan/UBSan cases. See
[RU/EN evidence and scope](LINUX_CHECKPOINT_V529.md). Documentation-only version;
full SWF compatibility and real foreign-OS acceptance remain open.

### v0.531 — build-selected automatic JIT

Implemented / реализовано: DEFS JIT seeds new contexts with automatic native
compilation and interpreter fallback; INTERPRETER retains the manual default.
Explicit options, independent contexts and destination graph policy remain
available. Tests / проверки: execution_build_default and execution_modes;
30 definition configurations. Native receiver frame metadata also fixes
BitmapData.loadBitmap resource selection; its GC/transport scenarios run in
three modes. See [RU/EN contract](JIT_BUILD_DEFAULT.md).
Full backend/platform acceptance and all nine stages remain open.


### v0.532 — automatic-JIT Linux validation checkpoint

Recorded / зафиксировано: clean v0.531 minimal-jit release-runner validation,
1097 CTest cases, 26 fresh Unicorn cases and 1086 direct ELF artifacts;
precommit minimal/JIT 1096 each, 30 definition cases and three ASan/UBSan cases.
See [RU/EN evidence and limits](LINUX_JIT_CHECKPOINT_V531.md). Documentation
only; real foreign OS/CPU acceptance and all nine stages remain open.


### v0.533 — VM fault diagnostics and preservation policies

Implemented / реализовано: independent NONE/BACKTRACE/ZIP/ZIP_CODE/DEBUGGER
fault actions and NATURAL/FORCE detail. Copied source/body reports, synchronous
live argument/local/register inspection, raw heap/class snapshots, CRC ZIPs,
active structured JIT bytes and original-report preservation across replay.
Tests: crash_c_api, crash_diagnostics, crash_allocation, crash_archive_host and
execution_mode_frame_replay; targeted ASan/UBSan. See
[RU/EN contracts and limits](CRASH_DIAGNOSTICS.md). First-chance VM statuses
are supported; asynchronous OS signals/SEH and native-PC unwinding remain open.
SWF/SWD source import is the next user-requested debugger work. No roadmap stage
is closed / все этапы остаются открытыми.
### v0.549 — SWF ADPCM resource decoding

Read/submit now decode format 1 with 2–5-bit codes, independent mono/stereo
state, 4096-frame blocks and signed saturation. Full declared-stream validation
precedes publication; no allocation or decoder cache is added. Metadata remains
nominal. Other compressed codecs, eight-bit PCM, automatic timeline playback,
mixing and native-platform acceptance remain open. No stage is closed.

ADPCM format 1 реализован для явного чтения/отправки ресурса. Проверяется весь
заявленный поток до записи; этапы роудмапа остаются открытыми.
Validation v0.549: minimal suite 1142 passed plus one existing named-Unix-socket
skip (1143 total). Three affected tests passed ASAN/UBSAN (LSAN disabled;
external SDK/zlib uninstrumented). Eight independently packed FLV/SWF fixtures
matched system FFmpeg byte-for-byte across widths 2–5 and mono/stereo, including
saturation, adaptive indices and block transitions. Truncation leaves output
unchanged; zero-length requests still reject truncated data. Catalog 90 entries
and source/anchor links checked. This is not original Flash Player acceptance.

### v0.550 — complete raw eight-bit sound conversion

Implemented / реализовано: DefineSound PCM formats 0/3 now accept eight-bit
unsigned input and expand it to native S16 using (byte - 128) * 256. Metadata
retains its original width; range, memory and callback contracts are unchanged.
All 256 values, mono/stereo, SWF1–8 (format 3 from SWF4), slices, invalid capacity,
empty ranges and actual channel submission are covered by swf_sound_u8.cpp.
Four independent raw-U8 FFmpeg oracle comparisons are byte-exact. Three affected
tests pass ASAN/UBSAN (external SDK not instrumented; LSAN disabled). Original
Flash amplitude matching, other codecs and timeline sound playback remain open.
Minimal full suite: 1143 passed plus one existing Unix-endpoint skip (1144 total).
No roadmap stage is closed. Восьмибитный PCM реализован, стадии остаются открытыми.

### v0.551 — copied root StartSound/SOUNDINFO inspection

Implemented / реализовано: C89 event count/ordinal/envelope APIs; copied
one-based frame, flags, in/out positions, loop count and independent 44100 Hz
envelope points. All controls, reserved bits, gain bounds, exact record endings
and root frame structure validate before publication. Selected events resolve
unique DefineSound IDs; count deliberately performs syntax-only reference
inspection. No allocation, borrowed output pointers, playback or scheduling.
The line-commented exporter now prints controls before explicit PCM output.

Validation covers all 64 flags in SWF1–8, every truncated prefix, absent/duplicate
IDs, forward references, multiple frames, CWS, 255-point/long-tag envelopes,
wrong gain/ABI sizes and unchanged outputs. Allocation denial verifies all three
queries are allocation-free. Four focused tests passed ASAN/UBSAN (LSAN disabled,
external SDK not instrumented) and the JIT build profile. The actual C89 tutorial
prints independent event/envelope bytes, exports expected U8 PCM and rejects
truncated controls before creating output. Twelve ADPCM/U8 FFmpeg oracle cases
still match exactly. These are metadata APIs, not automatic timeline playback.
Minimal full suite: 1144 passed and one existing Unix-endpoint skip (1145 total).
StartSound2/buttons/streaming, applying loops/envelopes, mixing and final native
platform acceptance remain open. No roadmap stage is closed.

API StartSound/SOUNDINFO копирует метаданные без проигрывания: кадры, флаги,
границы, повторы, огибающие. Повреждение не меняет назначения; каждый запрос
проверяет текущий файл целиком, без кеша/выделения памяти. Полнота стадий не заявлена.

### v0.552 — explicit styled StartSound voice output

Implemented / реализовано: [fvm_swf_sound_event_submit](../include/flashvm/swf_sound.h#L195) renders PCM/ADPCM in/out
ranges, repetitions and linear mono/stereo envelopes before one guarded output
callback. Fixed-clock 44100 Hz positions convert without integer overflow;
explicit zero loops produce no voice. Source/output/envelope storage share a
checked temporary budget. Successful voices bind a dedicated channel resource;
failed preparation/output cannot commit binding. SyncStop/no-multiple currently
apply to that dedicated channel only. The C89 exporter has explicit --event mode.

Validation: minimal full suite 1147 passed plus one existing named Unix endpoint
skip (1148 total). Five focused checks passed in the native static ALSA null-PCM
profile, five in JIT profile and five under ASAN/UBSAN (external SDK uninstrumented,
LSAN disabled). SWF1–8 requested interpreter/JIT, gain/loop/range samples, 11025 Hz
control positions, zero loops, OOM boundaries, failed native write/stop, reentry,
GC barriers and callback reload are covered. The real tutorial exports expected
styled bytes and rejects bad styles before file creation. Twelve raw PCM/ADPCM
FFmpeg oracles remain byte-exact; source/tutorial/catalog links pass.

Явный вывод одного StartSound реализован через реальный host callback с полной
подготовкой до вывода; метаданные и данные не заимствуются через callback reload.
Автоматический MovieClip clock, несколько голосов/смешивание, streaming, остальные
кодеки, оригинальный Flash Player и foreign native acceptance ещё открыты.
No roadmap stage is closed. См. SWF_SOUND_PLAYBACK.md.

### v0.553 — synchronize every bound voice of a resource

Implemented / реализовано: StartSound no-multiple checks all active bound
same-ID voices in the context before allocation/output. A suppressed unbound
target remains reusable. SyncStop attempts every matching voice in registration
order, returns the first error after all attempts and retains only failed voices
as active. Other IDs, unbound host output and other contexts are preserved.
A single native barrier keeps registrations stable across callback reload and
rejects nested audio mutation/GC. Ordinary starts use separate inactive channels
for overlapping instances; source binding remains until close.

Validation: minimal full suite 1149 passed and one existing Unix-endpoint skip
(1150 total). Six focused checks passed in native static ALSA null output,
ASAN/UBSAN and JIT profiles (external SDK uninstrumented, LSAN disabled). Tests
cover overlap, suppression without binding, first-error/retry, independent IDs/
contexts, reload before a later matching stop, callback barriers and allocation-
free synchronization. The new fully annotated C89 swf_polyphony tutorial writes
three real four-byte PCM files and reports expected write/stop/active counts;
its no-argument/identical-path gates create no files. Both actual exporter
scripts and all twelve raw PCM/ADPCM FFmpeg oracle cases pass. Catalog now has
91 documented examples; source/anchor/line-comment checks pass.

Глобальная синхронизация относится к связанным StartSound voices текущего context;
смешивание PCM и автоматический MovieClip clock ещё не реализованы. Стриминг,
прочие кодеки, original-player equivalence и native foreign-platform acceptance
остаются открытыми. No roadmap stage is closed.

### v0.554 — prepared incremental sound voice snapshots

Implemented / реализовано: four C89 snapshot APIs capture one decoded source
interval/envelope, read bounded styled S16 chunks, inspect progress and explicitly
close native storage. Snapshots contain no VM/managed references and survive
GC/reload/context/runtime destruction. Read/info/close allocate nothing; play
counts do not expand source storage. Shared style arithmetic preserves full-render
output. The existing exporter adds --stream-event and explicit native cleanup.

Validation: recovered the exact v0.553 mirror after workspace cleanup and rebuilt
from source. Minimal full suite 1152 passed plus one existing named Unix endpoint
skip (1153 total). Six focused checks passed in JIT profile and six ASAN/UBSAN
(LSAN disabled). Five chunk partitions match full rendering for SWF1–8 U8/S16 and
all ADPCM widths, including block transitions. Allocation-denied reads drain
65535 plays after VM destruction with six source-PCM bytes. OOM publication,
fixed-clock cropped ranges, EOF/empty/zero plays, malformed controls/points, C89
calls, copied geometry and unchanged state on argument failure are covered.
Actual chunked tutorial output equals complete styled output across 257 repeats;
stop/zero-play/file failure gates behave as documented. All twelve FFmpeg raw
PCM/ADPCM oracles and source/tutorial/catalog links pass (91 examples).

Подготовленный голос читается без повторных аллокаций/разбора SWF; полный source
всё ещё должен поместиться в native budget. Snapshot не исполняет stop/no-multiple
и не является SoundStreamBlock decoder. Автоматический MovieClip clock, mixer,
прочие кодеки и foreign native acceptance остаются открытыми. No stage is closed.

### v0.555 — allocation-free native S16 block mixing

Implemented / реализовано: [fvm_audio_mix_s16](../include/flashvm/multimedia.h#L179) validates every input before output,
sums equal-rate/channel interleaved S16 exactly in a bounded signed-long
accumulator and saturates once. Short/exhausted inputs become silence; a caller
chooses output duration. No allocation, context, device, callbacks, resampling or
implicit clock is involved. Exact-start in-place and unaligned source byte views
are supported. The new swf_mix C89 tutorial reads two independent prepared voices
in small blocks and writes one actual mixed FILE output. Multimedia examples now
have an alphabetic mixing subgroup containing mix and polyphony tutorials.

Validation: full minimal suite 1156 passed plus one existing named Unix endpoint
skip (1157 total). Six focused checks passed in Release, JIT and ASAN/UBSAN profiles
(LSAN disabled). C89 cases cover final-only clipping, input-order cancellation,
stereo, empty/short tails, zero-input silence, byte/capacity overflow, unchanged
output on malformed later inputs, exact-start aliasing, unaligned bytes and all
1024 inputs. Allocation denial confirms no mixer allocation. The actual example
passes in all three profiles, creates the exact six-frame mixed file and handles
native output failure. An independent installed FFmpeg amix oracle is byte-exact;
all twelve raw PCM/ADPCM oracles and chunked exporter checks still pass. A
source-link sorting tie between uppercase macros and lowercase functions is fixed
with a deterministic secondary key; a six-hash-seed idempotence regression test
passes and demonstrably rejects the previous ordering. Catalog
has 92 entries; source/anchor and line-comment/API checks pass.

Mixing реализован как явный caller-driven block helper. Он не меняет snapshot
positions/bindings и не включает автоматический MovieClip scheduler. Разные
частоты/layouts требуют отдельной конверсии; прочие кодеки и foreign native
platform acceptance остаются открытыми. No roadmap stage is closed.


Prepared PCM stream snapshots / Независимые индексированные снимки PCM: [SWF_STREAM_SOUND.md](SWF_STREAM_SOUND.md#prepared-immutable-pcm-index--подготовленный-неизменяемый-индекс-pcm). Six C89 functions copy/index one validated root PCM segment; indexed reads survive source VM destruction without allocation. Preparation is explicitly budgeted; compressed codecs and automatic MovieClip audio clocks remain unsupported.
## v0.566 — documentation source-link HTML preservation

Tested / проверено: the source linker protects raw tags, multiline quoted
attributes, HTML comments and fenced samples while linking element contents.
The regression exercises six hash seeds and idempotent refresh. This prevents
function names in explicit anchors from becoming Markdown inside HTML attributes.
Это исправление инфраструктуры документации этапа 9, не доказательство нативной
приёмки другой ОС или полноты VM. Все этапы остаются открытыми.
### v0.567 — unique documentation viewer heading anchors

Implemented and tested on Python 3: generated heading suffixes skip IDs already
used by earlier headings, including literal suffixed names. Independent document
renders restart their ID state. The viewer HTTP/render suite passes six tests.
Ручные HTML-якоря сохраняются; их уникальность остаётся обязанностью автора.
Python 2.7.9 and foreign native OS acceptance were not rerun here. Stage 9 and
all other roadmap stages remain open.
### v0.568 — offline Darwin ARM64 linked-frame encoding

Implemented / реализовано: separate private Darwin ARM64 target with a 32-byte
aligned linked X29/LR frame, preserved X19/X20, untouched X18 and shared fixed
integer helper calls/checked AArch64 relocation. Pointer width is explicitly eight
bytes. Host selection deliberately remains disabled on Apple Silicon: no MAP_JIT,
arm64e pointer authentication, signing entitlement or native OS run is claimed.
See [JIT_MACOS_ARM64.md](JIT_MACOS_ARM64.md).

Validation: fresh synthetic fixtures execute under Unicorn for six offline targets,
including Darwin ARM64 normal/error exits, forward/backward/far branches, high
helper/invocation pointers, unsigned operands, frame-record chain, X18/X19/X20/X29
preservation and stack restoration. Invalid branch targets preserve output.
Full Linux Release minimal-JIT CTest: 1176 passed, three explicit skips out of
1179 (macOS native, Windows unwind, speech SSIP endpoint). Two focused encoder/
width checks also pass under ASAN/UBSAN with LeakSanitizer disabled. The viewer's
six Python 3 tests and source-link HTML/determinism checks pass separately.
Это развитие этапов 8/9, а не нативная Apple-приёмка. Все этапы остаются открытыми.
### v0.569 — opt-in macOS ARM64 callback-protected code arena

Implemented / реализовано: a private C89 boundary and C++98 macOS 11.4+ port use
one 64-MiB MAP_JIT region, reusable aligned slots, external metadata and a pthread
mutex. The statically allowlisted system callback copies instructions; cache
synchronization and output publication follow restoration of executable thread
protection. Release coalesces inactive slots without unmapping the shared region.
Opt-in defaults OFF. Desktop/LP64/deployment checks exclude arm64e and iOS; the
native backend name is macos-arm64 only when selected. Host signing/startup policy
and pool/process-memory limits are documented with native build/sign commands.
See [JIT_MACOS_ARM64.md](JIT_MACOS_ARM64.md).

Validation: full Linux Release minimal-JIT CTest passes 1179 checks with three
explicit skips (1182 total). Four focused ASAN/UBSAN checks pass with LeakSanitizer
disabled. Actual production arena/selector code is exercised against controlled
SDK calls, including metadata/mapping/callback failures, output preservation,
full-pool exhaustion, split/coalesce/reuse, cache order and four pthread workers
with 800 allocations/releases. Ten preprocessor policy combinations pass.
These are not Apple SDK/code-signing/native ARM64 execution results. Нативная
Apple-приёмка, остальные платформы и полнота VM по-прежнему необходимы; ни один
из девяти этапов этим изменением не закрыт.
### v0.570 — explicit native multi-VM and ARM64 frame acceptance

The shared native acceptance scenario verifies simultaneous code owners, two
independent runtimes, actual native-entry counters, survivor calls after owner
teardown, source retention and replacement-code execution. It passes Release and
ASAN/UBSAN on Linux (LeakSanitizer disabled). The macOS-specific wrapper reuses
that contract and verifies its backend name. A new Apple Silicon-only acceptance
fixture checks linked frames, preserved registers, error/branch exits and live
slot reuse through actual published instructions when run on a signed native host.

The two macOS acceptance tests explicitly skip on this Linux host. The ARM64
fixture's guarded C++98 body was syntax-checked with controlled platform macros;
no Apple SDK, Apple assembler, code-signing or native ARM64 run is claimed.
See [JIT_MACOS_ARM64.md](JIT_MACOS_ARM64.md). Это расширение проверок этапов 8/9;
все этапы и нативная приёмка остаются открытыми.
### v0.571 — strict two-VM JIT tutorial and survivor execution

The annotated C89 jit_instances example now accepts --both-jit, requires actual
native entries for both VM owners, destroys the first VM and invokes the survivor
again. Default interpreter/JIT comparison still allows ordinary fallback. Unknown
arguments are rejected before resource acquisition and partially destroyed owners
are nulled for cleanup. Its README/API table and alphabetic catalog explain the
modes, ownership, signing prerequisites and native-evidence limits.

The registered host harness runs actual default/strict/invalid-option processes,
checks counters rather than backend labels and does not skip a failure after the
first successful native VM. Release and ASAN/UBSAN tutorial runs pass on Linux,
with LeakSanitizer disabled. Нативные foreign-OS проверки и полнота всех девяти
этапов остаются открытыми.
Final v0.571 validation: full Linux minimal-JIT Release CTest reports 1181 passed
and four explicit skips (1185 total). The native ARM64/macOS and Windows unwind
skips remain foreign-OS acceptance gaps; the speech SSIP endpoint is also skipped.
Both actual tutorial modes and invalid CLI pass in Release and ASAN/UBSAN.
Source-link, debugger tutorial and strict C89/C++98 port checks pass separately.
## v0.577: desktop frontend / Десктопный запуск

Добавлен необязательный SDL2 host в [frontend](../frontend/README.ru.md):
точки входа Linux/Windows/macOS, SWF через argv, JIT/interpreter, качество,
FPS/проценты скорости, playlist и справка. Контракты и ограничения:
[руководство](DESKTOP_FRONTEND.ru.md) / [English](DESKTOP_FRONTEND.md).
Размер и начало stage читаются через новый API; viewport не изменяет
ActionScript-матрицы. Это развитие стадий 3/4/8/9, не их завершение.
Нативная проверка Windows/macOS/Android, полноценный input и автоматическая
синхронизация звука/видео остаются открыты. Результаты Linux приведены в
[сводке](ROADMAP_STATUS.md).
## v0.578 — incremental event audio / порционное смешивание событий

Независимый StartSound-микшер хранит до 64 голосов, применяет stop/no-multiple
по ID, читает циклы/огибающие порциями и насыщает только полную сумму.
Подготовленные PCM/ADPCM голоса переживают исходную VM; read не выделяет память.
[Контракты EN](SWF_SOUND_MIXER.md) / [RU](SWF_SOUND_MIXER.ru.md).
Это развитие стадий 3/4/7: автоматический timeline/device clock, разные
частоты/каналы, compressed streams и нативная приёмка остальных ОС ещё открыты.
Все девять этапов остаются незавершёнными. Результаты текущих прогонов:
[ROADMAP_STATUS.md](ROADMAP_STATUS.md).
## v0.579 — root timeline sound notifications

Root DefineSound/StartSound import and synchronous host callback now deliver
actual frame-entry events before DoAction. Pause/goto/loop routing, source
identity, GC/graph transport, OOM and exception/reentry guards are covered.
[English contracts](MOVIECLIP_SOUND.md) / [RU](MOVIECLIP_SOUND.ru.md).
Sprite sound, streams, resampling, device clocks and foreign native acceptance
remain open; no roadmap stage is closed by this change.
## v0.580 — explicit rational output conversion

Configured StartSound mixing now accepts different source rates/channels into
one output clock, including 48000 Hz stereo. Integer phase preserves block/loop
duration; channel mapping, linear interpolation and rounding are specified.
[EN](SWF_SOUND_CONVERSION.md) / [RU](SWF_SOUND_CONVERSION.ru.md). Legacy strict
creation/info ABI is unchanged. Source-time envelopes, ADPCM, buffered EOF,
stop/no-multiple, teardown and actual timeline/JIT integration are exercised.
No band-limited filter, device clock, sprite sound or foreign native acceptance
is supplied; all roadmap stages remain open.

## v0.584 Android audio investigation

[PCM evidence](PLAYER_AUDIO_DIAGNOSTICS.md) / [RU](PLAYER_AUDIO_DIAGNOSTICS.ru.md):
bounded native recording, actual SDL geometry/operation order, private opt-in ZIP
export. Not a crackling fix or phone/runtime acceptance. All stages remain open.

## v0.585 Android audio workaround

Real user diagnostics identify excessive AAudio consumption (20 seconds in
825–1035 ms). Android manifest selects SDL AudioTrack. [Evidence and limits](PLAYER_AUDIO_DIAGNOSTICS.ru.md).
New APK needs device confirmation; this does not close stages or certify JIT/audio.

## v0.586 AudioTrack quantum correction

Second device trace gives correct tones with insufficient PCM delivery rate.
Expose the negotiated SDL callback block and use it for queue reserve/resume;
[diagnosis and limits](PLAYER_AUDIO_DIAGNOSTICS.ru.md). Focused SDK regression,
source-built Android APK; phone confirmation remains open.

## v0.587 stop-release policy

Optional five-millisecond stop-by-ID fade and configured queue-boundary release;
[EN](PLAYER_AUDIO_RELEASE.md) / [RU](PLAYER_AUDIO_RELEASE.ru.md). Legacy immediate
behavior retained; device listening and atomic hardware replacement are not certified.

## v0.588 phone confirmation / Подтверждение на телефоне

The user reports all three sound tests are now audibly correct on Samsung
SM-S931B/Android16 in interpreter/JIT. The latest six-run archive contains the
corrected ADPCM waveform: maximum adjacent output sample step in each 880 Hz
burst is 688 rather than the previous 1902. No software-starvation markers,
truncation or dropped diagnostic events appear. This is bounded acceptance of
these test movies, not general codec/device/endurance certification.
The archive's device.txt still says 0.587 because the Android menu/export label
was hard-coded; v0.589 reads the packaged version dynamically instead.

Пользователь подтвердил отсутствие щелчков в трёх звуковых тестах обоих режимов.
Это приёмка конкретных SWF на конкретном телефоне; она не закрывает ни одну
стадию. Старый номер в device.txt был ошибкой подписи отчёта, не основанием
выдавать его за повторный прогон старого звука.

## v0.589 keyboard polling / Опрос клавиатуры

Native per-context snapshot ABI, explicit transactional Key polling installation,
SDL virtual-key/English-ASCII translation and focus/background reset. Test 02 now
calls Key.isDown for arrows/Space and Key.getCode for its indicator. The C89
[example](../examples/embedding/keyboard_polling/README.md) demonstrates simultaneous
keys and reset. [EN contracts](KEYBOARD.md) / [RU](KEYBOARD.ru.md).
Listeners, clip/button key events, security origins, IME/text composition and
full reference/platform keyboard acceptance remain open. All nine stages remain
open; this advances input support in stages 3/5 and accompanies GC/JIT/platform
verification rather than claiming completion of the plan.

### v0.589 verification / Проверка

Lean AGG/JIT Linux SDL Release with examples: 1235 registered cases, 1231 passed
and four explicit native-macOS/native-Windows/SSIP skips after restoring missing
execute permissions and rerunning four unstarted cases. No assertion failures.
Final affected keyboard/API/C89 tutorial/SDL translation tests: 5/5. The three
core keyboard tests pass ASan/UBSan (LeakSanitizer disabled), including allocation
failure sweeps and SWF5/6 folded-name installation conflicts. Real SDL dummy
video/audio captures pass all three movies in both modes, including the updated
02's actual Key calls and preserved PCM tone levels. This is not native X11 or
physical keyboard acceptance. Android ARM64/API23 native build passes; Java/Dex
APK packaging uses the persisted signer. Phone keyboard/foreign-OS runs remain
open; the user's audio confirmation applies to the previous corrected assets.

## v0.590 Key listeners / Слушатели клавиатуры

Implemented explicit add/remove/dispatch APIs, strong registration roots, rooted
recipient snapshots, optional inherited/getter/script/native method dispatch and
ordered SDL transition buffering. Added Key.addListener/removeListener and a
read-only `_listeners` Array snapshot. Repeated SWF 02 loops keep one observer;
short taps reach both handlers before a movie tick.
[EN contracts](KEYBOARD_LISTENERS.md) / [RU](KEYBOARD_LISTENERS.ru.md),
[C89 tutorial](../examples/embedding/keyboard_listeners/README.md).

Реализованы регистрация/удаление/рассылка, GC-корни и снимок получателей;
изменения подписок действуют на следующее событие. Ошибки настоящих обработчиков
распространяются без отката уже выполненных действий. Это продвижение ввода,
GC и JIT, а не завершение стадий. Полные clip/button key events, security/IME,
точное поведение мутаций/идентичности Array оригинального Flash и аппаратная
приёмка платформ остаются открытыми. Все девять стадий открыты.

### Input compatibility boundary / Граница совместимости ввода

| Item | State / Состояние | Evidence and open boundary / Проверка и границы |
| --- | --- | --- |
| Key polling | Implemented; software-tested | SWF5..8 interpreter/JIT; numeric/security reference cases remain open. |
| Key listener registration/delivery | Implemented; software-tested | SWF6..8, callbacks, mutation/GC and errors; original broadcast mutation equivalence remains open. |
| Key._listeners | Implemented inspection subset | Fresh readonly-property Array snapshots; live-array identity/mutation is not claimed. |
| SDL transition FIFO | Implemented; software-tested | Whole taps, focus cancellation and overflow; no new physical keyboard run. |
| Clip/button key-event routing | Missing integration | Key listeners do not implement focus/button/ClipActions semantics. |

### v0.590 verification / Проверка

Lean AGG/JIT Linux SDL Release with examples: 1240 registered, 1236 passed and
four explicit native-macOS/native-Windows/SSIP skips after restoring executable
permissions for 28 initially unstarted cases and rerunning them successfully.
No assertion failures remained. Five core keyboard/snapshot/install/listener
regressions pass ASan/UBSan with LeakSanitizer disabled, including native C++
exception containment, actual GC during mutation and the 1024-listener bound.
The real SDL FIFO fixture also passes a separate strict-C89 ASan/UBSan build
linked to the same minimal-JIT library and actual SDL2, without opening devices.
The minimal NO_GRAPHICS CMake profile itself does not support the desktop target;
this separate fixture compilation is not a full sanitized desktop player build.

All three SDL dummy audio/video captures pass in interpreter/JIT, preserving
source tone amplitudes and corrected ADPCM boundaries. The shipped SWF 02 also
passes three loops and short taps in both modes with one observer and matching
counters. The C89 listener tutorial prints down/up and removed=1 deliveries=2.
Android ARM64/API23 native and Java/Dex APK builds pass, with the persisted test
signer, signature and 16 KiB ELF/ZIP alignment checked. No new physical keyboard,
Android playback or foreign-OS runtime acceptance is claimed. All nine stages
remain open.
## v0.598 host boundary / Граница хоста

Verified: backend-neutral borrowed RGBA frame submission, checked spans/stride,
callback errors and exceptions, inverse host event coordinates, and SDL integration.
Seven targeted Linux Release tests passed, including software SDL pixels and
muted interpreter/JIT movies; no new native Android/Clutter/GLES acceptance.
Проверен общий контракт и SDL software path; Clutter остаётся будущим адаптером.
[EN](HOST_BACKENDS.md) / [RU](HOST_BACKENDS.ru.md).
## v0.599 no-SDL executable host / Исполняемый хост без SDL

[Headless tutorial](../examples/frontends/headless/README.md): real raster
frame and mapped pointer dispatch pass default Release and ASan/UBSan; SDL
FIFO mapping passes seven targeted Release checks. Separate NO_GRAPHICS core
build passes host contract and explicitly skips the raster tutorial. No native
Clutter/GLES or Android acceptance, no full-suite rerun.
Проверены исполняемый хост и общий перевод координат, а не новый GPU backend.
## v0.600 frontend hosts / Хосты фронтендов

Verified on Linux: annotated SDL and selected bhgv Clutter/Cogl C89 examples;
relocated headless host, explicit source export without inferno-os, two static
SDK configure repairs, actual SDK texture readback and primary-contact/actor
coordinate/cancel checks under Xvfb/Mesa. Two fork smoke runs upload 120 frames
each. SDL dummy-video and targeted ASan/UBSan checks pass; a renamed detached
component builds/runs SDL/headless. Full compatibility, physical GLES, Android
and foreign-OS native acceptance remain open.
Проверена именно библиотечная часть выбранного Git, клиент не используется.
[Frontends](../examples/frontends/README.md), [source SDK](../external/clutter3d/README.md).
## v0.601 selected fork EGL/GLES2 and subpixel input

Verified on Linux Xvfb/Mesa: separate static fork Cogl/Clutter EGL-Xlib/GLES2
SDK with GL/GLX disabled; RGBA texture readback, fractional actor allocation
and 25-degree Y-rotation input inverse, primary touch/cancel, 120-frame GLES2
smoke. The fork's integer truncation is repaired by actor-subpixel.patch,
without ABI changes; SDK provenance and renderer/provider guards prevent
mixing old or unrelated SDKs. GLX and ASan/UBSan host/VM fixtures also pass.
Проверка не является приёмкой Android, физического GLES или всех стадий.
[SDK](../external/clutter3d/README.md), [frontend](../examples/frontends/clutter3d/README.md).


## v0.612 evdev snapshot recovery / Восстановление evdev

The direct Linux tutorial now cancels an old primary contact on SYN_DROPPED,
discards pending wheel/unpublished relative motion, ignores damaged input through
the next SYN_REPORT, then queries current key state and both calibrated absolute
axes where applicable. A held snapshot starts a new contact; a released snapshot
publishes the recovered position. Lost relative/wheel displacement is not guessed.
Native ioctl retries EINTR; failed queries and invalid calibration fail closed.
Sequential snapshots are not an atomic hardware transaction.

Two current Linux C89 decoder tests pass: linux_device_layout and evdev_recovery.
The recovery fixture also passes adapter ASan/UBSan (LeakSanitizer disabled in the
traced environment); that run links the ordinary VM library and does not claim
a newly instrumented whole VM. Fixtures cover ignored stale/repeated-loss records,
relative position preservation, held absolute recovery, per-query disconnects,
invalid ranges and coordinate clamping. Physical fbdev/evdev devices and other OS
acceptance remain open. All nine roadmap stages remain open.

Русский: это восстановление существующего Linux-адаптера после переполнения
очереди, без повторения потерянных нажатий/прокрутки. Проверен реальный декодер
с контролируемыми ioctl-снимками, не физическое устройство.
[Contract / Контракт](../examples/frontends/linux_fb/README.md#v0612-evdev-loss-recovery--восстановление-evdev).


## v0.613 Clutter wheel and stage cursor / Колесо и курсор Clutter

The requested fork's public Clutter/Cogl API now drives vertical discrete/smooth
wheel through inverse actor projection and the existing VM line-delta boundary.
Touch-only/active-touch, horizontal and zero-event policies remain explicit.
Cursor requests are applied to the owned stage before upload, with a cached
stage-local show/hide request and --hide-cursor startup option. The library and
excluded inferno-os client are unchanged; no additional library patch is required.

A real Linux Clutter 1.26 auxiliary SDK fixture verifies deltas, coordinates,
contact ownership and cursor properties, plus three 120-frame runs (ordinary,
hidden cursor, touch-only). The full existing fractional projection fixture on
the unpatched system library still reproduces the already documented precision
bug; it is retained as a strict patched-fork regression, not weakened or claimed
passing. Public declarations were checked in the user's fork. Fork-specific
Android/GLES/device and hardware cursor acceptance remain open. All stages remain
open; no auxiliary SDK result substitutes for native platform acceptance.

Русский: новые привязки проверены на настоящем Linux SDK; это не свежая сборка
пользовательского Android-форка и не проверка телефона. Строгая проверка дробной
3D-проекции сохранена; системная библиотека без прежнего патча её не проходит.
[API, parameters and ownership](../examples/frontends/clutter3d/README.md#v0613-wheel-and-cursor--колесо-и-курсор).


## v0.614 coherent evdev primary state / Общее удержание evdev

BTN_LEFT and BTN_TOUCH now retain independent copied native state. Mouse down/up
is delivered only when their combined OR changes, preventing duplicate presses
and premature release while the other source remains held. Recovery snapshots
populate the same bits; autorepeat and unrelated keys/buttons remain ignored.

The C89 evdev_buttons fixture checks real public Mouse listener counts for both
source orders, duplicates, autorepeat and unrelated records; evdev_recovery adds
release after a restored touch. Linux adapter ASan/UBSan uses disabled leak
detection and the ordinary VM library, not whole-VM instrumentation. This is a
single-primary host policy, not full multitouch or physical-device acceptance.
All nine stages remain open.

Русский: исправлено объединение двух нативных источников в один указатель VM;
контракты ядра/ABI не изменены. Аппаратная и межплатформенная приёмка остаётся
открытой. [Details / Подробности](../examples/frontends/linux_fb/README.md#v0614-primary-source-reconciliation--согласование-кнопок).

## v0.630 raster child identity and depth / Глубины и идентичности при рисовании

Bounded local child snapshots, O(n log n) heap sorting without new instruction charges,
mutation-safe replacement deferral and effective detachment checks. Ошибки сохраняют
прежние пиксели и эффекты getters. [EN](RASTER_DEPTH_ORDER.md) /
[RU](RASTER_DEPTH_ORDER.ru.md). All nine stages remain open.


## v0.631 frame block preparation / Подготовка блоков кадра

Tick/ActionCall capture a bounded dense zero-based action list by ordinal, share
native work limits and preserve selected code through source mutation. Public native
frame calls include operand coercion; labels choose the lowest stored exact match.
[EN](FRAME_BLOCKS.md) / [RU](FRAME_BLOCKS.ru.md). Это не закрывает стадии 1–9.


## v0.632 pending initializer snapshots / Оставшаяся инициализация

Completed initializer tables contribute zero copy/entry units to later ticks;
only pending ordinals are captured under the shared work limit. Bound/owner checks,
monotonic failure progress and transferred-library reset remain explicit.
[EN](INITIALIZER_PROGRESS.md) / [RU](INITIALIZER_PROGRESS.ru.md). Все стадии открыты.

## v0.696 root unload / Очистка корня

Implemented and verified subset: retained root identity/handlers, one empty stopped
frame, source base, cancelled earlier subtree fetches and joined native root event
audio. Interpreter/JIT SWFs and dummy SDL audio fixtures: [EN](MOVIE_UNLOAD.md) /
[RU](MOVIE_UNLOAD.ru.md). Full event lifecycle, streaming playback and foreign
runtime acceptance remain open; this does not close a roadmap stage.

## v0.698–0.699 level zero and direct destinations / Уровень 0 и объектные цели

Verified subset: loadMovieNum/unloadMovieNum level zero with AVM1 operand coercion;
loadMovie/loadVariables object references and receiver identities; URL coercion
callbacks, removed/reused paths, actual local/HTTP/async delivery and standalone
numbered SWFs. [EN](MOVIE_UNLOAD.md) / [RU](MOVIE_UNLOAD.ru.md). Other levels,
POST and the full loader event lifecycle remain open. No stage is closed.
## Player frame bulk bridge v0.743–v0.744

Implemented/checked: authorized immutable frame leases encode real RGBA parts
using committed tag-zero geometry and capture-sequence boundaries. The standalone
offscreen host and two live 9P clients cover shrinking/growing profiles, exact
pixels, retained old/final frames, FILE repair and LIVE omission. See
[contracts and evidence](PLAYER_FRAME_PARTS.md) / [контракты](PLAYER_FRAME_PARTS.ru.md).
Not completed: automatic adaptation, production network service, video/audio
codec playback, arbitrary-size image containers and full native platform acceptance.
All nine roadmap stages remain open.


## v0.803–0.805 continuous prepared-stream interpolation

The C89 converter adds an explicit continuous initializer while retaining legacy
block clamping. The desktop root-stream player and export tutorial select it.
Empty blocks preserve markers but do not break sample adjacency; header boundaries
and EOF clamp independently. Integer PCM and FFmpeg MP3 queue oracles check actual
dummy-SDL submissions. Rebuild native callers for the extended state descriptor.
No device/platform acceptance, anti-alias filter, child stream, stream/event
player mixing or full SWF completion is claimed.

Новый явный режим соединяет соседние отсчёты подготовленного сегмента через пустые
блоки. Старый режим сохранён. Плеер и учебный экспорт выбирают непрерывный режим;
нативные потребители требуют пересборки. Оракулы проверяют расчёты и dummy SDL,
но не заменяют приёмку устройств и всей спецификации SWF.


## v0.806–0.812 free-format audio

Strict free-format framing, persistent event decoding and exact counted stream
blocks now feed native snapshots and the desktop player. 86 native audio tests,
five full-core ASan/UBSan cases, 64 actual dummy-SDL stream/mixed-event cases and
the C89 export oracle pass; original fixtures regenerate exactly with LAME 3.100
and independent mpg123 PCM. Short unframed events, negative initial latency, CRC,
reference MP3 seeking/A/V, child streams and player stream/event composition remain
open. No physical platform/device acceptance is claimed.

Free-format теперь проходит через строгую разметку, декодирование событий, точные
потоковые счётчики, нативные снимки и плеер. Пройдены 86 нативных тестов, пять
ASan/UBSan, 64 dummy-SDL случая и экспорт C89; исходные эталоны воспроизведены
независимыми LAME/mpg123. Остальные перечисленные ограничения и все стадии roadmap
остаются открытыми. [EN](FREE_FORMAT_MP3.md) / [RU](FREE_FORMAT_MP3.ru.md).


Coherent mixed stream/category observation and desktop worker integration: [EN](MIXED_SNAPSHOT.md) / [RU](MIXED_SNAPSHOT.ru.md). Source/DAC mapping and automatic A/V remain open. / Единый снимок не закрывает A/V и стадии 1–9.


Explicit inferred partial preparation and automatic desktop integration: [EN](INFERRED_ADPCM.md) / [RU](INFERRED_ADPCM.ru.md). Existing whole-only/count-authoritative APIs keep their policy. / Неоднозначные блоки по-прежнему требуют внешних длин; все стадии открыты.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_audio_mix_s16` | function | [include/flashvm/multimedia.h:179](../include/flashvm/multimedia.h#L179) |
| `fvm_call_bytes` | function | [include/flashvm/value.h:148](../include/flashvm/value.h#L148) |
| `fvm_construct_bytes` | function | [include/flashvm/value.h:227](../include/flashvm/value.h#L227) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_EXCEPTION` | enum constant | [include/flashvm/flashvm.h:50](../include/flashvm/flashvm.h#L50) |
| `fvm_exec_clip_point` | function | [include/flashvm/execution.h:76](../include/flashvm/execution.h#L76) |
| `fvm_exec_clip_world_matrix` | function | [include/flashvm/execution.h:64](../include/flashvm/execution.h#L64) |
| `fvm_exec_delete_path` | function | [include/flashvm/execution.h:495](../include/flashvm/execution.h#L495) |
| `fvm_exec_detach_clip` | function | [include/flashvm/execution.h:323](../include/flashvm/execution.h#L323) |
| `fvm_exec_frame_request` | function | [include/flashvm/execution.h:446](../include/flashvm/execution.h#L446) |
| `fvm_function_construct` | function | [include/flashvm/function.h:85](../include/flashvm/function.h#L85) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `FVM_Gradient` | struct | [include/flashvm/gradient.h:48](../include/flashvm/gradient.h#L48) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `fvm_path_stroke_gradient` | function | [include/flashvm/gradient.h:82](../include/flashvm/gradient.h#L82) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_swf_sound_event_submit` | function | [include/flashvm/swf_sound.h:195](../include/flashvm/swf_sound.h#L195) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
| `FVM_WatchWriteScope` | class | [src/core/watch_write_scope.hpp:9](../src/core/watch_write_scope.hpp#L9) |
<!-- source-links:end -->
