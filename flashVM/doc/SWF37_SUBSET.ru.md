# SWF37 и Flash Player 26 (R38)

[English](SWF37_SUBSET.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) ·
[SWF36](SWF36_SUBSET.ru.md) · [Профили API](AVM2_API_PROFILE.ru.md)

<a id="targets"></a>
## v0.2851 — SWF37 и переносимые векторные страницы

Задайте SWF37 явно при сборке AS3. PrintJob доступен с исходной версии. В проверенном каталоге FP26 появился com.adobe.tvsdk.mediacore.utils::PSDKError с конструктором и свойством code. Реализация TVSDK остаётся за пределами этого профиля. Доступ к принтеру, согласие пользователя, срок жизни страниц и отправку задания контролирует хост.

### Снимок и повторный вывод

Подключите `flashvm/print_page.h`. В обработчике [FVM_PLAYER9_PRINT_PAGE](../include/flashvm/player9.h#L20) потока владельца передайте исходные пять значений (настройки, спрайт, область, параметры, кадр) и их количество без изменений. Для каждой страницы приготовьте отдельную переменную.

```c
FVM_PrintPageInfo info;
FVM_PrintPage *page = NULL;
FVM_Result status;
info.struct_size = sizeof(info);
status = fvm_print_page_capture(context, count, args, &info, &page);
```

При [FVM_OK](../include/flashvm/flashvm.h#L44) сохраните страницу в задании хоста и верните её числовой идентификатор в PrintJob. Снимок переживает изменение графики, сборку мусора и остановку VM. При PRINT_SEND найдите страницы по идентификаторам в переданном порядке. До вызова `fvm_print_page_replay(page, sink, userdata)` задайте на принтере отсечение (0,0,info.clip_width,info.clip_height) в пунктах. Начало исходной области уже вычтено. Отсечение ограничено областью печати. Размеры бумаги и печатной области хранятся отдельно. Обработчик получает заимствованный путь, цвет, толщину линии и правило заполнения. Ошибка обработчика останавливает вывод. Повторный вызов начинает с первого контура. Пустая страница допустима. После завершения чтения вызовите `fvm_print_page_destroy(page)` при успехе, отмене или закрытии.

Неверная геометрия или аргументы дают [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Для неподдерживаемого стиля, растра, явного номера кадра или превышения 16 384 отрисовок либо 262 144 команд возвращается [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). При нехватке памяти возвращается [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). При ошибке захвата оба выхода сохраняются. В случае сбоя вывода хост должен отменить частичный результат. Пример двух страниц, отмены и вывода после завершения VM находится в `tests/avm2_print_page.cpp`.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_PLAYER9_PRINT_PAGE` | enum constant | [include/flashvm/player9.h:20](../include/flashvm/player9.h#L20) |
| `fvm_print_page_capture` | function | [include/flashvm/print_page.h:45](../include/flashvm/print_page.h#L45) |
| `fvm_print_page_destroy` | function | [include/flashvm/print_page.h:58](../include/flashvm/print_page.h#L58) |
| `fvm_print_page_replay` | function | [include/flashvm/print_page.h:53](../include/flashvm/print_page.h#L53) |
| `FVM_PrintPage` | struct | [src/capi/print_page.cpp:30](../src/capi/print_page.cpp#L30) |
| `FVM_PrintPageInfo` | struct | [include/flashvm/print_page.h:22](../include/flashvm/print_page.h#L22) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
