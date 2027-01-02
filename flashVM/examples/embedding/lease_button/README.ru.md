# Туториал: одна кнопка AS3, два сменных нативных обработчика

[English](README.md) · [Нативный ABI](../../../doc/NATIVE_API.ru.md) · [Вызовы DisVM](../../../doc/STYX_RPC_LIVE_DIS.ru.md)

## 1. Что это и зачем

Интерфейс создаётся один раз. Хост выбирает локальную C-библиотеку, когда
нужен прямой вызов, или модуль DisVM, когда операция должна выполняться
в другом процессе. Кнопка получает обычный объект Function языка AS3,
а не имя библиотеки, путь к модулю или сетевой адрес. Например, одна
кнопка «Сохранить» может вызывать локальный обработчик или удалённый сервис
на базе DisVM/VFS. Передача функции не даёт фильму права загружать
произвольный нативный код.

В этом примере вместо ввода-вывода используется простая арифметика.
Обоим реализациям передаётся 41; результаты различаются, чтобы видеть замену.

| Реализация | Операция | Результат |
| --- | --- | --- |
| Локальная библиотека C | plus100(41) | 141 |
| DisVM, Limbo | next(41) | 42 |
| Отключена | Нет вызова обработчика | Предыдущий результат |

## 2. Напишем интерфейс

Откройте [LeaseButtonMovie.as](LeaseButtonMovie.as). Это настоящий исходник
класса документа SWF. Он рисует прямоугольник Sprite и подписывается на
событие клика. Главное в нём:

```as3
private var handler:Function;
private var last:int;

public function setHandler(action:Function):void {
    this.handler = action;
}
public function press():int {
    var invokeHandler:Function = this.handler;
    if (invokeHandler != null) {
        this.last = int(invokeHandler(41));
    }
    return this.last;
}
```

Полный класс красит кнопку серым без обработчика, синим после его передачи
и зелёным после успешного вызова. Событие click вызывает тот же press.
Через ExternalInterface.addCallback он регистрирует три входа — setHandler,
press и lastResult. Хост разрешает только эти три имени. Это внутрипроцессный
мост FlashVM, а не пересылка указателя Function в браузер или по сети.

## 3. Реализуем локальный обработчик на C

[Исходник модуля](module.c) объявляет экспорт plus100 и публичный
дескриптор flashvm_native_module_v1. Callback проверяет, что ему передано
ровно одно число. Через согласованную таблицу v3 ABI он возвращает число
плюс 100. DSO не линкуется с библиотекой FlashVM.

