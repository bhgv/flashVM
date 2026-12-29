# Texture / CubeTexture.uploadCompressedTextureFromByteArray

[English](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md)

```actionscript
texture.uploadCompressedTextureFromByteArray(data:ByteArray,
    byteArrayOffset:uint, async:Boolean = false):void
```

SWF13/FP11.0: вызов в потоке владельца. Текстура создана с Context3DTextureFormat.COMPRESSED или (с SWF17/FP11.4) [COMPRESSED_ALPHA](AVM2_CONTEXT3D_TEXTURE_FORMAT.ru.md), optimizeForRenderToTexture=false. data — живой ByteArray, byteArrayOffset — абсолютное смещение старого raw ATF 3 (полный DXT1, ETC1 либо PVRTC1) в доступном диапазоне, либо raw ATF 5 (полный DXT5, двойной ETC1 или PVRTC1 RGBA) для COMPRESSED_ALPHA. Формат обязан совпадать, а вызывающий профиль должен допускать альфу. position и endian не меняются. Размеры, грани и число уровней проверяются; короткая цепочка сохраняет mip-хвост цели. Вход, декодирование и полная временная копия учитываются в бюджете до допуска.

- async=false (по умолчанию): декодировать и опубликовать до возврата, без события готовности.
- async=true: скопировать только допущенный префикс ATF, затем вернуться без ожидания decode. Нативный worker владеет только байтами и RGBA, не ByteArray, управляемой текстурой или устройством. Владелец удерживает Texture/CubeTexture управляемой ссылкой Context3D до завершения или отмены. Прежние пиксели видны до атомарной публикации. Подписаться на Event.TEXTURE_READY ("textureReady") текстуры до отправки; невсплывающий Event после успешной публикации владельцем.
- Ошибка структуры/типа/диапазона возникает синхронно даже при async=true. Поздний отказ декодера/провайдера сохраняет прежние пиксели и вызывает невсплывающий ErrorEvent.ERROR ("error") вместо textureReady. Это базовый договор FlashVM, а не утверждение о точном поведении Adobe.
- Не более одной незавершённой сжатой загрузки на текстуру, включая готовый непрочитанный результат; повторный sync/async для того же токена вызывает ArgumentError. До 32 запросов на Context3D; суммарный резерв точного префикса входа и RGBA ограничен min(лимит ByteArray, 256 МиБ). Отдельный scratch публикации ограничен учтённым размером цели/лимитом ByteArray. При исчерпании — OUT_OF_MEMORY через VM, без оставшейся ссылки очереди.
- Встраивающий хост обслуживает [границы render](FVM_STAGE_PREPARE_RENDER.ru.md) при запросах обновления. Не более одного результата на живую плоскость за границу, FIFO для каждого устройства. Worker не вызывает и не будит VM; ожидающая работа повторяет запрос обновления. Dispose текстуры отменяет её задание; потеря/удаление контекста и перезагрузка отменяют все задания без уведомлений (уничтожение нативной очереди может ждать один активный decode). Callback может безопасно удалить или пересоздать контекст.

TypeError — неверный источник; RangeError — смещение вне диапазона; ArgumentError — неверный формат/структура, несовместимая текстура либо ожидающий upload; Error — удалённая текстура/контекст. Исчерпание бюджета может остановить VM. [Постепенная загрузка mip](AVM2_STAGE3D_STREAMING.ru.md) учитывает опубликованные уровни. Нет разреженной гостевой загрузки, JPEG XR/LZMA или GPU-сжатия/передачи. [ATF v2 для SWF21+](AVM2_STAGE3D_ATF_V2.ru.md) подключён в 0.2773: raw 2D, оба формата, с эффективным FP11.8. [ATF v3](SWF29_SUBSET.ru.md#targets) требует FP18/SWF29. Версионные кубы и вызовы ниже соответствующего порога отвергаются до очереди.

Пример:

```actionscript
texture.addEventListener(Event.TEXTURE_READY, function(event:Event):void {
    trace("texture published");
});
texture.addEventListener(ErrorEvent.ERROR, function(event:ErrorEvent):void {
    trace(event.text);
});
texture.uploadCompressedTextureFromByteArray(data, offset, true);
```

[Синхронный C API](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF.ru.md) · [Нативная очередь](FVM_GRAPHICS_ATF_QUEUE_CREATE.ru.md) · [Stage3D](AVM2_STAGE3D_TEXTURES.ru.md) · [Пример AS3](../examples/actionscript/swf13_stage3d_atf/README.ru.md) · [Самодостаточная регрессия SWF13 владельца/GC/событий](../tests/avm2_stage3d_atf_async.cpp). · [ABC-тест альфы SWF17](../tests/avm2_stage3d_atf_alpha.cpp).
