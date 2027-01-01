# StyxTerminal.previewModelGLB

**0.3120.** Вместо строки Base64 с GLB допускается сам JSON glTF с [одним встроенным буфером](../../common/modelio/doc/modelio_gltf_embedded_buffer.ru.md). Внешние файлы и сетевые адреса не открываются. На время преобразования бюджет вмещает JSON без URI, декодированные байты и временный GLB. Далее действуют те же требования к сцене и скелету.

[Встроенные движения GLB](STYX_TERMINAL_PREVIEW_MOTION_GLB.ru.md)

[English](STYX_TERMINAL_PREVIEW_MODEL_GLB.md) · [ModelIO](../../common/modelio/doc/modelio_gltf_decode_skin.ru.md) · [previewGLB](STYX_TERMINAL_PREVIEW_GLB.ru.md)

```as3
var port:* = StyxTerminal;
var model:* = port.previewModelGLB(surface,payload);
```

В корневом фильме парной IDE используйте flashvm.StyxTerminal и плеер с FVM_BUILD_MODELIO=ON. Передайте действующий доступный для записи BitmapData в surface и стандартную Base64-строку полного доверенного GLB 2.0 в payload. [Терминал](../src/styxrpc/player_terminal_avm2.cpp) синхронно проверяет владельца и режим LegacyLocal или LocalTrusted. Снимок из VFS декодируется один раз из Base64. Чтения файлов, отмены ввода и вызовов гостя внутри импорта нет.

Статическая сцена возвращает положительное число треугольников, как previewGLB. Для скелетной сетки возвращается Array. Первые пять чисел задают центр XYZ, радиус и число граней. Каждая следующая группа из девяти полей содержит имя, номер родителя (−1 для корня), локальные XYZ и кватернион XYZW. [Просмотрщик](../../ide/as3/MeshViewRenderer.as3) создаёт RigMesh3D и сохраняет нормировку для отдельных движений. После замены геометрией владеет BitmapData до следующей замены или dispose. Пиксели меняются при рисовании.

Поддержан профиль ModelIO с одной иерархией и одним примитивом. Для встроенной PNG или JPEG берётся ближайший тексель в центре UV каждой грани с ограничением по краям. Нужны декодеры изображений. Без карты используется #55C6CB. Нет попиксельной текстуры, PBR и прозрачности. При неподдерживаемой модели, ошибке данных или отказе по бюджету декодера возвращается ноль, предыдущая сетка остаётся. Исчерпание ресурсов ВМ может прервать вызов.

[Пример](../../ide/tutorials/viewer-motion.ru.md) · [Проверка](../../ide/tests/check_viewer_motion.py) с `--glb --sample woman-high --clip wave --format md5anim`.
