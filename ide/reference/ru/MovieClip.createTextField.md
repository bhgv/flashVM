# MovieClip.createTextField

[English](../en/MovieClip.createTextField.md)

Добавляет именованный TextField для вывода или ввода текста. Поле занимает слот в общей таблице глубин.

## Синтаксис

```actionscript
parent.createTextField(instanceName:String, depth:Number, x:Number, y:Number, width:Number, height:Number):TextField
```

## Параметры

- `instanceName` — Имя экземпляра в родителе. Используйте уникальную строку без символа NUL.
- `depth` — Целая глубина у этого родителя, от −16384 до 1048575 в FlashVM. Для динамической графики используйте неотрицательные глубины.
- `x, y` — Положение верхнего левого угла поля в локальных пикселях родителя.
- `width, height` — Ширина и высота поля в пикселях. Задайте положительные размеры области текста.

## Результат и ошибки

FlashVM возвращает TextField и привязывает его по имени. Успешный вызов заменяет прежний объект на той же глубине. В классическом Flash Player 6 и 7 читайте поле по имени экземпляра. Возвращаемое значение описано с Flash Player 8.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Создайте подпись и задайте её содержимое. В журнале появится `Ready`.

```actionscript
var label = _root.createTextField("caption", 12, 8, 8, 140, 24);
label.text = "Ready";
trace(label.text);
```

[MovieClip](MovieClip.md) · [TextField.text](TextField.text.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [MovieClip.createEmptyMovieClip](MovieClip.createEmptyMovieClip.md) · [Руководство по реализации](../../../flashVM/doc/STANDARD_TEXT.md) · [Реализация](../../../flashVM/src/standard/movieclip_text_attach.inc#L12) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#createTextField%28%29)
