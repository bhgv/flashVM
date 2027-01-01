# MovieClip._ymouse

[English](../en/MovieClip._ymouse.md)

Читает координату указателя по вертикали в локальных пикселях клипа. FlashVM применяет обратное физическое преобразование с учётом предков.

## Синтаксис

```actionscript
clip._ymouse:Number
```

## Результат и ошибки

Свойство доступно для чтения. Необратимая матрица вызывает ошибку. Для одной позиции указателя читайте обе координаты в одном обработчике ввода.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите ролик в окне и переместите указатель. В Output появится координата на момент выполнения кода кадра.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._ymouse);
```

[MovieClip](MovieClip.md) · [MovieClip._xmouse](MovieClip._xmouse.md) · [MovieClip.globalToLocal](MovieClip.globalToLocal.md) · [MovieClip.hitTest](MovieClip.hitTest.md) · [Руководство по реализации](../../../flashVM/doc/CLIP_POINTER.md) · [Реализация](../../../flashVM/src/standard/movieclip_prototype_entry.inc#L89) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_ymouse)
