# SWF scene controls / Команды SWF-сцены

Current timeline behavior and supported authored display effects in FlashVM.

[Authored buttons and Scale9](SWF_BUTTON_GRID.md) · [Кнопки и Scale9](SWF_BUTTON_GRID.ru.md)

The MovieClip importer decodes PlaceObject, PlaceObject2, PlaceObject3,
RemoveObject and RemoveObject2. Optional matrix, color,
ratio and name fields retain their presence flags. A move updates supplied display fields; names are assigned only on initial
placement and ignored by subsequent Modify/Replace controls. A Place creates an instance; Replace on an existing MovieClip updates
its pose while retaining its script identity and original sprite timeline.
Replace at an empty depth does nothing. Static-art replacement adopts the new
dictionary geometry in the existing display instance.

Raw SWF depth 1 maps to ActionScript depth -16383. Placement controls run before
frame action blocks; new children are advanced after the parent's action blocks.
Seeking composes the target display state without executing skipped actions or
instantiating intermediate children. Matching placement identities are reused,
including a surviving instance when the timeline loops. A one-frame parent runs
its frame actions once while its children and onEnterFrame continue to advance.
Replacing its current frame with the host API schedules that frame once again.

Matrices retain skew, reflection and zero scale. The new C89 functions
[`fvm_movieclip_get_matrix`](../include/flashvm/movieclip.h#L140) and [`fvm_movieclip_set_matrix`](../include/flashvm/movieclip.h#L144) access the local transform
in pixels. Setting a finite representable transform publishes all components
atomically, including under allocation failure. SWF translations convert twips
to pixels; rotation/skew fields use signed 16.16 values. Color transforms compose
through the parent hierarchy and affect the existing solid-vector renderer in
both bundled AGG and Cairo. Public `_alpha` supplies the local alpha multiplier.

In SWF 8, `MovieClip.blendMode` and `Button.blendMode` read and update the
mode used by the renderer. They accept a named mode such as `"screen"` or
an integer from 1 through 14. An unrecognized value selects `"normal"`.
The getter returns the name, including for modes set in PlaceObject3.

Scripts can also assign `MovieClip.filters`, `Button.filters` and `TextField.filters` in SWF 8.
These properties copy filter parameters on assignment and return separate
typed copies when read. [Assign filters](AVM1_DISPLAY_FILTERS.md)

Controls, definitions, effective color and affine state are managed graph edges
or scalars. They survive queue/file transport and graph snapshots, including the
current scene frame and child identities. Native barriers protect temporary
descriptors during constructors. Loading runs no scripts and leaves `out` null
on failure. Scene advancement is not a transaction over user callbacks or a
whole frame: an allocation error can leave already published preceding controls.
The caller must handle the returned error; this checkpoint does not promise
rollback of script effects.

## Проверенное поведение

Импортёр читает размещение и удаление ранее объявленных DefineSprite. Флаги
присутствия матрицы, цвета, имени и ratio сохраняются: перемещение не сбрасывает
пропущенные поля. Имя задаётся при создании; последующие команды его не меняют. Place создаёт клип; Replace существующего MovieClip меняет
параметры отображения, сохраняя экземпляр и его исходный таймлайн. На пустой
глубине Replace ничего не создаёт. При замене статической графики экземпляр
получает геометрию нового ресурса из словаря.

Переход по кадрам собирает конечную сцену без исполнения пропущенных сценариев
и создания промежуточных экземпляров. Совпавший экземпляр сохраняется, в том
числе при зацикливании. Однокадровый родитель исполняет кадровые действия один
раз; его дети и onEnterFrame продолжают работать. Обновление текущего кадра через
API хоста назначает однократное исполнение нового сценария.

Матрицы сохраняют перекос, отражение и нулевой масштаб; C89 API читает и атомарно
задаёт локальную матрицу. Цвет преобразуется с учётом родителей при отрисовке
AGG/Cairo. Команды, ресурсы и состояние продолжают работать после переноса через
очередь, файл и снимок, включая сборку мусора. Отказ памяти при загрузке оставляет
нулевой результат; обновление целой сцены не является атомарной транзакцией и
может сохранить уже выполненные команды. Откат побочных эффектов не обещается.

В SWF 8 `MovieClip.blendMode` и `Button.blendMode` читают и меняют режим,
который использует отрисовка. Можно задать имя вроде `"screen"` или целое
число от 1 до 14. Неизвестное значение выбирает `"normal"`. При чтении
свойство возвращает имя, в том числе для режима, заданного в PlaceObject3.

В SWF 8 скрипты также могут присваивать `MovieClip.filters`, `Button.filters` и `TextField.filters`.
Эти свойства копируют параметры при записи и возвращают независимые
типизированные копии при чтении. [Применить фильтры](AVM1_DISPLAY_FILTERS.ru.md)

## Tests and limits / Тесты и ограничения

`tests/swf_scene.cpp` constructs real FWS records and checks moves, sprite Replace,
removal, seeks, loop retention, one-frame parents, nested transforms, RGBA pixels,
queue/file/snapshot restoration and GC. It covers signed 32-bit bit fields,
truncated matrices/strings, invalid depths/characters, trailing bytes and rejected
unsupported fields. `tests/swf_scene_allocation.cpp` injects failure at every
allocation boundary until load/advance succeeds, checks reclamation after each
case, and verifies atomic local-matrix updates.

## SWF 8 effects and depth masks

PlaceObject3 keeps the order of its authored filters. The renderer implements
DropShadow, Blur, Glow, Bevel, GradientGlow, Convolution, ColorMatrix and
GradientBevel. Blend modes run over the real backdrop. Layer isolates its
children so a later Alpha or Erase child affects the enclosing layer.
An empty FILTERLIST or Normal blend clears the corresponding effect.
Seeking reconstructs the effect state from the target timeline.

ClipDepth masks from PlaceObject2/3 constrain later siblings up to the inclusive
authored depth. Simultaneous ranges intersect. The mask contributes filled
silhouette geometry. Masked groups and filters run during synchronous drawing
and detached native raster replay. The recorded scene contains copied geometry,
pixels and filter parameters, so replay can run on a renderer thread.

The authored cache hint is retained for inspection. Persistent bitmap caching,
ClassName/Image placement, general mask-aware hit testing and
reference-player pixel comparisons remain open. Vector capture and a separate
coverage surface return [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) when offscreen groups are needed.
Raster scratch is bounded by the current view and native memory budget, so
source geometry clipped outside the view may affect the visible filter halo.

## Эффекты и маски глубины SWF 8

PlaceObject3 сохраняет порядок заданных фильтров. Отрисовка поддерживает
DropShadow, Blur, Glow, Bevel, GradientGlow, Convolution, ColorMatrix и
GradientBevel. Смешивание использует пиксели фона. Layer изолирует дочерние
элементы, поэтому Alpha и Erase меняют альфу их общего слоя. Пустой FILTERLIST
или Normal снимают соответствующий эффект. При переходе шкала восстанавливает
эффекты целевого кадра.

Маски ClipDepth из PlaceObject2/3 ограничивают следующих соседей до заданной
глубины включительно. Одновременные диапазоны пересекаются. Маска использует
контуры заливок. Обычная отрисовка и воспроизведение нативной записи используют
общие группы. Запись владеет копиями геометрии, пикселей и параметров фильтров
для отрисовки в рабочем потоке.

Подсказка кэширования сохранена для просмотра. Постоянный растровый кэш,
ClassName/Image в командах размещения, свойства фильтров в AS, учёт масок
в общих проверках попадания и попиксельная сверка с эталонным плеером остаются открытыми.
Захват векторных путей и отдельный буфер покрытия возвращают [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48)
для групп, которым требуется промежуточный растр. Временный растр ограничен
текущим видом и лимитом памяти. Отсечение фигуры за краем вида может влиять
на видимый ореол.

## Morph shapes / Морфинг фигур

DefineMorphShape and DefineMorphShape2 pair equal numbers of directed edges and
interpolate coordinates, solid channels, gradient positions/colors, bitmap and
gradient matrices, and stroke widths over Ratio from 0 to 65535. A straight
edge interpolates into a quadratic through its midpoint. The display instance
publishes the new paths after interpolation, including during seeks and looping.
Its endpoint and current paths survive graph transfer. MorphLineStyle2 uses
the renderer's supported matching caps and round/bevel joins. Miter joins,
asymmetric caps, pixel hinting and non-scaling strokes remain open.

DefineMorphShape и DefineMorphShape2 сопоставляют одинаковое число направленных
рёбер. Ratio от 0 до 65535 меняет координаты, цвета, точки градиента, матрицы
изображений и градиентов и ширины штрихов. Прямое ребро переходит в квадратичное
через свою середину. Экземпляр публикует рассчитанные контуры после
интерполяции, в том числе при переходах и зацикливании. Обе исходные фигуры
и текущие контуры сохраняются при переносе графа. MorphLineStyle2 поддерживает
одинаковые концы и круглые или скошенные соединения. Miter, разные концы,
привязка штрихов к пикселям и немасштабируемые штрихи остаются открытыми.

The [effect test](../tests/swf_display_effects.cpp) checks all eight wire filter
types, Multiply, Layer with Alpha/Erase and detached replay. The
[morph test](../tests/swf_morph.cpp) checks both tag versions, intermediate
colors and geometry, looping and transfer between contexts.

Format reference: [Adobe SWF specification](https://open-flash.github.io/mirrors/swf-spec-19.pdf).
Independent implementation cross-check:
[Ruffle MovieClip](https://github.com/ruffle-rs/ruffle/blob/master/core/src/display_object/movie_clip.rs)
and [display-object replacement](https://github.com/ruffle-rs/ruffle/blob/master/core/src/display_object.rs).
Upstream code was not copied into FlashVM.

## Validation v0.28 / Проверки v0.28

Strict C89/C++98 Linux profiles: headless 177/177, bundled AGG 187/187,
bundled Cairo 187/187, portable/no-OS 168/168. The headless and portable final
runs needed executable-permission repairs and successful reruns of the affected
programs; the original failures and rerun logs remain separate validation files.
The sanitizer driver completed 174 tests/examples after the final semantic fixes.
Heap/global ASan and UBSan were enabled; all ASan stack checks were explicitly
disabled for the workspace unwind environment, LeakSanitizer was disabled because
/proc is unavailable, and container exception tests use UBSan only.
The first-party comment audit covers 236 files with no missing function/member
or tutorial-line comments; the direct-GC audit found no missing tagged comments.
This evidence does not close any roadmap stage.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_movieclip_get_matrix` | function | [include/flashvm/movieclip.h:140](../include/flashvm/movieclip.h#L140) |
| `fvm_movieclip_set_matrix` | function | [include/flashvm/movieclip.h:144](../include/flashvm/movieclip.h#L144) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
