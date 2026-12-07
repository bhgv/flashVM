# Stage.align

[English](../en/Stage.align.md)

Выбирает границу или угол для размещения ролика в рабочей области. Пустое значение центрирует по обеим осям.

## Синтаксис

```actionscript
align:String
```

## Результат и поведение

Используйте T или B для верха и низа, L или R для левой и правой стороны. Обозначения можно объединять, например TL или BR.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Пространство Stage пока не реализовано во FlashVM. Запускайте пример в классическом плеере. Во FlashVM область сцены задаёт приложение-хост.

## Пример

```actionscript
Stage.scaleMode = "noScale";
Stage.align = "TL";
trace(Stage.align);
```

## См. также

[Stage](Stage.md) · [Stage.scaleMode](Stage.scaleMode.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STAGE_QUALITY.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#align)
