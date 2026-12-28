# Эталонный CPU baselineExtended — R24

С v0.2778 FlashVM позволяет хосту явно включить программную реализацию части
профиля FP11.8/SWF21+. Это расширение хоста для переносимости и тестирования,
не утверждение о наличии GPU и не точная копия аппаратного ограничения Adobe.
Без включения запрос остаётся асинхронно недоступным.

```c
fvm_stage3d_configure_extended_reference(context, 128UL * 1024UL * 1024UL);
```

Runtime при создании должен иметь соответствующий лимит памяти. Бюджет
одного устройства: 96..256 МиБ (полная цепочка 4096² занимает 89 478 484 байта
плюс прочие ресурсы). Ноль выключает допуск, но не уничтожает живые поколения.
Политика применяется на границе обслуживания очереди. Повторный запрос с
тем же бюджетом сохраняет поколение; изменённый бюджет создаёт новое.
Потеря контекста повторяет запрос исходного профиля; при выключении — отказ.
`requestContext3DMatchingProfiles` по-прежнему требует GPU.

- `createTexture`: RGBA8 POT до 4096×4096, 13 уровней; поддержка 4096 gated по вызывающему SWF21/FP11.8.
- `createRectangleTexture`: RGBA8 NPOT до 4096×4096, один уровень, clamp/no-mip.
- Старая сторона 2048 остаётся для baseline, cube, DXT/ATF; упакованные форматы не реализованы.
- Старый вызывающий код не может выделить, загрузить или привязать заимствованную большую текстуру.
- Провайдер CPU и driverInfo программный; аппаратные лимиты, AGAL2 и точное историческое соответствие остаются открыты.

Проверки: [C90 4096](../tests/graphics_texture_extended.c), [ABC текстуры](../tests/avm2_stage3d_rectangle.cpp), [ABC профили](../tests/avm2_stage3d_profile_matching.cpp).

[FVM_GRAPHICS_TEXTURE_LAYOUT_EXTENDED](FVM_GRAPHICS_TEXTURE_LAYOUT_EXTENDED.ru.md) · [FVM_GRAPHICS_TEXTURE_CREATE_EXTENDED](FVM_GRAPHICS_TEXTURE_CREATE_EXTENDED.ru.md) · [FVM_STAGE3D_CONFIGURE_EXTENDED_REFERENCE](FVM_STAGE3D_CONFIGURE_EXTENDED_REFERENCE.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage3d_configure_extended_reference` | function | [include/flashvm/stage3d.h:81](../include/flashvm/stage3d.h#L81) |
<!-- source-links:end -->
