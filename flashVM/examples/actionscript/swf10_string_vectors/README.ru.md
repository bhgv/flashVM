# Векторы строк и псевдонимы классов AMF3

[English](README.md) · [API типизированных данных](../../../doc/AVM2_SWF10_CONTAINERS.ru.md)

Скомпилируйте [StringVectorMovie.as](StringVectorMovie.as) в SWF 10 существующим раннером исходных тестов. Ролик проверяет String и вложенные векторы String, начальные null, приведения, фиксированную длину, строки со счётной длиной (кириллица и встроенный нуль), рефлексию типов, точные байты AMF3 и общие объектные ссылки.

## Запуск

В сконфигурированном каталоге сборки FlashVM, указав закреплённый ASC в `FVM_RUFFLE_ASC_ROOT`:

```sh
cmake --build . --target flashvm_tests_avm2_string_vectors
ctest -V -R '^flashvm_tests_avm2_string_vectors(_swf9)?$'
```

Раннер компилирует AS3 с оптимизацией и без неё, сравнивает [трассу](StringVectorMovie.trace.txt) в двух движках и профилях AUTO, FP10.0, FP10.1. SWF 9 и FP9 отклоняются.

## AMF3

1. Создайте `new Vector.<String>(2, true)`, присвойте первому элементу `"x"`, оставьте второй null.
2. Запишите в ByteArray. Маркер 16, затем 5 (два встроенных элемента), 1 (fixed), 1 (пустой псевдоним), 6, 3, 120 (строка "x"), 1 (null).
3. Без псевдонима результат читается как Vector.<Object>. Зарегистрируйте `registerClassAlias("text", String)` на обеих сторонах для сохранения точного типа; поток содержит UTF-8 псевдоним.
4. Запишите `[fixed, fixed]` и проверьте, что восстановленный граф содержит две ссылки на один независимый фиксированный String Vector.

Правило имени типа согласовано с [AMF3 §3.15](https://rtmp.veriskope.com/pdf/amf3-file-format-spec.pdf) и [сериализатором AVMPlus](https://github.com/adobe/avmplus/blob/858d034a3bd3a54d9b70909386435cf4aec81d21/core/AvmSerializer.cpp#L707-L730). Тест использует авторские байты, а не чужой записанный SWF. Бинарные файлы в Git не помещаются. Вложенные векторы пока не поддерживаются кодеком AMF3.

[Реализация Vector](../../../src/avm2/vector_types.cpp) · [Псевдонимы в потоке](../../../src/avm2/vector_amf.cpp).
