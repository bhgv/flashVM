# Stage.onResize

[English](../en/Stage.onResize.md)

Обрабатывает изменение области хоста, когда [Stage.scaleMode](Stage.scaleMode.md) установлен в `noScale`. Добавьте метод в объект-слушатель и зарегистрируйте его с помощью [Stage.addListener](Stage.addListener.md).

## Синтаксис

```actionscript
listener.onResize = function() { /* разложить элементы сцены */ };
```

Метод вызывается без параметров. Внутри него [Stage.width](Stage.width.md) и [Stage.height](Stage.height.md) уже возвращают новые размеры. Первый размер от хоста инициализирует область. Последующие изменения вызывают обработчик. Чтобы отписаться, вызовите [Stage.removeListener](Stage.removeListener.md).

## Доступность

- Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM с версии 0.2011, самостоятельно и в связке с DisVM. Хост должен сообщать об изменении размера области.

## Пример

```actionscript
Stage.scaleMode = "noScale";
Stage.align = "TL";
var layout = new Object();
layout.onResize = function() {
    trace(Stage.width + " x " + Stage.height);
};
Stage.addListener(layout);
layout.onResize();
```

Измените размер окна плеера, чтобы увидеть новые размеры. Вызов метода после регистрации выводит также начальный размер.

## См. также

[Stage](Stage.md) · [Stage.removeListener](Stage.removeListener.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#onResize)
