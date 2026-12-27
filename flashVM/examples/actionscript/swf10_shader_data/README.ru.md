# Метаданные Shader без рендерера

[English](README.md) · [Каталог примеров](../../README.md) · [API](../../../doc/AVM2_SWF10_SHADER_DATA.ru.md)

Откройте [ShaderDataMovie.as](ShaderDataMovie.as). Ролик формирует
PBJ в памяти стандартными операциями AS3 ByteArray, без скачивания
или заранее собранного шейдера, SWF или растрового изображения.

1. `program()` записывает имя, версию и типизированные объявления PBJ.
2. `new Shader(bytes)` создаёт ShaderData через C-декодер.
3. Прочитайте `data.gain.value[0]`, `data.bounds.type` и `data.image.channels`.
4. Замените Array и input текстуры, затем попробуйте повреждённый byteCode.
   Предыдущие данные сохранятся.
5. Присвойте новые байты, затем верните старые данные.

Для регрессии из исходников в тестовой сборке FlashVM используйте
существующий ASC-раннер с закреплённой локальной копией Ruffle:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle /path/to/ruffle \
    --swf-version 10 flashVM/examples/actionscript/swf10_shader_data/ShaderDataMovie.as
```

[Ожидаемая трасса](ShaderDataMovie.trace.txt). Проверяются оба режима
исполнения. Пример не вычисляет пиксели и не вызывает ShaderJob.

Последние проверки отличают неполные записи NAME/версии и исторический однобайтовый NOP (EOFError #2030) от пустого или неизвестного входа (ArgumentError #2004). Отказ сохраняет прежний ShaderData.
