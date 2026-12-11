# String.scalarCount

[English](STRING_SCALAR_COUNT.md) · [String](STANDARD_STRING.ru.md)

`text.scalarCount(first, last)` — расширение FlashVM для ActionScript `String`. Индексы UTF-16 `first` и `last` по умолчанию равны нулю и `text.length`. Метод считает символы в полуинтервале `[first, last)`, ограничивает индексы границами строки и возвращает ноль для обратного диапазона. Целая суррогатная пара и суррогат без второй половины внутри диапазона считаются за один символ.

Метод возвращает число и использует обычное приведение индексов ActionScript. Вызов идёт в потоке владельца VM с учётом бюджета исполнения. Ошибки преобразования передаются вызывающему. Строка доступна для следующих вызовов.

```actionscript
var text = "A" + String.fromCharCode(55357, 56898) + "B";
trace(text.scalarCount(1, 3));   // 1
```

Обе границы охватывают дополнительный символ целиком.

При сборке SWF 9 с AVM2 по исходным объявлениям Flash Player вызывайте
расширение через получатель с динамическим типом.
[Реализация SWF 9](../src/avm2/string_members.cpp) · [Тест Flex](../tests/fixtures/avm2/demo/TextNumericMovie.as)

[String.scalarOffset](STRING_SCALAR_OFFSET.ru.md) · [Реализация](../src/standard/string_indexed.inc) · [Проверка UTF-16](../tests/standard_utf16.c)
