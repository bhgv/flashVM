# Идентификация и согласование профиля Stage3D (R24)

[English](AVM2_STAGE3D_PROFILE_MATCHING.md) · [Stage3D](AVM2_STAGE3D.ru.md) ·
[Baseline и constrained](AVM2_CONTEXT3D_PROFILE.ru.md) · [SWF21–24](SWF24_SUBSET.ru.md)

FlashVM 0.2775 различает профиль, фактически созданный графическим
провайдером, и имена, допущенные гостевым API. Допуск API не означает,
что устройство способно предоставить профиль.

## API AS3

| Член | Версия | Контракт данной реализации |
| --- | --- | --- |
| `Context3DProfile.BASELINE_EXTENDED:String` | FP11.8 / SWF21 | Статическая константа только для чтения `"baselineExtended"`. Одиночный запрос распознаёт её; по умолчанию провайдер сообщает асинхронный отказ; есть [явное включение CPU](AVM2_STAGE3D_EXTENDED.ru.md). |
| `Context3DProfile.STANDARD:String` | FP14 / SWF25 | По умолчанию асинхронный отказ. Прямой запрос после включения CPU через [fvm_stage3d_configure_standard_reference](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.ru.md). |
| `Context3DProfile.STANDARD_CONSTRAINED:String` | FP16 / SWF27 | [`standardConstrained`](SWF27_SUBSET.ru.md#limited) |
| `Context3DProfile.STANDARD_EXTENDED:String` | FP17 / SWF28 | [`standardExtended`](SWF28_SUBSET.ru.md#targets) — асинхронный отказ. |
| `Context3D.profile:String` | FP12 / SWF23 | Профиль поколения — `baseline`, `baselineConstrained`, `baselineExtended`, `standard`, `standardConstrained`. |
| `Stage3D.requestContext3DMatchingProfiles(profiles:Vector.<String>):void` | FP12 / SWF23 | Допускает непустой вектор точного типа и известных профилей; планирует согласование GPU без программной подмены. |

Учитываются потолок SWF исполняемого фильма и настройка API, в том числе
при поиске, reflection, заимствовании получателя и диспетчеризации.
Старый вызывающий не получает новые члены даже на объекте нового фильма.
Для скрытых нативных членов ещё возможен статус отсутствия/неподдержки VM,
а не точное историческое гостевое исключение.

```actionscript
import flash.display.Stage3D;
import flash.display3D.Context3DProfile;
import flash.events.Event;
import flash.events.ErrorEvent;

var plane:Stage3D = stage.stage3Ds[0];
plane.addEventListener(Event.CONTEXT3D_CREATE, function(e:Event):void {
    trace(plane.context3D.profile);
});
plane.addEventListener(ErrorEvent.ERROR, function(e:ErrorEvent):void {
    trace(e.text);
});
plane.requestContext3DMatchingProfiles(
    new <String>[Context3DProfile.BASELINE_EXTENDED,
                 Context3DProfile.BASELINE]);
```

Пример требует FP12 или новее. Текущий эталонный CPU-провайдер сообщит
ошибку при обслуживании следующей границы вывода, а не событие создания.
Для программного baseline следует явно использовать одиночный запрос.

## Проверка, владение и асинхронное завершение

- Метод согласования требует ровно один аргумент (1063 при иной арности).
  Не Vector.<String> — ошибка преобразования (1034); пустой список,
  null/неизвестные элементы и недопущенные имена — ArgumentError (2008).
  Каждый элемент расходует общий бюджет вычислительной работы.
- Обязателен уже зарегистрированный listener context3DCreate. Запрос
  согласования не может перекрываться с любым запросом в очереди той же
  плоскости в обе стороны. При отказе очередь и живое поколение не меняются.
  Обычные запросы сохраняют FIFO до 1024 записей на плоскость и обход по кругу.
- В очередь не попадают управляемые векторы или строки, лишь вид запроса.
  Мутация или сборка вектора не меняет завершение. Этого достаточно для
  отказа недоступного провайдера; будущая GPU-реализация обязана сохранять
  упорядоченный список и согласовывать по аппаратному контракту.
- Согласование требует GPU. Текущий провайдер не может его выполнить, даже
  если жив CPU baseline. Запрос поглощается, на границе вывода доставляется
  ErrorEvent.error, существующий контекст сохраняется. Распознанный
  одиночный baselineExtended по умолчанию завершается асинхронным отказом.
  [Явное включение CPU-профиля](AVM2_STAGE3D_EXTENDED.ru.md) не удовлетворяет аппаратному согласованию.
- Фактический профиль сохраняется при создании baseline/constrained.
  Потеря контекста восстанавливает тот же профиль; прежние объекты хранят
  своё имя и после dispose (диагностическое решение FlashVM, а не
  утверждение о поведении исторического Player).

Операции выполняются в потоке владельца VM плоскости; callback доставляется
существующим путём событий. В очереди отсутствуют ссылки GC.

## Проверка и оставшиеся работы

[Гостевой тест](../tests/avm2_stage3d_profile_matching.cpp) строит реальные
SWF21–24 ABC-замыкания рядом с SWF20, шесть потолков API, оба порядка корня,
интерпретатор и нативный JIT (96 комбинаций). Проверяются reflection,
неизменяемость профиля, ошибки аргументов, отсутствие listener, запрет
перекрытия, мутация/GC, асинхронные ошибки, сохранение живого поколения
и восстановление после потери.

Успешное аппаратное согласование, аппаратный baselineExtended, расширенные сжатые текстуры, дополнительные форматы прямоугольников (BGRA/NPOT уже покрыт [RectangleTexture](AVM2_RECTANGLE_TEXTURE.ru.md)), аппаратные лимиты, исторические исключения и
приёмка остаются открыты. R24 не закрыт.

[Декодер профиля](../src/avm2/stage3d_profiles.cpp#L38) ·
[Доступ к членам](../src/avm2/stage3d_members.cpp#L113) ·
[Проверка](../src/avm2/stage3d_calls.cpp#L94) ·
[Очередь](../src/avm2/stage3d_requests.cpp#L21) ·
[Доставка](../src/avm2/stage3d_objects.cpp#L297).

Исторические справочники:
[Stage3D matching](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display/Stage3D.html#requestContext3DMatchingProfiles()) ·
[Context3D.profile](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3D.html#profile) ·
[Context3DProfile](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3DProfile.html).

## Standard (0.2828)

[Standard / AGAL2](GRAPHICS_AGAL2.ru.md#guest-standard-02828) · [fvm_stage3d_configure_standard_reference](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.ru.md)

## Standard (0.2797)

В SWF25 с потолком FP14 доступна константа `STANDARD` со значением
`standard` через чтение и рефлексию. Даже передача класса нового фильма
старому не повышает потолок вызывающего. В явных запросах auto/software
и списке matching имя распознаётся; любой другой регистр символов или
неизвестный будущий профиль не допускается. В отсутствие полноценной
реализации Standard запрос auto/software асинхронно доставляет ErrorEvent,
не меняя существующий контекст, включая включённый baselineExtended.
Список matching по-прежнему требует GPU: никакого ложного fallback на CPU.
Для настоящего Standard необходимы MRT, float-текстуры и AGAL2
(см. [нативное подмножество](GRAPHICS_AGAL2.ru.md)).
Историческое поведение сверяется отдельно; успешный ordered-negotiation
на реальном GPU ещё не реализован.

Тест SWF21–25 с семью потолками, обоими порядками фильмов и обоими
движками (140 вариантов) проверяет также допуски STANDARD, auto/software,
отказ matching, неизменность поколения после GC, и отсутствие утечек
в ранние версии. Повторены тесты RectangleTexture, GameInput, BufferUsage,
ATF v2, wrap, динамического семплера и каталогов.

0.2831 · [Context3D.setRenderToTexture · MRT](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md#mrt)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage3d_configure_standard_reference` | function | [include/flashvm/stage3d.h:90](../include/flashvm/stage3d.h#L90) |
<!-- source-links:end -->
