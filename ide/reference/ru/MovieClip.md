# MovieClip

Объект сцены с временной шкалой и собственной системой координат. В клипе могут находиться другие клипы, фигуры и текст.

## Создание

createEmptyMovieClip создаёт именованный дочерний клип на заданной глубине. attachMovie размещает экспортированный символ.

## Пример

```actionscript
var drawing = _root.createEmptyMovieClip("drawing", 10);
drawing.moveTo(20, 20);
drawing.lineStyle(2, 0x224466);
drawing.lineTo(140, 80);
```

## См. также

MovieClip.gotoAndStop · MovieClip.attachMovie · MovieClip.createEmptyMovieClip
