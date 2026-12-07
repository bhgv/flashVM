# Re.exec

[English](../en/Re.exec.md)

Ищет в строке `text` с начала. Возвращает `null` при отсутствии совпадения или новый объект с `index` (смещение в байтах UTF-8 от нуля) и `length` (размер совпадения в байтах). При исчерпании бюджета движок может вернуть ошибку неподдерживаемой операции.

## Синтаксис

```actionscript
pattern.exec(text:String):Object
```

## Пример

```actionscript
var re = new Re("x.y");
var hit = re.exec("zzxayzz");
trace(hit.index);
trace(hit.length);
```

Расширение FlashVM для AS1/AS2. DisVM необязательна.

[Re](Re.md) · [Re.test](Re.test.md) · [Реализация](../../../flashVM/src/standard/regex_as.cpp)
