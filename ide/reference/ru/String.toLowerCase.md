# String.toLowerCase

[English](../en/String.toLowerCase.md)

Перевести строку в нижний регистр по действующим правилам FlashVM.

## Синтаксис

```actionscript
text.toLowerCase():String
```

## Результат и ошибки

Возвращает новую строку. Загруженный SWF применяет таблицу Flash к отдельным единицам UTF-16. Суррогатные единицы сохраняются, преобразования с расширением и контекстные замены не выполняются. Хост без загруженного SWF использует свою таблицу Unicode.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

В загруженном ролике FlashVM выводит `gpu desk`.

```actionscript
var text = "GPU Desk";
trace(text.toLowerCase());
```

[String.toUpperCase](String.toUpperCase.md) · [String.indexOf](String.indexOf.md) · [Руководство по реализации](../../../flashVM/doc/STRING_LEGACY_CASE.md) · [Реализация](../../../flashVM/src/standard/string.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/String.html#toLowerCase%28%29)
