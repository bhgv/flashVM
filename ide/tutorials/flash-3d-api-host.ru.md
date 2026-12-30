# API 3D. Чтение пикселей из C

![Передний буфер 2 на 2 превращается в шестнадцать байтов по строкам](images/flash-3d-api-host.svg)

**Библиотека.** Подключите flashvm, заголовки [stage.h](../../flashVM/include/flashvm/stage.h) и [stage3d.h](../../flashVM/include/flashvm/stage3d.h). Вызывайте функции в потоке владельца VM вне исполнения ActionScript, продвижения ролика, импорта, обратных вызовов рисования и сборки мусора. Заимствованный контекст должен оставаться живым до завершения каждого вызова.

## Сигнатуры

```c
FVM_Result fvm_stage_prepare_render(FVM_Context *context);
FVM_Result fvm_stage3d_info(FVM_Context *context, unsigned int index,
                            FVM_GraphicsDeviceInfo *out);
FVM_Result fvm_stage3d_readback(FVM_Context *context, unsigned int index,
                                void *pixels, size_t capacity);
FVM_Result fvm_stage3d_lose(FVM_Context *context, unsigned int index);
```

Перед новым кадром [prepare](../../flashVM/doc/FVM_STAGE_PREPARE_RENDER.ru.md) может вызвать обработчики ролика и выполнить один запрос создания из очередей слоёв. Обрабатывайте возвращаемые ошибки. Последующие вызовы info и readback не входят в код ролика. Индекс слоя начинается с нуля и должен быть меньше [настроенного числа слоёв](../../flashVM/doc/FVM_STAGE3D_CONFIGURE.ru.md).

Перед запросом [info](../../flashVM/doc/FVM_STAGE3D_INFO.ru.md) заполните out.struct_size. До настройки размеры равны нулю. Проверьте их заново после замены контекста или изменения разрешения. Выходная структура и память пикселей принадлежат вызывающему коду. [Readback](../../flashVM/doc/FVM_STAGE3D_READBACK.ru.md) копирует ширина × высота × 4 байта, начиная с верхней строки, в формате RGBA8 с прямой альфой, без промежутков между строками. Ёмкость задаётся в байтах. Указатель не сохраняется. Читается последний показанный кадр отдельного слоя до наложения интерфейса. Порядок слоёв описан в [справке о композиции](../../flashVM/doc/FVM_STAGE3D_COMPOSITE.ru.md).

## Пример

После успешного prepare для [первого красного треугольника](flash-3d-agal.ru.md) эта проверка на C90 вернёт 1 при ожидаемом размере и цвете первого пикселя, иначе 0. Массив фиксированной длины используется только после проверки обоих размеров.

```c
#include <flashvm/stage.h>
#include <flashvm/stage3d.h>
int first_red(FVM_Context *context)
{
    FVM_GraphicsDeviceInfo info;
    unsigned char rgba[16];
    info.struct_size = sizeof(info);
    if (fvm_stage3d_info(context, 0U, &info) != FVM_OK ||
        info.width != 2 || info.height != 2)
        return 0;
    if (fvm_stage3d_readback(context, 0U, rgba, sizeof(rgba)) != FVM_OK)
        return 0;
    return rgba[0] == 255 && rgba[1] == 0 &&
           rgba[2] == 0 && rgba[3] == 255;
}
```

## Кто выполнял drawTriangles

Подключите [stage3d_renderer.h](../../flashVM/include/flashvm/stage3d_renderer.h). В потоке владельца до запроса из AS3 вызовите `fvm_stage3d_set_renderer(context, FVM_STAGE3D_AUTO)` и проверьте FVM_OK. AUTO уже действует по умолчанию. Для контрольного кадра можно выбрать FVM_STAGE3D_CPU. Для проверки GLES даже на программном драйвере используйте FVM_STAGE3D_ALLOW_SOFTWARE_GL. Запрос AS3 с SOFTWARE всегда выбирает CPU. Вызов настройки не меняет уже отправленные запросы.

После создания контекста и возврата управления хосту получите снимок слоя 0. Эта функция на C возвращает код запроса и выводит счётчики только при успехе.

