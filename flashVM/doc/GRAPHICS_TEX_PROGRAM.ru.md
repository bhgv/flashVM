# Выборка AGAL1 2D и слоты текстур (R16)

[English](GRAPHICS_TEX_PROGRAM.md) · [Планы AGAL](GRAPHICS_PROGRAM.ru.md) · [Хранилище](GRAPHICS_TEXTURE.ru.md)

[Опубликованное состояние sampler](GRAPHICS_SAMPLER.ru.md) используется без изменений; AGAL задаёт mip-none и lod=0.

Текстурой владеет GraphicsDevice, а не шейдер. Устройство содержит восемь
слабых нативных токенов для регистров фрагмента fs0–fs7. Управляемый
Context3D удерживает сильные GC-ссылки на выбранные обёртки TextureBase.
Поэтому забытая выбранная текстура переживает сборку мусора. Явный dispose
очищает все слоты этой текстуры; замена или отвязка слота не удаляет старый
ресурс. Удаление контекста уничтожает устройство и снимает управляемые
связи. Провайдер не получает управляемых указателей.

## Поддержанные инструкции

`tex oc, v0, fs7 <2d, clamp, nearest, nomip>` читает XY с учётом swizzle
и пишет выбранные компоненты RGBA. Декодер проверяет инициализацию компонент
и связь varying между стадиями. Отдельный восьмибайтовый операнд sampler:
16-битный индекс, нулевой bias/резервный байт, тип регистра 5 и поля режимов.
Допускаются RGBA 2D, mip 0, clamp/repeat (по обеим осям),
и cube, mip 0, clamp; nearest/linear. Cube читает XYZ с учётом swizzle
и использует [выборку cube](FVM_GRAPHICS_TEXTURE_SAMPLE_CUBE.ru.md). См. [формат байткода AGAL](https://airsdk.dev/docs/development/appendixes/adobe-graphics-assembly-language-agal/agal-bytecode-format).
CPU использует [fvm_graphics_texture_sample_face](FVM_GRAPHICS_TEXTURE_SAMPLE_FACE.ru.md)
с нормированными координатами вправо/вниз и straight RGBA8.

Фрагмент читает текущий слот, не текстуру при загрузке программы. Пустой
слот даёт [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49), cube в 2D-сэмплере и 2D в cube-сэмплере недопустимы, ошибки чтения
провайдера передаются. Выход программы и все рабочие поверхности рисования
не публикуются при отказе. Без синхронного API чтения провайдера —
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). Генератор аппаратного GLSL явно отклоняет планы с tex:
одной команды texture2D без договора состояния sampler и провайдера
недостаточно для правильного рисования.

## API и туториал

- [fvm_graphics_texture_bind](FVM_GRAPHICS_TEXTURE_BIND.ru.md)
- [fvm_graphics_texture_get_binding](FVM_GRAPHICS_TEXTURE_GET_BINDING.ru.md)
- [Context3D.setTextureAt](AVM2_CONTEXT3D_SET_TEXTURE_AT.ru.md)
- [Туториал SWF13 из исходников](../examples/actionscript/swf13_stage3d_draw/README.ru.md)
- [Численная регрессия C90](../tests/graphics_tex_program.c)

Нативный вызывающий создаёт и заполняет плотное хранилище текстуры,
привязывает токен, связывает пару AGAL, передаёт UV и вызывает program_run
или drawTriangles. По завершении удалить текстуру либо привязать нулевой
токен. Нет нового ABI провайдера, неявной генерации mip, фильтрации через грани cube,
анизотропии, LOD bias, сжатия, render-to-texture или физического GPU.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_bind` | function | [include/flashvm/graphics_texture.h:100](../include/flashvm/graphics_texture.h#L100) |
| `fvm_graphics_texture_get_binding` | function | [include/flashvm/graphics_texture.h:108](../include/flashvm/graphics_texture.h#L108) |
| `fvm_graphics_texture_sample_face` | function | [include/flashvm/graphics_sampler.h:84](../include/flashvm/graphics_sampler.h#L84) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
