# Context3D.setTextureAt

**0.2829 · SWF25 Standard** — [RGBA_HALF_FLOAT](AVM2_CONTEXT3D_TEXTURE_FORMAT.ru.md#half) в слотах fs0–15 и в качестве цели 2D или куба. Ниже описан базовый профиль.

[English](AVM2_CONTEXT3D_SET_TEXTURE_AT.md) · [Текстуры](AVM2_STAGE3D_TEXTURES.ru.md) · [AGAL tex](GRAPHICS_AGAL_TEXTURE.ru.md) · [Урок](../examples/actionscript/swf13_stage3d_draw/README.ru.md)

```actionscript
ctx.setTextureAt(sampler:int, texture:TextureBase):void
```

Выбирает живую Texture или CubeTexture текущего своего Context3D в fs0–fs7 либо null для снятия (undefined приводится к null). Слот приводится к int до заимствования ресурсов; неверный слот — RangeError, неверный тип TypeError, удалённая/чужая текстура ArgumentError, недоступный контекст Error. Ошибка сохраняет прежнюю привязку. Текущий шейдер не проверяется и выборки нет до рисования. При рисовании все используемые слоты должны иметь совпадающую размерность, логическую кодировку и поддержку чтения.

Context3D сильно удерживает выбранную обёртку до замены, снятия, явного dispose текстуры или контекста. Нативные слоты — слабые токены. Dispose текстуры очищает все её слоты; финализатор не обходит управляемого владельца. configureBackBuffer, выбор и перезагрузка программы сохраняют слоты. Без асинхронных действий, выделения новой текстуры или изменения кадрового буфера. Синхронно в потоке владельца; доступно в допущенном профиле SWF13 Stage3D. Оба движка используют [fvm_graphics_texture_bind](FVM_GRAPHICS_TEXTURE_BIND.ru.md). Для реального SWF-теста нужен существующий внешний ASC; локально выполнен нативный путь.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_bind` | function | [include/flashvm/graphics_sampler.h:109](../include/flashvm/graphics_sampler.h#L109) |
<!-- source-links:end -->
