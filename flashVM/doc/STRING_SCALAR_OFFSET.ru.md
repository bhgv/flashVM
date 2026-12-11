# String.scalarOffset

[English](STRING_SCALAR_OFFSET.md) · [String](STANDARD_STRING.ru.md)

`text.scalarOffset(count)` — расширение FlashVM для ActionScript `String`. `count` задаёт смещение в символах от начала строки. По умолчанию это ноль. Результат — соответствующий индекс UTF-16. Целая суррогатная пара занимает две единицы, одиночный суррогат одну. При отрицательном смещении возвращается ноль, при выходе за пределы строки — `text.length`.

Метод возвращает число и использует обычное приведение индексов ActionScript. Вызов идёт в потоке владельца VM с учётом бюджета исполнения. Ошибки преобразования передаются вызывающему. Строка доступна для следующих вызовов.

```actionscript
var text = "A" + String.fromCharCode(55357, 56898) + "B";
trace(text.scalarOffset(2));   // 3
```

Первые два символа занимают три единицы UTF-16.

При сборке SWF 9 с AVM2 по исходным объявлениям Flash Player вызывайте
расширение через получатель с динамическим типом.
[Реализация SWF 9](../src/avm2/string_members.cpp) · [Тест Flex](../tests/fixtures/avm2/demo/TextNumericMovie.as)

[String.scalarCount](STRING_SCALAR_COUNT.ru.md) · [Реализация](../src/standard/string_indexed.inc) · [Проверка UTF-16](../tests/standard_utf16.c)
