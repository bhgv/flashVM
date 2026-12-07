# Button.hitTest

[English](../en/Button.hitTest.md)

Проверяет точку для кнопки из ролика. Флаг формы включает проверку геометрии Hit, при пропуске используются границы.

## Синтаксис

```actionscript
hitTest(x:Number, y:Number, [shapeFlag:Boolean]):Boolean
```

## Параметры

- `x` — Координата X точки в пикселях корневой шкалы.
- `y` — Координата Y точки в пикселях корневой шкалы.
- `shapeFlag` — True проверяет форму и действующую маску. False или пропуск проверяет границы.

## Результат и поведение

Возвращает Boolean. Активная маска ограничивает область попадания.

## Доступность

- Расширение FlashVM для кнопок из ролика. Самостоятельный и парный плееры используют одну проверку попадания.

## Пример

Разместите кнопку actionButton на корневой шкале. Выберите проверяемую точку в её области Hit.

```actionscript
var button = _root.actionButton;
trace(button.hitTest(20, 10, true));
```

## См. также

[Button](Button.md) · [Button.setMask](Button.setMask.md) · [MovieClip.hitTest](MovieClip.hitTest.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/SWF_BUTTON_GRID.ru.md)
