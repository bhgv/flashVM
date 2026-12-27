# Классы событий StageVideo (R10)

[English](AVM2_STAGE_VIDEO_EVENTS.md) · [Нативные плоскости](STAGE_VIDEO_PLANES.ru.md) · [Исполняемый пример AS3](../examples/actionscript/swf11_stage_video_events/README.ru.md)

Нативные подклассы Event реализуют данные и уведомления StageVideo.
Настроенная плоскость означает управляемую хостом поверхность вывода CPU
или платформы, но не наличие GPU-декодера или камеры. API доступен во FlashVM начиная с FP10.2 (SWF 11–12 с AUTO).
Допуск имён классов учитывает потолок API содержащего их SWF.

| Класс | Конструктор и поддержанные поля |
| --- | --- |
| `flash.events.StageVideoAvailabilityEvent` | `(type:String, bubbles:Boolean=false, cancelable:Boolean=false, availability:String=null)`; только чтение `availability:String`; `STAGE_VIDEO_AVAILABILITY="stageVideoAvailability"`. |
| `flash.events.StageVideoEvent` | `(type:String, bubbles:Boolean=false, cancelable:Boolean=false, status:String=null, colorSpace:String=null)`; только чтение `status:String`, `colorSpace:String`; `RENDER_STATE="renderState"`, `RENDER_STATUS_ACCELERATED="accelerated"`, `RENDER_STATUS_SOFTWARE="software"`, `RENDER_STATUS_UNAVAILABLE="unavailable"`. |
| `flash.media.StageVideoAvailability` | Константы `AVAILABLE="available"`, `UNAVAILABLE="unavailable"`. |

Явно созданные события используют общий типизированный механизм
EventDispatcher, включая обычную отмену, если событие допускает её.
Пропущенные строковые данные равны null. Общий механизм событий владеет
данными и учитывает GC. Статус и цветовое пространство искусственного
события описывают только его, а не возможности мультимедиа.

## Доступность хоста

Хост задаёт [fvm_stage_video_configure](FVM_STAGE_VIDEO_CONFIGURE.ru.md) от 0 до 4.
Функция запрашивает перерисовку, но не вызывает AS3. При следующем
[fvm_stage_prepare_render](FVM_STAGE_PREPARE_RENDER.ru.md) в потоке владельца
для активной Stage с профилем корня FP10.2 или выше VM доставляет
невсплывающее неотменяемое StageVideoAvailabilityEvent самой Stage.
Оно идёт после уведомления fullscreen и до `Event.RENDER`.
На первой границе сообщается текущая доступность; затем — только переход
между нулём и ненулевым числом. Настройки до границы объединяются.
Переход между ненулевыми числами не порождает событие. Событие без
слушателей не повторяется; новая Stage имеет своё начальное состояние.
Ошибка слушателя передаётся вызывающему; отмеченное как доставленное
состояние при ошибке не повторяется. Поток worker или вызов устройства
не обращается к слушателю скрипта. Хост обязан подготовить сцену перед выводом.

## Доставка renderState владельцем

После доступности Stage и до обычной рассылки render каждый уже созданный
объект StageVideo получает невсплывающее неотменяемое StageVideoEvent типа
renderState для начального флага и его изменений. Текущий контракт CPU
сообщает `software`, если привязанный источник успешно опубликовал кадр,
иначе `unavailable`. Это не утверждение о выводе пикселей физическим
устройством. Размещение, depth и следующие кадры того же состояния не
порождают повтор. Цветовое пространство — null, так как снимок не ведёт
согласование цвета. accelerated поддерживается в искусственных событиях,
но CPU-путь его не отправляет.

Владелец получает снимок объектов кэша в порядке индексов плоскостей и
удерживает их на время доставки. Удалённые объекты и изменённые предыдущим
обработчиком флаги пропускаются; изменения запрашивают следующий вывод.
Новые объекты запрашивают начальный вывод, в том числе при получении во
время обычного render. Привязка, отвязка, декодирование и копирование
не вызывают слушателей непосредственно. Флаг отмечается до доставки
(даже без слушателей); ошибка передаётся, уже отмеченное событие не
повторяется. Без созданных объектов VM не выделяет их ради уведомления.

[Пример StageVideo](../examples/actionscript/swf11_stage_video_objects/README.ru.md)
проверяет точные трассы, включая привязку, отвязку, повторную привязку,
объединение изменений, GC и отзыв объектов. Это локальный CPU-контракт,
а не историческая совместимость устройств.
[Справочник AIR SDK StageVideo](https://airsdk.dev/reference/actionscript/3.0/flash/media/StageVideo.html)
описывает класс и цель события, но не возможности устройств этого хоста.

## Проверка и ограничения

[Фильм ASC и эталонная трасса](../examples/actionscript/swf11_stage_video_events/StageVideoEventsMovie.as)
проверяют значения по умолчанию, константы, рефлексию, типизированную
доставку, отмену и уведомления владельца в интерпретаторе и JIT.
Отрицательные тесты отклоняют старые контейнеры и профили до исполнения ABC.
Используются логические нативные плоскости, не физический экран или GPU-декодер.

[Объекты StageVideo, Stage.stageVideos и attachNetStream](AVM2_STAGE_VIDEO.ru.md) теперь доступны. attachCamera из AS3, аппаратный вывод, согласование цвета, поля AIR driver/reason/codecInfo и полная историческая совместимость пока открыты. Новых зависимостей
от кодеков или платформ нет.

Реализация: [нативные данные событий](../src/avm2/payload_events.cpp),
[доступность владельцем](../src/avm2/stage_video_events.cpp),
[доставка состояния плоскости](../src/avm2/stage_video_objects.cpp),
[ограничение версии](../src/avm2/builtin_version.hpp),
[тест хоста](../tests/avm2_stage_video_events.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:118](../include/flashvm/stage.h#L118) |
| `fvm_stage_video_configure` | function | [include/flashvm/stage_video.h:50](../include/flashvm/stage_video.h#L50) |
<!-- source-links:end -->
