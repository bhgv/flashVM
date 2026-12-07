# Stage.showMenu

[English](../en/Stage.showMenu.md)

Сохраняет предпочтение видимости меню сцены. Стандартные пункты определяет классический плеер.

## Синтаксис

```actionscript
showMenu:Boolean
```

Значение по умолчанию — `true`. FlashVM хранит настройку для хоста. В Windows меню открывается правым щелчком по системному заголовку окна SDL. Значение `false` скрывает меню качества и оставляет About FlashVM.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM с версии 0.2011. Доступно в самостоятельной FlashVM и в связке с DisVM.

## Пример

```actionscript
Stage.showMenu = false;
trace(Stage.showMenu);
```

## См. также

[Stage](Stage.md) · [Stage.scaleMode](Stage.scaleMode.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STAGE_VIEWPORT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#showMenu)
