# Совместимость объявлений PBJ: последний выход

[English](README.md) · [Каталог примеров](../../README.md) · [ShaderData](../../../doc/AVM2_SWF10_SHADER_DATA.ru.md) · [ShaderJob](../../../doc/AVM2_SWF10_SHADER_JOB.ru.md)

[ShaderDeclarationsMovie.as](ShaderDeclarationsMovie.as) самостоятельно
пишет заголовки, объявления PBJ и команды LOAD в ByteArray, поэтому чистому
checkout не нужен ни PBJ, ни ABC, ни SWF, ни бинарное изображение.
Исторические тесты квалификаторов и множественных выходов определили
сценарии, но не исходный код. Цель — различить просмотр объявлений и
исполнение, используя общий проверенный план для числовой цели и растра.

## Запуск

Соберите timeline runner с существующим нативным тестовым профилем и
используйте локальную закреплённую ревизию Ruffle для импортов ASC из исходников:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle /path/to/ruffle \
    --swf-version 10 flashVM/examples/actionscript/swf10_shader_declarations/ShaderDeclarationsMovie.as
```

Runner компилирует с оптимизацией ASC и без неё, сравнивает интерпретатор
и реальный нативный JIT с [ожидаемой трассой](ShaderDeclarationsMovie.trace.txt).

## Порядок выполнения

1. header и parameter формируют типизированные записи с именами и масками.
   checkQualifiers дважды проверяет все 256 байтовых квалификаторов. Без
   явного выхода успешен лишь 2; с явным выходом остальные значения
   открывают входное описание с индексом ноль. Предыдущий выход скрыт.
2. multiple объявляет три выхода float в регистрах 9, 5 и 3. LOAD
   заполняет каждый различными значениями. Арность цели определяет последнее
   объявление, а не номер регистра или остальные выходы.
3. checkJobs сначала выполняет план в один пиксель BitmapData, освобождает
   растр, затем выполняет в Vector для двух скалярных выборок. Числовая цель
   содержит 0.25 дважды, непрозрачный пиксель — прямой ARGB ff4080bf.
4. Попытка заменить Shader.byteCode корректным структурно потоком без
   выхода должна выдать ArgumentError #2004 и сохранить прежний ShaderData.

| API | Роль и владение |
| --- | --- |
| [ShaderData](../../../doc/AVM2_SWF10_SHADER_DATA.ru.md) | Копирует байткод, открывает управляемые параметры. Без выхода ошибка до публикации. |
| [ShaderJob](../../../doc/AVM2_SWF10_SHADER_JOB.ru.md) | Синхронный общий нативный план; атомарно публикует завершённые данные цели. |
| [fvm_pbj_parameter_info](../../../doc/FVM_PBJ_PARAMETER_INFO.ru.md) | Общая нативная трактовка описаний, имя заимствовано. |
| [fvm_pbj_last_output](../../../doc/FVM_PBJ_LAST_OUTPUT.ru.md) | Запрос последнего выхода без выделения; нужна живая программа. |

Конечный CPU-профиль по-прежнему отвергает пересечения объявлений,
некорректные банки, неподдержанные матричные/целые выходы, чтение
неинициализированных временных регистров. Выбранный выход в профиле AS3
обнуляется перед отсчётом. Предыдущие выходы — внутренние регистры,
не множество публикуемых целей рендера. См. [управление](../swf10_shader_control/README.ru.md)
и [кооперативный ShaderJob](../swf10_shader_async/README.ru.md). Приёмка GPU не заявлена.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_last_output` | function | [include/flashvm/pbj_info.h:133](../../../include/flashvm/pbj_info.h#L133) |
| `fvm_pbj_parameter_info` | function | [include/flashvm/pbj_info.h:119](../../../include/flashvm/pbj_info.h#L119) |
<!-- source-links:end -->
