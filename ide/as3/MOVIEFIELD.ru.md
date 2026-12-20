# Idevector.moviefield

[English](MOVIEFIELD.md) · [Интерфейс](../dis/bridge/idevector.m) · [Реализация](../dis/bridge/idevectortiming.b) · [Пример](../tests/as3-library-model.b)

Подключите `sys.m` и `idevector.m`, загрузите `Idevector` по `Idevector->PATH`.
Владелец окна AS3 вызывает синхронную функцию Limbo для проверенной сцены
в своём потоке. Запросов ввода-вывода и параметра отмены нет. Проверка
может заново разобрать весь SVG.

```limbo
(value, project, rows) := vector->moviefield(doc, 1, vector->FrameRate, 1, "24");
```

Здесь `doc` — текущая сцена, 1 — номер кадра от 1 до 120. Поле задают
[FrameLabel](FRAME-LABEL.ru.md), [FrameRate](FRAME-RATE.ru.md),
[FrameMinimum](FRAME-MINIMUM.ru.md) или [FrameScript](FRAME-EDIT.ru.md). Для чтения передайте 0, для записи 1.
Последний параметр содержит строку замены и игнорируется при чтении.
Пример предлагает частоту 24 кадра/с. Возвращаются текст поля, полный SVG
и строки метаданных. Пустой SVG означает отказ. При чтении и совпадении
значений возвращается исходный SVG. Сама функция документ не изменяет.
[Владелец](../dis/bridge/idedeskpane-scene.b) сверяет кадр, ревизию и право
менять частоту, затем записывает одну правку в историю. Памятью строк
управляет DisVM.

Для `FrameScript` передайте байты UTF-8 строчными шестнадцатеричными цифрами,
например `73746f7028293b` для `stop();`. Пустая строка удаляет запись.
[Владелец](../dis/bridge/idedeskpane-framesource.b) сверяет документ и прежний
текст. [IDE](../dis/app/desktop-frame-source.b) компилирует код перед передачей.
Модель проверяет формат записи.
