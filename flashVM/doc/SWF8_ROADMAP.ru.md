# FlashVM и SWF 1–8

[English](SWF8_ROADMAP.md) · [Дорожная карта](ROADMAP.md) · [История совместимости](COMPATIBILITY_STATUS.md)

Плеер загружает FWS и CWS и исполняет AVM1. Здесь указаны рабочие возможности
и пробелы SWF 1–8, расширений ActionScript и связи с DisVM. Для запуска фильма
важны и версия файла, и используемые в нём возможности.

| Раздел | Работает | Осталось |
| --- | --- | --- |
| Контейнер и исполнение | FWS 1–8, CWS 6–8, Protect, ScriptLimits и флаг UseNetwork, интерпретатор AVM1 и машинный JIT в поддерживаемых сборках, лексические функции, исключения и преобразования по версии SWF. [Загрузка](SWF_LOADING.ru.md) · [Цели JIT](JIT_TARGETS.ru.md) | Расширить корпус настоящих фильмов и сравнить поведение разных версий с эталонным плеером. [Средство сверки](SWF_REFERENCE_RUNNER.md) |
| Шкала и графика | Кадры корня и спрайтов, внешние библиотеки символов, размещение, эффекты из SWF 8, фильтры MovieClip, Button и TextField, повторное использование растра подходящих слоёв, карты смещения с выборкой за пределами окна в пределах бюджета растра и фильтры тени, свечения и рельефа в BitmapData, blendMode для MovieClip и Button, ClipDepth, ClipActions, растры, Shape4 и морфинг, класс Button с авторскими цветами и звуками, SetTabIndex, векторный setMask, попадание по форме и scale9Grid. [Фильтры](AVM1_DISPLAY_FILTERS.ru.md) · [Общие библиотеки](SWF_IMPORT_ASSETS.ru.md) · [Кнопки и Scale9](SWF_BUTTON_GRID.ru.md) | Оставшиеся сочетания масок, области фильтров, превышающие бюджет растра, полная сверка растровых фильтров, кэширование масок, вложенных и отложенных слоёв, параметры штрихов и полная доступность Button. |
| Текст и стандартные объекты | Встроенные контуры DefineFont/2/3 в DefineText/2 и локальные для фильма DefineFont2/3 и парный кернинг в динамических TextField, ввод в TextField с системным шрифтом, маскировка паролей, restrict, привязка к переменным AVM1, цвета HTML, TextFormat, Array, Date, BitmapData, деревья XML/XMLNode и локальный SharedObject с зарегистрированными классами AMF0 в файлах SOL. [Текст из SWF](SWF_AUTHORED_TEXT.ru.md) · [Текстовые API](STANDARD_TEXT.ru.md) · [SharedObject](AVM1_SHARED_OBJECT.ru.md) | Смешанное форматирование HTML, расширенное сглаживание, экспорт встроенных шрифтов, удалённый SharedObject, диалог квоты и полная сверка ссылок SOL. |
| Данные и загрузка | GET и POST для XML и LoadVars с заголовками, переадресацией в настольном плеере и HTTP-статусом SWF 8, MovieClipLoader для существующих клипов, фоновый TCP через XMLSocket с автоматическими и явными политиками и LocalConnection между контекстами и процессами Linux с одним эффективным UID. Настольный транспорт проверяет корневые политики HTTP. NetConnection отправляет вызовы AMF0 по HTTP. [Загрузка данных](AVM1_XML_DATA.ru.md) · [MovieClipLoader](AVM1_MOVIE_LOADER.ru.md) · [Соединения](AVM1_CONNECTIONS.ru.md) · [AMF0](AVM1_NET_REMOTING.ru.md) | Браузерный send(), привилегированные порты приложения и полная локальная песочница, LocalConnection на других ОС и обмен с плеером Adobe, остальные цели MovieClipLoader и интеграция с другими хостами. |
| Звук и видео | Корневые звуковые ресурсы и потоковые PCM, ADPCM и MP3, звуки переходов кнопок и управление связанными ресурсами корня через AS Sound с матрицей громкости и событием завершения. Встроенный ScreenVideo v1, Sorenson Spark и VP6 в сборках MEDIA, экземпляры AS Video с clear, smoothing и deblocking. Sound.loadSound() загружает внешний MP3. NetStream воспроизводит FLV из файла или по HTTP по мере загрузки, включая ScreenVideo v1, PCM и MP3, метаданные AMF0 и события буфера. В MEDIA доступны Sorenson Spark, VP6, VP6 с альфа-каналом, ScreenVideo v2 и AAC. [NetStream](AVM1_NET_STREAM.ru.md) · [Sound](AVM1_SOUND.ru.md) · [Video](AVM1_VIDEO.ru.md) | Проигрывание внешнего MP3 до конца загрузки, общие настройки звука клипа, звук дочерних шкал, дополнительные форматы FLV, точное соответствие порядка событий, RTMP и камера. |
| Расширения | Задачи AS1 и AS2 в потоках ОС, отмена и уведомления об изменении захватов, каналы, представления SRecord и ссылки на переменные. [Задачи](ASINC_TASK.ru.md) · [Ссылки](AS_VARIABLE_REFS.ru.md) · [S-записи](UNIBUS_SRECORD.ru.md) | Захват живого `ref` между кучами, общая идентичность вложенных объектов в разных захваченных переменных и прямой доступ потока к живому MovieClip. |
| StyxRPC | C SDK и DisVM используют общий формат S-записей, ссылки с областью действия и файловые операции. Ожидающая операция именованного канала держит одно чтение до ответа или отмены. [C SDK](../../lib/styxrpc/README.ru.md) · [Именованные каналы](../../lib/styxrpc/reference/named_channel.ru.md) | При необязательном колбэке отмены C SDK по-прежнему проверяет предикат вызывающего. |

Часы контекста продвигают загруженный корень через [`fvm_advance`](../include/flashvm/flashvm.h#L97). Приложения
и настольный плеер используют один импортёр шкалы. [Часы](FVM_ADVANCE.ru.md) · [Корень](SWF_ROOT.ru.md)

Текущая проверка выполнена на Linux x86-64. Проверки отдельных платформ,
эталонных плееров и физических устройств описаны в документации соответствующих
возможностей.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
<!-- source-links:end -->
