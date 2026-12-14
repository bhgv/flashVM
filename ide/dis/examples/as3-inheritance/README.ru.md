# Нативное наследование AS3 и ресурсы SWC

[English](README.md) · [Сервис компилятора](../../../COMPILER-SERVICE.ru.md#проекты-as3)

[SceneBase](../../../../flashVM/tests/fixtures/avm2/project/inheritance/SceneBase.as3)
объявляет поля, виртуальный метод вычисления цены и кадровый метод.
[ScenePrices](../../../../flashVM/tests/fixtures/avm2/project/inheritance/ScenePrices.as3)
переопределяет вычисление цены и вызывает функцию пакета, связанную с Flex.
[InheritedDocument](../../../../flashVM/tests/fixtures/avm2/project/inheritance/InheritedDocument.as3)
использует эти члены и встроенный спрайт. В авторском плане есть те же ID,
что и в SWC. Проверка пикселей сверяет перенумерованные растровую заливку
и размещение спрайта.

Соберите [хост компилятора](../../../COMPILER-SERVICE.ru.md#сборка-и-проверка)
и [архивы с ценой и ресурсами](../../../../flashVM/tests/fixtures/avm2/README.ru.md#нативное-наследование-и-ресурсы-flex).
Соберите [StaticCell.swc](../../../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.ru.md#сборка-и-запуск)
командой `build-static-cell.sh КАТАЛОГ --swc`. Из корня репозитория передайте
путь к runtime, каталог исходников, три архива и новый каталог вывода.
В примере используются штатный каталог сборки и архивы в `out/test`.

```sh
python3 disVM/runtime/test_as3_inheritance.py build/workspace/disvm-runtime/disvm \
  flashVM/tests/fixtures/avm2/project out/test/StatefulLibrary.swc \
  out/test/Tile.swc out/test/StaticCell.swc out/test/inheritance
```

[main.b](main.b) открывает каждую точку входа у владельца рабочего
пространства и вызывает штатную сборку той же ревизии. Проверяются ошибки
отсутствующей, циклической и final-базы, неверного override и недоступного
метода таймлайна. Успех даёт оптимизированный, отладочный, размеченный,
скриптовый и парный фильмы. Python сверяет точные исходники и ID ресурсов.
`--no-jit` запускает поток сборки DisVM в интерпретаторе.

`Constructors.swf` проверяет передачу параметров Number. Документ передаёт
два числа в базу MovieClip, а Flex создаёт
[Score](../../../../flashVM/tests/fixtures/avm2/project/inheritance/Score.as3)
по имени класса из связанного домена. Flex вызывает методы `Number` и `void`
через [IScore](../../../../flashVM/tests/fixtures/avm2/project/inheritance/IScore.as3)
и его базовый интерфейс. Запись вызывает сеттер базы, а чтение — геттер
производного класса. У метода чтения базового интерфейса есть необязательные
параметры `Boolean` и `String`.
Передайте Python-проверке `--playback` с путём к собранному
`flashvm_tests_avm2_scalar_build`. Оба режима должны вывести `71` в обычном
и отладочном фильме. Flex запускает ленивый класс через `getDefinitionByName`.
Пример с ресурсами сверяет пиксели растра, глифа и двух фигур морфинга
с разными коэффициентами размещения. Он также проверяет тип SimpleButton,
свойство enabled и пиксель его исходного состояния.

[Тест воспроизведения](../../../../flashVM/tests/avm2_native_document.cpp)
с `--scene` проверяет три варианта класса документа. Они выводят `22`,
затем число кадров. Размеченный фильм также выводит `53` из кадрового метода.
[Тест отладчика](../../../../flashVM/tests/avm2_source_debug.cpp) принимает
`--inheritance`, отладочный фильм и индекс. Он останавливается в конструкторе
базы, затем внутри переопределённого метода и функции пакета.
`InheritedCells.swf` используется в [проверке по сокету и TCP](../../../../lib/styxrpc/tests/flashvm/avm2_cells.py).
Для повторной проверки используйте новый каталог вывода.
