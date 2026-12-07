# Re.source

[English](../en/Re.source.md)

Возвращает строку `pattern`. Конструктор удерживает собственную копию и защищает свойство от присваивания и удаления.

## Синтаксис

```actionscript
pattern.source:String
```

## Пример

```actionscript
var re = new Re("a+");
trace(re.source);
```

Расширение FlashVM для AS1/AS2. DisVM необязательна.

[Re](Re.md) · [Re.test](Re.test.md) · [Re.exec](Re.exec.md) · [Реализация](../../../flashVM/src/standard/regex_as.cpp)
