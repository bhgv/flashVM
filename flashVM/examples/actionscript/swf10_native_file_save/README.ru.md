# Урок AS3: Нативная запись локального файла с явным согласием

[Окно SWF](../../../doc/LINUX_SWF_FILE_WINDOW.ru.md) доступно при FLASHVM_FILE_CHOOSER=swf в профиле с FONTS; GTK3 нужен только в режиме gtk3.

[English](README.md) · [Исходник](NativeFileSaveTutorial.as) · [Контракт хоста Linux](../../../doc/LINUX_FILE_REFERENCE_SAVE.ru.md)

Соберите настольный плеер Linux с профилем player-images, SDL2 и runtime GTK3. HTTP-провайдер не требуется. Соберите класс документа в SWF 10 с закреплёнными объявлениями ASC; [нативный тест](../../../frontend/tests/native_file_save.py) может сделать это автоматически:

```sh
cmake --build build-desktop --target flashvm_player flashvm_frontend_local_save_test
ctest --test-dir build-desktop -R '^flashvm_native_local_save$' -V
# Использовать отдельный X11, например запущенный через Xvfb:
FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY=:91 python3 \
  flashVM/frontend/tests/native_file_save.py \
  --player build-desktop/frontend/flashvm_player --ruffle ruffle-asc
```

Для ручного запуска собранного SWF: `FLASHVM_FILE_CHOOSER=gtk3 flashvm_player --jit NativeFileSaveTutorial.swf` (или `--no-jit`). Панель 32x32 специально мала для точной проверки пикселей. Щёлкните слева вверху для четырёх бинарных байтов (hex 41 00 42 FF), слева внизу — для пустого файла, справа вверху — для отмены после OPEN. Выберите новое назначение `snapshot.bin`; файл не должен существовать. Escape закрывает диалог.

Конструктор устанавливает слушатели и не делает запросов до пользовательского ввода. Щелчок создаёт ByteArray, меняет курсор и вызывает [save](../../../doc/AVM2_FILE_REFERENCE_SAVE.ru.md). После возврата очищает исходный буфер, демонстрируя снимок. SELECT проверяет имя и точный размер. OPEN доставляется после выбора; отмена здесь блокирует публикацию рабочего потока. PROGRESS проверяет общий размер и монотонный счётчик. COMPLETE красит панель зелёным при правильном порядке; отмена диалога или потока — янтарным. Ошибки красные. Нативный тест проверяет фактические байты файла, не только цвет из скрипта.

Хост создаёт приватный временный файл и публикует его только при успешной записи. Существующие файлы не заменяются. Перед использованием системы без O_TMPFILE см. [ограничения и контракт](../../../doc/LINUX_FILE_REFERENCE_SAVE.ru.md).
