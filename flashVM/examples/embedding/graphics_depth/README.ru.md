# Перекрывающиеся треугольники с depth test на C90

[English](README.md) · [Исходник](main.c) · [API глубины](../../../doc/GRAPHICS_DEPTH.ru.md)

Оригинальная программа создаёт backbuffer 2x2 с D24S8, генерирует две стадии
MOV AGAL1, загружает три вершины и индексы. Очищает до прозрачного цвета,
depth=1, stencil=7, выбирает LESS с записью depth и рисует зелёным при z=0.5.
Затем меняет все z на 0.75 и рисует дальним красным. Первый пиксель должен
остаться зелёным, D24S8 — 00 00 80 07. Остальные пиксели прозрачны.

Использовать [настройку C90 draw](../graphics_draw/README.ru.md); из каталога сборки:

```sh
cmake --build . --target flashvm_examples_embedding_graphics_depth_main
./flashvm_examples_embedding_graphics_depth_main
```

Ожидается:

```text
depth triangle RGBA: 0 255 0 255
D24S8: 0 0 128 7
depth-fail stencil: 8
```

[Нативная регрессия](../../../tests/graphics_depth.c) проверяет восемь сравнений
глубины, маски, discard, разные W, откат, бюджет и потерю контекста.


Тот же закрытый треугольник рисуется с [действием stencil](../../../doc/GRAPHICS_STENCIL.ru.md)
инкремента при отказе depth. Байт stencil становится 8, зелёный цвет и depth 0.5 сохраняются.
