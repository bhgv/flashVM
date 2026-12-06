# TextField.getDepth

[English](../en/TextField.getDepth.md)

Читает публичную глубину размещённого поля в списке отображения родителя.

## Синтаксис

```actionscript
field.getDepth():Number
```

## Результат и ошибки

Возвращает знаковое целое число для размещённого экземпляра. У отсоединённого поля или поля, созданного напрямую встраивающим приложением, результат undefined.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Запустите код в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `12`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
trace(field.getDepth());
```

[TextField](TextField.md) · [MovieClip.createTextField](MovieClip.createTextField.md) · [TextField.removeTextField](TextField.removeTextField.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L1683) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#getDepth%28%29)
