# Нативные модули с состоянием (R55)

[Объекты расширений и независимые контексты](NATIVE_EXTENSION_OBJECTS.ru.md).

[Операции точной геометрии CAD](CAD_MODULE.ru.md).

[English](NATIVE_MODULE_STACK.md) · [C API](NATIVE_API.ru.md) · [План AIR](AIR_COMPATIBILITY_ROADMAP.ru.md)

Загрузчик доверенных локальных библиотек принимает неизменяемый символ данных
с C-связностью `flashvm_native_module_v2` наряду с прежним дескриптором V1.
Согласуются прежние ABI ядра и таблица [`FVM_NativeApiV3`](../include/flashvm/native_lease.h#L89). Модули V1 не нужно
изменять. Модуль экспортирует именованные функции стека и может определить
пару `open_state` и `close_state`. У каждого открытия своё состояние, не
глобальная переменная и не сериализованный адрес.

| Контракт | Назначение |
| --- | --- |
| [`FVM_NativeModuleDescriptorV2`](../include/flashvm/native_module.h#L107) | Точный размер, версия 2, ABI ядра, API 3, неизменяемый массив экспортов, парные хуки состояния |
| [`FVM_NativeModuleStackCall`](../include/flashvm/native_module.h#L88) | Контекст владельца, удерживаемый стек, заимствованная запись вызова |
| Позиции стека | Аргументы 1..n, возврат 0 или 1 значения (верх стека) либо отрицательный [FVM_Result](../include/flashvm/flashvm.h#L42) |
| `call->api` | Согласованная существующая таблица C |
| `call->state` | Состояние данного открытия |
| `call->userdata` | Заимствованные данные хоста |

Хост открывает разрешённый абсолютный путь к локальной библиотеке, читает
экспорты, регистрирует по индексам через существующий механизм lease и закрывает
модуль. При закрытии сначала отзываются регистрации, затем освобождается
состояние и выгружается библиотека. Уничтожение владельца отсоединяет handle,
отзывает функции и один раз освобождает состояние. Хост закрывает отсоединённый
handle. Хуки состояния не должны входить в API ВМ. При ошибке конструктор сам
освобождает частичные ресурсы. Исключения и longjmp не пересекают C ABI.
Аргументы и результат удерживаются во время вызова. Библиотека должна быть
доверенной: ОС может запустить инициализацию до проверки дескриптора.

Это локальный Lua-подобный стек, а не замена вызовов DisVM или адаптера ANE/FRE.
Удалённые контексты требуют транспорта с явной сериализацией и непрозрачными
идентификаторами. Проверки охватывают V1, V2, вызовы хоста и AVM2, неверные
результаты, отзыв регистрации и отсоединение владельца.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_NativeApiV3` | struct | [include/flashvm/native_lease.h:89](../include/flashvm/native_lease.h#L89) |
| `FVM_NativeModuleDescriptorV2` | struct | [include/flashvm/native_module.h:107](../include/flashvm/native_module.h#L107) |
| `FVM_NativeModuleStackCall` | callback typedef | [include/flashvm/native_module.h:88](../include/flashvm/native_module.h#L88) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
