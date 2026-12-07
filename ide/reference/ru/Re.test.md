# Re.test

[English](../en/Re.test.md)

Ищет первое совпадение в строке `text`. Возвращает `true` при совпадении или `false` при отсутствии. Каждый вызов начинает поиск с начала. При исчерпании бюджета движок может вернуть ошибку неподдерживаемой операции.

## Синтаксис

```actionscript
pattern.test(text:String):Boolean
```

## Пример

```actionscript
var re = new Re("^ab+c$");
trace(re.test("abbbc"));
trace(re.test("abbbx"));
```

Расширение FlashVM для AS1/AS2. DisVM необязательна.

[Re](Re.md) · [Re.exec](Re.exec.md) · [Реализация](../../../flashVM/src/standard/regex_as.cpp)