Сначала хост открывает доверенную библиотеку по абсолютному пути вызовом
[fvm_native_module_open](../../../include/flashvm/native_module.h#L136).
Затем [fvm_native_module_function](../../../doc/FVM_NATIVE_MODULE_FUNCTION.ru.md)
получает её экспорт с индексом 0 как приватную функцию, не создавая
глобального имени AS. В упрощённом отрывке библиотека уже открыта в ctx;
в настоящем коде обязательно проверяйте результат каждой операции.

```c
FVM_Object *local = NULL;
FVM_Value argument, result;
fvm_native_module_function(module, 0, NULL, &local);
fvm_gc_pin(ctx, local);
fvm_value_undefined(&argument);
argument.type = FVM_VALUE_OBJECT;
argument.object = local;
fvm_avm1_external_invoke(ctx, "setHandler", 1, &argument, &result);
```

Полный код хоста с проверками — [lesson.c](lesson.c). Поле живого фильма
удерживает переданную функцию. Хост дополнительно закрепляет свою копию
(корень GC), чтобы сохранить ссылку даже после замены обработчика в UI.

## 4. Переключимся на обработчик из DisVM

[Собственный учебный модуль LeaseButtonProvider.b](LeaseButtonProvider.b)
принадлежит этому примеру, а не общей тестовой фикстуре. Объявление модуля
задаёт контракт одного экспорта next: fn(n: int): int. Функция не знает
ничего о UI или FlashVM; она возвращает целое либо поднимает исключение
Limbo для нуля. Модуль не имеет init и является библиотекой Dis, а не
самостоятельной командой.

```limbo
next(n: int): int
{
    if (n == 0) {
        raise "zero rejected by Dis";
    }
    return n + 1;
}
```


Драйвер компилирует LeaseButtonProvider.b в button-provider.dis в
временном каталоге и публикует только next через
`--export button-provider.dis button-provider.dis next` штатного
[библиотечного провайдера DisVM](../../../../disVM/runtime/TERMINAL-LAUNCH-CLI.ru.md).
Хост проверяет декларацию по пути mounted/button-provider.dis; обычная
фикстура limbo.dis используется отдельно остальными проверками.
Исходник можно открыть из **Help → Tutorials → Внешние функции →
Одна кнопка AS3: C и DisVM**. Сборка и запуск парного примера выполняются
командами ниже, а не обычным Run Movie.

У хоста уже есть разрешённая им Styx-сессия и описание модуля. Туториал
не настраивает сетевую аутентификацию.
[fvm_styxrpc_module_load](../../../include/flashvm/styxrpc_module.h#L79)
создаёт проверенный прокси модуля этой сессии.
[fvm_styxrpc_module_lease](../../../doc/FVM_STYXRPC_MODULE_LEASE.ru.md)
даёт Function и отдельный токен для её отзыва. Для живого прокси в ctx:

```c
FVM_Object *remote = NULL;
FVM_NativeLease lease = 0;
fvm_styxrpc_module_lease(ctx, proxy.object, "next", &remote, &lease);
fvm_gc_pin(ctx, remote);
argument.object = remote;
fvm_avm1_external_invoke(ctx, "setHandler", 1, &argument, &result);
```

SWF не изменился. Тот же экземпляр кнопки теперь вызывает next.
Function находится в ctx, но её реализация посылает типизированный запрос
через существующую StyxRPC-сессию. Указатель контекста или функции по сети
не передаётся. Локальный C-вызов непосредственный; удалённый вызов
синхронный, с установленным deadline сессии, и может ждать ответа.
Для долгих операций используйте worker с каналами или асинхронную операцию
хоста, не блокируйте UI неопределённо долгим вызовом.

## 5. Отключим и освободим ресурсы

Делайте это в потоке-владельце контекста, вне сборки мусора и уничтожения
контекста. Перед выгрузкой провайдера переключите UI на другой Function
или передайте [FVM_VALUE_NULL](../../../include/flashvm/value.h#L17) в setHandler.
[fvm_native_module_close](../../../include/flashvm/native_module.h#L196)
закрывает локальный модуль.
[fvm_styxrpc_module_unload](../../../doc/FVM_STYXRPC_MODULE_UNLOAD.ru.md)
закрывает прокси и отзывает все его привязки. Для одной удалённой функции
можно использовать [fvm_native_lease_revoke](../../../include/flashvm/native_lease.h#L48).

Сохранённая, ещё закреплённая функция теперь не вызывается. Тест делает
попытку через [fvm_function_invoke](../../../include/flashvm/function.h#L79) и проверяет [FVM_NOT_FOUND](../../../include/flashvm/flashvm.h#L49): не будет
перехода в выгруженный C-код или нового RPC-запроса. Это контракт C ABI
хоста, а не гарантия конкретного AS3-исключения. Отключение кнопки до
выгрузки — нормальное поведение интерфейса. Снимите закрепление копий
хоста и прокси, уничтожьте контекст и закройте заимствованную сессию
только после завершения всех пользователей. Сам доверенный C-модуль
не является изолированным песочницей.

## 6. Соберём и запустим

Проверено на Linux x64; CMake 3.10, компиляторы C/C++, Python 3 и
исходники репозитория. Начинаем из корневого каталога репозитория.

```sh
ROOT="$PWD"
mkdir -p build/native-as3 build/lesson
(cd build/native-as3 && cmake -DCMAKE_BUILD_TYPE=Release "$ROOT/tools/native-as3" &&
 cmake --build . --target native-as3-movie)
(cd build/lesson && cmake -DFVM_BUILD_TESTS=ON -DFVM_ENABLE_STYXRPC=ON \
 -DFVM_NATIVE_AS3_COMPILER="$ROOT/build/native-as3/native-as3-movie" \
 -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_ENABLE_RENDER=OFF \
 -DFVM_BUILD_MODELIO=OFF -DFVM_BUILD_STEPCODE=OFF -DFVM_BUILD_EXAMPLES=OFF "$ROOT/flashVM" &&
 cmake --build . --target flashvm_lease_button_demo &&
 ctest -R '^flashvm_lease_button_demo$' -V)
```

AS3 компилируется в LeaseButtonMovie.swf, C — в разделяемую библиотеку;
оба результата в каталоге сборки. Тест сквозным путём посылает реальные
события указателя move/down/up в точку (25,30) внутри прямоугольника без
окна и без GTK/Qt. Он выводит 141, отзывает старую локальную функцию,
снова выводит 141 после клика отключённой кнопки. Проверяется интерпретатор
и, где доступен, нативный JIT с проверкой реальных счётчиков исполнения.

Для обеих реализаций соберите существующий нативный SDK и runtime DisVM
(с обычными системными предпосылками сборки SDK на вашей платформе).

```sh
mkdir -p build/native-sdk build/disvm
(cd build/native-sdk && cmake -DINFERNO_HOST_SUPPORT="$ROOT/tools/limbo-bootstrap" \
 -DINFERNO_VFS_SUPPORT="$ROOT" "$ROOT/disVM/native" &&
 cmake --build . --target terminal-ordered-files)
(cd build/disvm && cmake -DDVM_RUNTIME_TESTS=OFF \
 -DDVM_TERMINAL_LAUNCH_SDK="$ROOT/build/native-sdk" "$ROOT/disVM/runtime" &&
 cmake --build . --target disvm && cmake --build . --target limbo-bootstrap)
cmake --build build/lesson --target flashvm_tests_styxrpc_host

python3 lib/styxrpc/tests/flashvm/run.py \
 --runtime "$ROOT/build/disvm/disvm" \
 --limbo "$ROOT/build/disvm/bootstrap/limbo-bootstrap" \
 --source "$ROOT/disVM" \
 --flash-host "$ROOT/build/lesson/flashvm_tests_styxrpc_host" \
 --direction flash-to-dis --module-load
```

Повторите последнюю команду с --tcp для TCP loopback и с --jit для
нативного JIT внешнего парного сценария. Сам общий урок проверяет оба
режима исполнения. Ищите вывод:

```text
button result = 141
Dis provider rejected zero
saved local handler revoked
button result = 42
saved remote handler revoked
button result = 42
lease button mode=1 PASS
```

Для изменённой копии, сохранённой из редактора Limbo, добавьте
`--button-provider /absolute/path/LeaseButtonProvider.b`. По умолчанию
берётся исходник из репозитория; проверка ожидает прежний контракт next и 42
на входе 41. Вместо временного limbo-bootstrap параметру --limbo можно
передать собственный компилятор Limbo из сборки DisVM
(own-limbo/limbo_dis); этот путь также проверен.

Mode 2 — нативный JIT. Также выводятся другие сообщения интеграционного
теста. Программа без окна — пример хоста, а не самостоятельный SWF,
самостоятельно получающий нативные модули. Графический frontend может
использовать эти же публичные вызовы хоста, своё окно и доставку событий.
Туториал не заменяет проверки на двух физических машинах, Android,
Windows или ANE/FRE.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_external_invoke` | function | [include/flashvm/avm1_external.h:44](../../../include/flashvm/avm1_external.h#L44) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../../../include/flashvm/function.h#L79) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../../../include/flashvm/gc.h#L60) |
| `fvm_native_lease_revoke` | function | [include/flashvm/native_lease.h:48](../../../include/flashvm/native_lease.h#L48) |
| `fvm_native_module_close` | function | [include/flashvm/native_module.h:196](../../../include/flashvm/native_module.h#L196) |
| `fvm_native_module_function` | function | [include/flashvm/native_module.h:175](../../../include/flashvm/native_module.h#L175) |
| `fvm_native_module_open` | function | [include/flashvm/native_module.h:136](../../../include/flashvm/native_module.h#L136) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../../../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../../../src/core/runtime.hpp#L235) |
| `fvm_styxrpc_module_lease` | function | [include/flashvm/styxrpc_module.h:90](../../../include/flashvm/styxrpc_module.h#L90) |
| `fvm_styxrpc_module_load` | function | [include/flashvm/styxrpc_module.h:79](../../../include/flashvm/styxrpc_module.h#L79) |
| `fvm_styxrpc_module_unload` | function | [include/flashvm/styxrpc_module.h:100](../../../include/flashvm/styxrpc_module.h#L100) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../../../include/flashvm/value.h#L26) |
| `FVM_VALUE_NULL` | enum constant | [include/flashvm/value.h:17](../../../include/flashvm/value.h#L17) |
| `FVM_VALUE_OBJECT` | enum constant | [include/flashvm/value.h:21](../../../include/flashvm/value.h#L21) |
| `fvm_value_undefined` | function | [include/flashvm/value.h:46](../../../include/flashvm/value.h#L46) |
<!-- source-links:end -->
