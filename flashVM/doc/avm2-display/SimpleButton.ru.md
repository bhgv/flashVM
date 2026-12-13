# SimpleButton

[English](SimpleButton.md) · [Сцена AVM2](README.ru.md)

```actionscript
new SimpleButton(upState:DisplayObject = null, overState:DisplayObject = null,
                 downState:DisplayObject = null, hitTestState:DisplayObject = null)
```

Создаёт отдельный интерактивный объект. Первые три аргумента задают графику
в покое, при наведении и при нажатии. Четвёртый задаёт область попадания Stage
в локальных координатах кнопки. Если он равен null, Stage пропускает кнопку
при обработке ввода. Одну фигуру можно использовать и для отрисовки, и для
попадания.

Свойства `upState`, `overState`, `downState` и `hitTestState` возвращают те же
объекты, которые переданы конструктору или присвоены позже. Присваивание null
очищает состояние. Видимый объект в SWF 9 принадлежит кнопке в нативном
дереве сцены. Отдельная область попадания остаётся вне отрисовки. Присваивание
видимого состояния сразу меняет дерево. Для аргумента неверного типа
возникает TypeError, для предка или Stage возникает ArgumentError.

```actionscript
var button:SimpleButton = new SimpleButton(idle, hover, pressed, hit);
addChild(button);
```

Подкласс может вызвать базовый конструктор в фильме без привязки словаря.
Подкласс авторского DefineButton2 сохраняет состояния SWF при вызове
`super()`. Доступ из скрипта к этим авторским состояниям остаётся открытой
задачей.

[Конструктор и свойства AVM2](../../src/avm2/simple_button.cpp) ·
[Состояния и попадание](../../src/standard/movieclip_button_states.cpp) ·
[Проверка SWF 9](../../tests/avm2_simple_button.cpp)
