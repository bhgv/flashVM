# Кнопки SWF и масштабирование Scale9

[English](SWF_BUTTON_GRID.md) · [Команды сцены](SWF_SCENE_CONTROLS.md) · [Совместимость SWF 1–8](SWF8_ROADMAP.ru.md)

Импортёр шкалы строит отдельные состояния Up, Over, Down и HitTest из
`DefineButton` и `DefineButton2`. Геометрия HitTest не зависит от того, что
показывает кнопка. Передняя доступная кнопка получает события указателя через
[`fvm_movieclip_dispatch_input`](../include/flashvm/clip_actions.h#L93). При поиске учитываются видимость, маски
ClipDepth и преобразования предков. Условные блоки AVM1 выполняются в порядке
записи в области родительской шкалы. Блоки клавиш получают события через
[`fvm_movieclip_dispatch_key_press`](../include/flashvm/clip_actions.h#L106). Записи кнопок SWF 8 поддерживают фильтры
и смешивание.

Поддерживаются нажатие, отпускание внутри и снаружи, вход и выход с зажатой
кнопкой мыши и перенос захвата между кнопками `TrackAsMenu`. Размещённые
кнопки используют нативные MovieClip. Отдельный класс Button, звуки кнопок
и `DefineButtonCxform` ещё требуют реализации.

`DefineScalingGrid` задаёт центральный прямоугольник спрайта или кнопки.
Три отрезка на каждой оси образуют девять участков, каждый со своим
преобразованием. Пока хватает места, углы сохраняют исходные размеры.
При дальнейшем уменьшении сначала схлопывается центр, затем сжимаются углы.
Поворот и преобразования предков применяются к результату. Прямая отрисовка и
воспроизведение записи используют общие растровые группы, обрезанные по участкам.
При попадании в кнопку координаты указателя переводятся обратно через сетку.

В SWF 8 сетку экземпляра можно задать присваиванием `scale9Grid` объекта с
числовыми `x`, `y`, `width` и `height` в пикселях. `null` отключает сетку
экземпляра. Чтение авторского прямоугольника из ActionScript ещё требует
реализации. Когда нужен промежуточный растр, захват векторных путей или
отдельного покрытия возвращает [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48).

Проверка импортирует кнопки SWF 4 и 8, воспроизводит переходы, ввод с маской,
действия по клавише и перенос графа. Она также проверяет размеры углов и
сравнивает пиксели прямой отрисовки и записи после масштабирования и поворота.
[Тест](../tests/swf_button_grid.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_movieclip_dispatch_input` | function | [include/flashvm/clip_actions.h:93](../include/flashvm/clip_actions.h#L93) |
| `fvm_movieclip_dispatch_key_press` | function | [include/flashvm/clip_actions.h:106](../include/flashvm/clip_actions.h#L106) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
