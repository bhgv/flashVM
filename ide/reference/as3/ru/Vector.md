# Vector

[English](../en/Vector.md)

Индексированная коллекция с точным типом элемента. Для FlashVM необходимы SWF 10 и каталог Player 10 или новее.

## Синтаксис

```actionscript
var names:Vector.<String> = new Vector.<String>(2);
names[0] = "hello";
var rows:Vector.<Vector.<String>> = new Vector.<Vector.<String>>();
rows.push(names);
```

Строковые элементы изначально null. Присваивание использует приведение String. В отличие от Array или Vector.<*>, вектор String сохраняет точную специализацию в поддержанных методах и рефлексии. Фиксированная длина не запрещает присваивать существующим элементам.

Для сохранения типа AMF3 записывает зарегистрированный псевдоним класса String; без регистрации String Vector читается как Vector.<Object>. Вложенный тип пока не сериализуется кодеком FlashVM.

[push](Vector.push.md) · [Описание API](../../../../flashVM/doc/AVM2_SWF10_CONTAINERS.ru.md) · [Исполняемый пример](../../../../flashVM/examples/actionscript/swf10_string_vectors/README.ru.md)
