# FlashVM и SWF 1–8

[English](SWF8_ROADMAP.md) · [Дорожная карта](ROADMAP.md) · [История совместимости](COMPATIBILITY_STATUS.md)

Плеер загружает FWS и CWS и исполняет AVM1. Здесь указаны рабочие возможности
и пробелы SWF 1–8, расширений ActionScript и связи с DisVM. Для запуска фильма
важны и версия файла, и используемые в нём возможности.

| Раздел | Работает | Осталось |
| --- | --- | --- |
| Контейнер и исполнение | FWS 1–8, CWS 6–8, Protect, ScriptLimits и флаг UseNetwork, интерпретатор AVM1 и машинный JIT в поддерживаемых сборках, лексические функции, исключения и преобразования по версии SWF. [Загрузка](SWF_LOADING.ru.md) · [Цели JIT](JIT_TARGETS.ru.md) | Расширить корпус настоящих фильмов и сравнить поведение разных версий с эталонным плеером. [Средство сверки](SWF_REFERENCE_RUNNER.md) |
| Шкала и графика | Кадры корня и спрайтов, связанные ресурсы, размещение и перемещение, фильтры и смешивание PlaceObject3, маски ClipDepth, ClipActions, растры, поддерживаемые стили Shape4 и морфинг фигур. [Команды сцены](SWF_SCENE_CONTROLS.md) · [ClipActions](CLIP_ACTIONS.ru.md) | Учёт масок при вводе и попадании, свойства фильтров и setMask в AS, авторские кнопки, Scale9 и оставшиеся параметры штрихов. |
| Текст и стандартные объекты | DefineText/2 со встроенными контурами DefineFont/2/3, поля TextField с системным шрифтом без пользовательского ввода, TextField и TextFormat из сценария, Array, Date и BitmapData. [Текст из SWF](SWF_AUTHORED_TEXT.ru.md) · [Текстовые API](STANDARD_TEXT.ru.md) | Встроенные контуры в динамических полях, привязка переменной AVM1, ввод и форматированный текст, расширенное сглаживание, XML/XMLSocket и SharedObject. |
| Звук и видео | Звуковые ресурсы корня и потоковые PCM, ADPCM и MP3. Встроенные Sorenson Spark, ScreenVideo и VP6 в сборках MEDIA. [Микшер](SWF_SOUND_MIXER.ru.md) · [Видео](../../examples/firststeps/video/README.md) | AS Video и NetStream, сверка оставшихся кодеков и флагов, полная синхронизация звука дочерних шкал. |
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
