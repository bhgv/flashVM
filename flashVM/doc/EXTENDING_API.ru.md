# API нативных C-расширений

[English](EXTENDING_API.md) · [Роадмап R55](AIR_COMPATIBILITY_ROADMAP.ru.md) · [Примеры C89](../examples/extending/README.md)

## Архитектура

FlashVM предоставляет локальные контексту C callback, а не вторую VM или
ещё одну распределённую среду. Хост может регистрировать именованные функции,
конструкторы, методы, аксессоры и нативные Function-объекты. Установленная
стандартная библиотека использует эти механизмы в сцене, рисовании,
MovieClip, мультимедиа и событиях. Интерпретатор AVM1 и JIT вызывают те же
зарегистрированные callback. Привязка AVM2 явная: не каждое расширение
AVM1 автоматически является trait AS3.

Нативная часть может линковать C API напрямую или использовать
[версионированную локальную таблицу функций](NATIVE_API.ru.md).
[Lua-подобный стек](LUA_STYLE_API.ru.md) — другой договор callback,
не бинарный ABI Lua. [Мост живых вызовов DisVM](STYX_RPC_LIVE_DIS.ru.md)
работает через прежний протокол и удерживаемые службы соответствующих
контекстов, а не через локальные указатели callback.

## Callback и регистрация

[`FVM_NativeFunction`](../include/flashvm/value.h#L41) в [value.h](../include/flashvm/value.h) получает:

- `context`: локальный контекст-владелец; недоступен после уничтожения.
- `self`: связанный получатель, global для обычного именованного вызова
  хостом и исходный получатель для метода объекта.
- `argc`, `argv`: число и заимствованные аргументы; NULL допустим при нуле.
  Не сохраняйте указатель на массив.
- `result`: записываемая ячейка; инициализируйте допустимым значением.
  Возвращённые объекты того же контекста. Строковый нативный результат
  нормализуется в память контекста при успешном возврате.
- `userdata`: непрозрачный указатель хоста; произвольная память не
  сканируется GC.

Возвращайте [FVM_OK](../include/flashvm/flashvm.h#L44) или документированный [FVM_Result](../include/flashvm/flashvm.h#L42), проверяйте типы и число
до чтения. Обычный вход callback защищён от повторного входа GC; не
передавайте исключения C++ или longjmp через границу C. Вызывайте только
из потока-владельца контекста по договору вызывающей функции.

Используйте [fvm_register_function](../include/flashvm/value.h#L153) или [fvm_register_function_rooted](../include/flashvm/value.h#L160) для
именованных callback и [fvm_call](../include/flashvm/value.h#L204) для вызова хостом. Варианты с длиной
имени сохраняют встроенный NUL по существующему договору имён.
Rooted-регистрация трассирует дополнительный захват в том же контексте.
Замена имени снимает старый корень регистрации, но ранее сохранённые
Function-объекты и активный вызов могут удержать прежнюю запись. Общего
unregister и безопасной выгрузки нативного модуля пока нет: userdata и
код действительны, пока существует какая-либо вызываемая ссылка.

## Объекты и GC

[fvm_object_create](../include/flashvm/value.h#L84), [fvm_object_set](../include/flashvm/value.h#L106), [fvm_object_get](../include/flashvm/value.h#L102), [fvm_set_global](../include/flashvm/value.h#L129) и
[fvm_get_global](../include/flashvm/value.h#L125) работают в контексте-владельце. Для возврата объекта
инициализируйте результат [fvm_value_undefined](../include/flashvm/value.h#L46), выберите [FVM_VALUE_OBJECT](../include/flashvm/value.h#L21)
и присвойте объект этого же контекста. Заимствованный C-указатель не
является корнем GC. Pin/unpin и временные LIFO-области корней удерживают
значения во время собирающих вызовов; см. [корни GC](GC_NATIVE_ROOTS.ru.md)
и [тест захватов callback](../tests/gc_callback_captures.c).
Строки могут храниться в арене (по умолчанию) или трассироваться;
внешняя заимствованная строка принадлежит вызывающему до окончания вызова.

[fvm_register_constructor_rooted](../include/flashvm/value.h#L213), [fvm_object_define_method_rooted](../include/flashvm/value.h#L171),
[fvm_object_define_accessor_rooted](../include/flashvm/value.h#L243) и [fvm_function_create_native](../include/flashvm/function.h#L57)
реализуют конструктор, методы, аксессоры и отдельные Function-объекты.
См. [прототипы](../examples/extending/prototypes/README.md),
[вызываемые объекты](../examples/extending/callable_objects/README.md)
и [тест методов](../tests/native_prototype_methods.c).

## Что остаётся R55

Общий загрузчик нативных C-модулей, проверка ABI/архитектуры библиотеки,
поколения модулей и безопасная выгрузка, ANE/FRE и удалённые контексты
не реализованы самой регистрацией или таблицей. Нативный код внутри
процесса доверенный, не sandbox. Авторский сотовый формат открыт.
Проверять вызовы DisVM в обе стороны через существующие StyxRPC/UniBus;
не передавать удалённому процессу локальные указатели.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_call` | function | [include/flashvm/value.h:204](../include/flashvm/value.h#L204) |
| `fvm_function_create_native` | function | [include/flashvm/function.h:57](../include/flashvm/function.h#L57) |
| `fvm_get_global` | function | [include/flashvm/value.h:125](../include/flashvm/value.h#L125) |
| `FVM_NativeFunction` | callback typedef | [include/flashvm/value.h:41](../include/flashvm/value.h#L41) |
| `fvm_object_create` | function | [include/flashvm/value.h:84](../include/flashvm/value.h#L84) |
| `fvm_object_define_accessor_rooted` | function | [include/flashvm/value.h:243](../include/flashvm/value.h#L243) |
| `fvm_object_define_method_rooted` | function | [include/flashvm/value.h:171](../include/flashvm/value.h#L171) |
| `fvm_object_get` | function | [include/flashvm/value.h:102](../include/flashvm/value.h#L102) |
| `fvm_object_set` | function | [include/flashvm/value.h:106](../include/flashvm/value.h#L106) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_register_constructor_rooted` | function | [include/flashvm/value.h:213](../include/flashvm/value.h#L213) |
| `fvm_register_function` | function | [include/flashvm/value.h:153](../include/flashvm/value.h#L153) |
| `fvm_register_function_rooted` | function | [include/flashvm/value.h:160](../include/flashvm/value.h#L160) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_set_global` | function | [include/flashvm/value.h:129](../include/flashvm/value.h#L129) |
| `FVM_VALUE_OBJECT` | enum constant | [include/flashvm/value.h:21](../include/flashvm/value.h#L21) |
| `fvm_value_undefined` | function | [include/flashvm/value.h:46](../include/flashvm/value.h#L46) |
<!-- source-links:end -->
