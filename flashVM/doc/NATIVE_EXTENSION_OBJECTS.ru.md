# Объекты расширений и независимые контексты

[English](NATIVE_EXTENSION_OBJECTS.md) · [Модули с состоянием](NATIVE_MODULE_STACK.ru.md) · [CAD](CAD_MODULE.ru.md) · [R55](AIR_COMPATIBILITY_ROADMAP.ru.md)

Нативное расширение — обычный Object с членами Function, а не набор разрозненных
глобальных обработчиков. Хост выбирает экземпляр и имя публикации. Ни CAD, ни
имена других модулей не вшиваются в интерпретатор, компилятор или JIT. У AVM2 один
общий импорт `flashvm.Extensions`, читающий явно созданное у владельца пространство
`Extensions`; AVM1 обращается к `Extensions` или к заданному хостом имени самого
объекта, например `CAD`. Пространство появляется при первой публикации. Импорт
скрипта сам по себе не загружает нативный код и не открывает файл ОС.

## Владение и использование

- [`fvm_native_module_object`](FVM_NATIVE_MODULE_OBJECT.ru.md) собирает приватный
  объект всех экспортов успешно открытого локального модуля V1/V2. Каждое отдельное
  открытие V2 владеет частным состоянием расширения. Обработчик получает настоящий
  [FVM_Context](../src/core/runtime.hpp#L382) вызывающего, закреплённый стек и непрозрачное состояние открытия.
  Объекты одного handle разделяют состояние. V1 использует userdata хоста;
  для независимых открытий передавайте разные userdata.
- [`fvm_native_extension_create`](FVM_NATIVE_EXTENSION_CREATE.ru.md) создаёт пустой
  обычный Object для встроенных callbacks или адаптера удалённой службы.
  Присоедините Function, созданные через [`fvm_native_lease_create`](../include/flashvm/native_lease.h#L38), как свойства.
  Хост/транспорт владеет состоянием контекста и отдельными токенами lease.
- [`fvm_native_extension_publish`](FVM_NATIVE_EXTENSION_PUBLISH.ru.md) явно
  публикует объект под именем с длиной в пространстве владельца. Отдельно от
  загрузки; разрешена осознанная замена.
- [`fvm_native_extension_unpublish`](FVM_NATIVE_EXTENSION_UNPUBLISH.ru.md) удаляет
  запись лишь при совпадении с ожидаемым объектом. Запоздалое закрытие старого
  модуля не удалит новый экземпляр. Это отдельная операция от отзыва lease.

Объект и сохранённые методы — управляемые ссылки ВМ. Закрепите их или поместите
в уже удерживаемый объект до очередной сборки; публикация удерживает объект.
Объект не владеет handle модуля. Хост локального модуля владеет handle до успешного
close. При закрытии атомарно отзываются все регистрации, включая сохранённые
отдельно методы, затем освобождается состояние. При уничтожении владельца
модули отсоединяются и освобождают состояние; хост всё равно закрывает каждый
отсоединённый handle. Встроенный или удалённый адаптер отзывает свои lease до
освобождения backend/сеанса. Не передавайте указатели между адресными
пространствами; используйте существующий транспорт DisVM.

## Пример: два сеанса CAD

Откройте одну библиотеку дважды, соберите два объекта, опубликуйте `CAD` и
`OtherCAD`. В AS3:

```actionscript
import flashvm.Extensions;
var CAD:Object = Extensions.CAD;
var OtherCAD:Object = Extensions.OtherCAD;
var a:String = CAD.box(10, 10, 10);
var b:String = OtherCAD.box(5, 5, 5);
var v:Number = CAD.volume(a);
```

`v` равно 1000 кубическим единицам модели. `OtherCAD.volume(a)` отвергается:
там отдельная таблица фигур. Те же имена доступны AVM1. В C используйте
[`fvm_object_call`](../include/flashvm/value.h#L184) с экземпляром и именем метода; можно явно установить `CAD`
в глобальную область AVM1. Закройте один модуль, затем удалите его имя — другой
экземпляр продолжит работу. Старый механизм регистрации глобальных функций
оставлен для совместимости; объектов он не требует.

Границы: объекты локальны владельцу; нового формата пакетов и гостевого
загрузчика нет. Это не песочница нативного кода. AIR `ExtensionContext` и
вызовы DisVM сохраняют свои контракты; общий слой подходит для публикации
прокси, но не реализует удалённое обнаружение/маршрутизацию и не превращает
FRE в локальный Lua-подобный ABI. Освобождение нативного состояния явное,
не зависит от достижимости объекта в GC. Пространство имён — обычный объект,
при его изменении гостем действуют обычные правила Object; хост может явно
заменять/удалять записи.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `fvm_native_extension_create` | function | [include/flashvm/native_module.h:207](../include/flashvm/native_module.h#L207) |
| `fvm_native_extension_publish` | function | [include/flashvm/native_module.h:221](../include/flashvm/native_module.h#L221) |
| `fvm_native_extension_unpublish` | function | [include/flashvm/native_module.h:231](../include/flashvm/native_module.h#L231) |
| `fvm_native_lease_create` | function | [include/flashvm/native_lease.h:38](../include/flashvm/native_lease.h#L38) |
| `fvm_native_module_object` | function | [include/flashvm/native_module.h:196](../include/flashvm/native_module.h#L196) |
| `fvm_object_call` | function | [include/flashvm/value.h:184](../include/flashvm/value.h#L184) |
<!-- source-links:end -->
