# flash.ui.Mouse

SDL2-плеер применяет стандартные и анимированные цветные формы в потоке владельца; dummy/offscreen не объявляют постоянный указатель. [SDL](../../../../flashVM/doc/AVM2_CURSOR_SDL.ru.md).

[English](../en/flash.ui.Mouse.md)

Статический интерфейс запросов курсора контекста FlashVM.
`hide()` и `show()` меняют видимость. С FP10.0 `cursor` выбирает
[стандартную форму](flash.ui.MouseCursor.md); неверная строка отклоняется.
С 10.1 свойство `supportsCursor` читает декларацию хоста. С 10.2
`supportsNativeCursor` читает отдельную декларацию хоста, а `cursor`
принимает [собственные имена, зарегистрированные хостом](../../../../flashVM/doc/AVM2_CURSOR_IMAGE.ru.md).
SDL объявляет нативную поддержку после успешного создания пробного цветного курсора.

С FP10.2 доступны `registerCursor` и `unregisterCursor`, использующие
[MouseCursorData](flash.ui.MouseCursorData.md) и общий C API снимков.

[Контракт](../../../../flashVM/doc/AVM2_MOUSE_CURSOR.ru.md) · [Пример](../../../../flashVM/examples/actionscript/swf10_mouse_cursor/README.ru.md)
