# Отображение стандартного курсора в SDL

[English](AVM2_CURSOR_SDL.md) · [Общий API курсора](AVM2_MOUSE_CURSOR.ru.md)

Автономный SDL2-плеер объявляет поддержку постоянного указателя до
исполнения первого кадра. VM не владеет курсором или окном SDL. Оба движка AVM2
записывают общий запрос контекста, а цикл отображения читает его.

| Запрос VM | Действие в потоке владельца SDL |
| --- | --- |
| ARROW | SDL_SYSTEM_CURSOR_ARROW |
| BUTTON, HAND | SDL_SYSTEM_CURSOR_HAND |
| IBEAM | SDL_SYSTEM_CURSOR_IBEAM |
| AUTO, CUSTOM | Возврат владения формой и восстановление прежнего курсора хоста |

CUSTOM — [логический запрос растра](AVM2_CURSOR_IMAGE.ru.md); адаптер
пока объявляет false для собственных нативных изображений.

Форма и видимость независимы. Адаптер формы владеет не более чем тремя
объектами курсоров SDL на окно. Он получает единственное глобальное
владение формой SDL, только когда окно имеет фокус мыши и не находится
в background. Перед передачей между окнами плеера прежнее владение
завершается. Более поздняя внешняя замена курсора сохраняется при
освобождении. Встраивающий хост должен сохранять заимствованный исходный
курсор до возврата владения. При закрытии освобождаются только свои формы.

Пути timer-only, dummy, offscreen и Android объявляют false для
постоянного указателя. Если backend не может создать все три формы,
он также объявляет false; логические запросы и общий ввод при этом
сохраняются. Испытания физических устройств, MouseCursorData, анимация
и AUTO по цели списка отображения остаются открытыми.

## Воспроизведение теста

Соберите существующий desktop frontend с включёнными тестами вне
дерева исходников. Для положительной проверки форм нужен Linux X11/Xvfb;
Xvfb — средство тестирования, а не зависимость плеера.

```sh
cmake --build . --target flashvm_frontend_cursor_shape
SDL_VIDEODRIVER=x11 SDL_RENDER_DRIVER=software xvfb-run -a \
  ./frontend/flashvm_frontend_cursor_shape
```

Тест проверяет настоящий объект курсора SDL, AUTO, применение в окне
с фокусом, выход указателя, передачу владения, внешнюю замену курсора
хостом и capability offscreen. Код 77 означает, что видео-бэкенд не
предоставляет системные формы; это не подтверждение физических устройств.
Прежние регрессии видимости и владения подсистемами SDL остаются отдельными.

Сквозной исходный AS3-тест плеера (укажите checkout FlashVM и закреплённый ASC/Ruffle):

```sh
ROOT=/path/to/flashVM
cmake --build . --target flashvm_player
xvfb-run -a python3 "$ROOT/flashVM/frontend/tests/cursor_host_movie.py" \
  --ruffle /path/to/ruffle --player "$PWD/frontend/flashvm_player" \
  --source "$ROOT/flashVM/examples/actionscript/swf10_mouse_cursor/CursorHostMovie.as"
```

Реализация: [владение SDL](../frontend/common/sdl_cursor_shape.inc),
[оконный адаптер](../frontend/common/sdl_window.c),
[регрессия C90](../frontend/tests/cursor_shape.c).
