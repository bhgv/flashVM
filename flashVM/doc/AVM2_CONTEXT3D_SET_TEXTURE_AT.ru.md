# Context3D.setTextureAt

[English](AVM2_CONTEXT3D_SET_TEXTURE_AT.md) · [TextureBase](AVM2_STAGE3D_TEXTURES.ru.md) · [AGAL tex](GRAPHICS_TEX_PROGRAM.ru.md)

```actionscript
import flash.display3D.textures.TextureBase;
// Метод Context3D:
setTextureAt(sampler:int, texture:TextureBase):void
```

Для SWF13 / FP11 и более поздних поддержанных профилей. `sampler` — 0..7,
выбирает fs0..fs7; `texture` — живая Texture или CubeTexture этого Context3D
либо null для отвязки. Результата нет. Обёртка проверяет/приводит аргументы,
затем вызывает [нативную привязку](FVM_GRAPHICS_TEXTURE_BIND.ru.md)
и меняет сильный GC-слот только при успехе. Выбранная текстура переживает
сборку мусора; явный dispose снимает все её привязки. Ни замена, ни отвязка
не удаляют хранилище. Dispose контекста снимает все слоты.

RangeError — слот вне диапазона. TypeError — неверный тип. ArgumentError —
чужая или удалённая текстура. Error — контекст недоступен. При отказе прежний
слот неизменен. Синхронный вызов потока владельца, без загрузки пикселей и
GPU-отрисовки. Текущая tex поддерживает 2D и cube на базовом уровне; тип ресурса должен совпадать с инструкцией.

```actionscript
ctx.setTextureAt(7, texture);
ctx.drawTriangles(indices, 0, 1);
ctx.setTextureAt(7, null);
```

[SWF из исходников](../examples/actionscript/swf13_stage3d_draw/README.ru.md)
создаёт программу, UV и текстуры, запускает GC между событиями, проверяет
реальные пиксели и dispose в обоих движках.