```c
#include <flashvm/stage3d_renderer.h>
#include <stdio.h>
FVM_Result inspect_plane(FVM_Context *context)
{
    FVM_Stage3DRendererInfo info;
    FVM_Result result;
    info.struct_size = sizeof(info);
    result = fvm_stage3d_renderer_info(context, 0U, &info);
    if (result == FVM_OK)
    {
        printf("gles=%d hardware=%d renderer=%s status=%s\n",
            info.gles, info.hardware, info.renderer, info.status);
        printf("GLES=%lu CPU=%lu\n", info.gles_draws, info.cpu_draws);
    }
    return result;
}
```

Сравните два снимка одного поколения до и после рисования. Рост gles_draws при hardware=1 показывает аппаратное выполнение через GLES. При hardware=0 этот же счётчик показывает работу программного GLES. Рост cpu_draws означает рисование силами FlashVM на CPU. Поле renderer может содержать имя отклонённого программного драйвера. Причину выбора или последнего возврата на CPU ищите в status. После потери контекста запрос вернёт FVM_NOT_FOUND. Новый контекст начинает с нулевых счётчиков.

## Лодка и маяк в одном контексте

На Linux можно запустить [проверку двух моделей](../../flashVM/tests/avm2_stage3d_models.cpp) из полного дерева с каталогом IDE. Нужны компиляторы C и C++, CMake и Ninja. Команды выполняются из корня репозитория. Тест собирает SWF 13 в памяти без ASC и не открывает окно.

```sh
mkdir -p build-models
cd build-models
cmake -G Ninja ../flashVM -DFVM_DEFS_FILE="$PWD/../flashVM/cmake/profiles/minimal-jit.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_BUILD_EXAMPLES=OFF -DFVM_BUILD_TESTS=ON -DFVM_ENABLE_STAGE3D_GLES=ON
cmake --build . --target flashvm_stage3d_probe
./flashvm_stage3d_probe
cmake --build . --target flashvm_tests_avm2_stage3d_models
ctest -V -R '^flashvm_tests_avm2_stage3d_models'
```

Утилита [проверки драйвера](../../flashVM/doc/STAGE3D_GLES.ru.md) выводит backend, hardware, renderer и status. Для проверки машины с видеокартой запустите `./flashvm_stage3d_probe --require-gpu`. При отсутствии аппаратного драйвера код возврата равен 1. Вариант `./flashvm_stage3d_probe --allow-software-gl` допускает программный GLES.

Сравните обычный тест AUTO с вариантом `_software`, где сам ролик запрашивает CPU. В сборке с GLES вариант `_gles` разрешает и программный GL. Если подходящего GLES нет, этот вариант пропускается. После двух моделей и двух порядков обхода ожидайте `GLES=4 CPU=0` при работе GLES или `GLES=0 CPU=4` при работе CPU. Чтобы отличить аппаратный GLES от программного, найдите hardware в выводе того же запуска.

Хост читает boat.obj.txt и beacon.obj.txt из flashVM/tests/fixtures/stage3d-models, вычисляет проекцию и передаёт типизированные векторы. Код AVM2 загружает буферы и программы AGAL1, рисует и вызывает present. После сборки мусора повторяется каждая сцена с обратным порядком треугольников. На кадрах 96 × 96 должны совпасть все цвета при любом из двух порядков. Кроме того, тест сверяет запись глубины с покрытием и проверяет отдельные точки на парусе и башне.

## Результаты и восстановление

FVM_OK означает успех. FVM_NOT_FOUND означает, что у допустимого слоя нет живого контекста. FVM_INVALID_ARGUMENT указывает на недопустимый указатель, индекс, фазу вызова, размер или нехватку места. Для ненастроенного или потерянного устройства readback возвращает FVM_ERROR. Проверьте статус до обращения к байтам. См. [реализацию на стороне C](../../flashVM/src/capi/stage3d_c.cpp).

Необязательное [уведомление о потере](../../flashVM/doc/FVM_STAGE3D_LOSE.ru.md) закрывает одно устройство и ставит в очередь создание контекста. Позже вызовите prepare, чтобы ролик [восстановил ресурсы](flash-3d-recover.ru.md). Чтение слоя само по себе не запрашивает новое устройство.

[Назад](flash-3d-api-pipeline.ru.md) · [К урокам](flash-3d-start.ru.md) · [English](flash-3d-api-host.md)
