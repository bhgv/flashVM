# FlashVM и SWF 1–8

[English](SWF8_ROADMAP.md) · [Дорожная карта](ROADMAP.md) · [История совместимости](COMPATIBILITY_STATUS.md)

Плеер загружает FWS и CWS и исполняет AVM1. Здесь указаны рабочие возможности
и пробелы SWF 1–8, расширений ActionScript и связи с DisVM. Для запуска фильма
важны и версия файла, и используемые в нём возможности.

| Раздел | Работает | Осталось |
| --- | --- | --- |
| Контейнер и исполнение | FWS 1–8, CWS 6–8, интерпретатор AVM1 и машинный JIT в поддерживаемых сборках, лексические функции, исключения и преобразования по версии SWF. [Загрузка](SWF_LOADING.ru.md) · [Цели JIT](JIT_TARGETS.ru.md) | Расширить корпус настоящих фильмов и сравнить поведение разных версий с эталонным плеером. [Средство сверки](SWF_REFERENCE_RUNNER.md) |
| Шкала и графика | Кадры корня и спрайтов, связанные ресурсы, размещение и перемещение, включая обычный PlaceObject3 в SWF 8. ClipActions, встроенные растры и поддерживаемые заливки и обводки Shape4. [Команды сцены](SWF_SCENE_CONTROLS.md) · [ClipActions](CLIP_ACTIONS.ru.md) | Маски ClipDepth, DefineMorphShape, авторские кнопки, фильтры размещения и особые режимы смешивания. У BitmapData есть отдельные операции фильтрации. |
| Текст и стандартные объекты | TextField и TextFormat из сценария, шрифты хоста, Array, Date и BitmapData. [Текстовые API](STANDARD_TEXT.ru.md) | Авторские теги текста и встроенных шрифтов, оставшаяся часть форматированного текста, XML/XMLSocket и локальный SharedObject. |
| Звук и видео | Звуковые ресурсы корня и потоковые PCM, ADPCM и MP3. [Микшер](SWF_SOUND_MIXER.ru.md) · [Потоковый MP3](SWF_STREAM_MP3.md) | Теги встроенного видео, оставшиеся кодеки и полная синхронизация звука дочерних шкал. |
| Расширения | Задачи AS1 и AS2 в потоках ОС, отмена и уведомления об изменении захватов, каналы, представления SRecord и ссылки на переменные. [Задачи](ASINC_TASK.ru.md) · [Ссылки](AS_VARIABLE_REFS.ru.md) · [S-записи](UNIBUS_SRECORD.ru.md) | Захват живого `ref` между кучами, общая идентичность вложенных объектов в разных захваченных переменных и прямой доступ потока к живому MovieClip. |
| StyxRPC | Самостоятельный C SDK и нативная DisVM используют общий формат S-записей именованных каналов, ссылки с областью действия и файловые операции. [C SDK](../../lib/styxrpc/README.ru.md) · [Ссылки модулей](../../lib/styxrpc/reference/module_refs.ru.md) | Именованные каналы ещё опрашивают готовность ответа. Для отложенного ввода-вывода Styx нужно согласовать обе реализации сервера и клиент Limbo. |

Кадры загруженной сцены продвигает API MovieClip или настольный плеер.
Контекстная функция [`fvm_advance`](../include/flashvm/flashvm.h#L94) пока возвращает
[`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48). [Шкала MovieClip](SWF_MOVIECLIP_TIMELINE.md)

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
| `fvm_advance` | function | [include/flashvm/flashvm.h:94](../include/flashvm/flashvm.h#L94) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
