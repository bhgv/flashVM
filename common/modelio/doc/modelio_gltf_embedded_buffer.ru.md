# modelio_gltf_embedded_buffer

[English](modelio_gltf_embedded_buffer.md) · [ModelIO](../README.ru.md) · [Упаковка GLB](modelio_glb_encode.ru.md)

Поиск единственного встроенного буфера в JSON-документе glTF. [Просмотрщик 3D](../../../ide/tutorials/viewer-3d.ru.md) передаёт результат тем же декодерам сеток и анимаций, что и бинарную модель. Функция не обращается к внешним ресурсам.

## Синтаксис

Подключите [modelio/gltf_embedded.h](../include/modelio/gltf_embedded.h) и библиотеку modelio. Доступно с FlashVM 0.3120.

~~~c
modelio_glb_status modelio_gltf_embedded_buffer(
    const void *json, size_t size, modelio_gltf_embedded_info *out);
~~~

Передайте неизменяемый объект JSON в UTF-8 и его точную длину в байтах без завершающего нуля. Для out предоставьте отдельную доступную для записи структуру. Смещения отсчитываются от начала входа. Сканер не выделяет память, не удерживает указатели и не вызывает обработчики. Допускаются параллельные вызовы над неизменными данными. Время линейно по size, вложенность JSON ограничена 128 уровнями.

## Результат и пример

~~~c
modelio_gltf_embedded_info info;
modelio_glb_status status = modelio_gltf_embedded_buffer(json, size, &info);
if (status == MODELIO_GLB_OK) {
    const char *base64 = (const char *)json + info.offset;
    size_t encoded = info.length;
    /* Использовать весь диапазон, включая заполнение Base64. */
}
~~~

При успехе соедините байты до first с хвостом начиная с after. Получится JSON без URI буфера. Декодируйте из Base64 участок длиной length байт со смещения offset, сверьте размер результата с byte_length и передайте обе части в [modelio_glb_encode](modelio_glb_encode.ru.md). [Адаптер просмотрщика](../../../flashVM/src/capi/model_preview_gltf.inc) учитывает место под оба временных буфера и контейнер одновременно. Проверки Base64 и схемы glTF выполняются после сканирования.

При отказе out не меняется. MODELIO_GLB_ARGUMENT означает отсутствие указателя, MODELIO_GLB_MALFORMED — неверный JSON, MODELIO_GLB_LIMIT — превышение вложенности. MODELIO_GLB_UNSUPPORTED охватывает отсутствие или дублирование buffers, несколько буферов, отсутствие или повтор uri либо byteLength, неположительный или непредставимый размер, экранированные ключи корня или буфера и неподдерживаемые URI. Допустимы точные префиксы data:application/octet-stream;base64, и data:application/gltf-buffer;base64, с неэкранированными данными. См. [проверки](../tests/glb_test.c).
