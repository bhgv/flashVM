# R55 · Локальные проверки связи для G8

[English](G8_LOCAL_BRIDGE.md) · [План](AIR_COMPATIBILITY_ROADMAP.ru.md) · [Ограничения](SWF_HOST_LIMITS.ru.md) · [StyxRPC](../../lib/styxrpc/README.ru.md)

Группа проверяет взаимодействие настоящих процессов FlashVM и DisVM на одном компьютере. Тесты компилируют исходники Limbo и используют пару сокетов либо локальный TCP. Соберите [учебный пример с кнопкой AS3](../examples/embedding/lease_button/README.ru.md) с нативным компилятором и разделяемой библиотекой. Нужны совместимая [сборка DisVM](../../disVM/README.ru.md) с терминальным SDK и локальная установка [Styx](../../lib/styx/README.ru.md) и [Unibus](../../lib/libunibus/README.ru.md) в build/sdk. Запускайте из корня проекта, подставив свои пути к сборкам. Без STYXRPC_DISVM_LIMBO используется bootstrap/limbo-bootstrap из каталога сборки DisVM.

~~~sh
root=$(pwd)
mkdir -p build/styx-bridge
(
  cd build/styx-bridge &&
  cmake -DCMAKE_PREFIX_PATH="$root/build/sdk" \
    -DBUILD_TESTING=ON -DSTYXRPC_EXAMPLES=ON -DSTYXRPC_HOSTED=ON \
    -DSTYXRPC_DISVM_SOURCE="$root/disVM" \
    -DSTYXRPC_DISVM_BUILD="$root/build/disvm" \
    -DSTYXRPC_DISVM_LIMBO="$root/build/disvm/own-limbo/limbo_dis" \
    -DSTYXRPC_FLASHVM_TEST_HOST="$root/build/lesson/flashvm_tests_styxrpc_host" \
    "$root/lib/styxrpc" &&
  cmake --build . --target styxrpc-device &&
  ctest -N -L flashvm-g8-local &&
  ctest --output-on-failure -L flashvm-g8-local
)
~~~

Перед приёмкой проверьте список. Пустая выборка CTest не считается успешным прогоном.

| Группа | Число проверок | Что проверяется |
| --- | ---: | --- |
| FlashVM вызывает DisVM | 40 | Десять профилей, включая прямые вызовы, каналы, графы PID и загрузку модулей |
| DisVM вызывает FlashVM | 44 | Одиннадцать профилей, включая обратные вызовы, управление SWF и вложенные фильмы через VFS |
| Запуск процессов | 4 | Два транспорта и оба режима исполнения DisVM |
| Устройство VFS | 2 | Локальная пара сокетов и TCP |

В 84 проверках вызовов совмещены два транспорта и оба режима DisVM. Учебный пример модулей дополнительно проверяет фактические входы в интерпретатор и JIT FlashVM, в том числе [вызовы из SWF 9 и AIR SWF 51](../tests/styxrpc/module-lease.cpp). В [тесте брокера](../tests/styxrpc/module-remote.inc) сначала доступны три цели. После одиночного отзыва и двух выгрузок остаются две, одна и ноль. [Драйвер](../../lib/styxrpc/tests/flashvm/run.py) сверяет коды возврата процессов и сообщения о выполнении. Регистрация тестов находится в [DisvmTests.cmake](../../lib/styxrpc/cmake/DisvmTests.cmake).

## Диагностика

Команда `ctest -V -R '^styxrpc-channel-flash-to-dis-'` показывает результат отмены операций с очередью. Отмена до отправки операции и отмена с неизвестным результатом различаются. Операцию с неизвестным результатом автоматически повторять нельзя. [Проверка канала](../tests/styxrpc/channel.c) сначала требует немедленной отмены, затем проверяет ожидающую операцию. Лишь подтверждённая отмена до отправки позволяет начать новый тест с большим временем подготовки (100, 300, 900 мс). Три ранние отмены означают отказ теста. Исходная регистрация канала должна вернуть ожидаемое значение. Отказы по времени записывайте отдельно от успешного прогона.

Для [объекта FRE](FVM_FRE_CONTEXT_OBJECT.ru.md) и [регистрации ANE](FVM_FRE_EXTENSION_OPEN_ANE.ru.md) есть отдельные тесты среды исполнения. Группа не подтверждает работу на двух машинах, доверенный сетевой сеанс, физические устройства и весь объём G8.
