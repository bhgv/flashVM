# as3_declarations_free

[English](as3_declarations_free.md) · [Фронтенд](README.ru.md) ·
[Объявление](frontend.h#L85) · [Реализация](declarations.c#L119)

`void as3_declarations_free(As3Declarations *declarations)` освобождает
массив, полученный от [as3_collect_declarations](as3_collect_declarations.ru.md).
Сама структура остаётся у вызывающего, указатель и счётчик обнуляются.
Допускается пустой результат или нулевой указатель.

Подключите цель C99 `as3_frontend`. Вызов обращается только к результату
и принадлежащей ему памяти. Завершите чтение элементов перед освобождением.
[Пример разбора](as3_collect_declarations.ru.md) показывает время жизни массива.
