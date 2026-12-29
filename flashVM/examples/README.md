# Каталог примеров FlashVM / FlashVM example catalog

## Оглавление

- [actionscript](#group-actionscript)
  - [language](#group-actionscript-language)
    - [error.as](#example-actionscript-error-as) — <small><em>Error, catch и гарантированный finally</em></small>
    - [parsing.as](#example-actionscript-parsing-as) — <small><em>Числа из строк и выбор основания</em></small>
    - [string.as](#example-actionscript-string-as) — <small><em>UTF-16, поиск и подстроки с emoji</em></small>
  - [resources](#group-actionscript-resources)
    - [file_channels.as](#example-actionscript-file_channels-as) — <small><em>Сохранение графа в файл и чтение обратно</em></small>
    - [gc_workers_channels.as](#example-actionscript-gc_workers_channels-as) — <small><em>Worker, канал и очистка через GC</em></small>
    - [resource_exceptions.as](#example-actionscript-resource_exceptions-as) — <small><em>Ошибки ресурсов и освобождение mutex</em></small>
- [resource_files — embedding/resource_files](#example-embedding-resource_files)
    - [shared_mutex.as](#example-actionscript-shared_mutex-as) — <small><em>Общий mutex и канал между worker</em></small>
    - [sprite_resources.as](#example-actionscript-sprite_resources-as) — <small><em>Экземпляры спрайта из ресурсов SWF</em></small>
  - [swf10](#group-actionscript-swf10)
    - [swf10_api_profile](#example-actionscript-swf10_api_profile) — <small><em>SWF 9–12: каталог имён AVM2 / AVM2 name catalogue</em></small>
    - [swf10_attached_projection](#example-actionscript-swf10_attached_projection) — <small><em>Привязанная камера и живые обёртки / Attached camera and live proxies</em></small>
    - [swf10_avc_playback](#example-actionscript-swf10_avc_playback) — <small><em>Прогрессивный AVC и B-кадры / Progressive AVC and B frames</em></small>
    - [swf10_content_element](#example-actionscript-swf10_content_element) — <small><em>Листья FTE и UTF-16 / FTE leaves and UTF-16</em></small>
    - [swf10_draw_graphics_data](#example-actionscript-swf10_draw_graphics_data) — <small><em>Пакет путей и заливок / Ordered paths and fills</em></small>
    - [swf10_element_format](#example-actionscript-swf10_element_format) — <small><em>Управляемый формат текста / Managed text format</em></small>
    - [swf10_font4](#example-actionscript-swf10_font4) — <small><em>Встроенный CFF и покрытие Unicode / Embedded CFF and Unicode coverage</em></small>
    - [swf10_font_description](#example-actionscript-swf10_font_description) — <small><em>Независимые начертания / Independent font requests</em></small>
    - [swf10_font_metrics](#example-actionscript-swf10_font_metrics) — <small><em>Метрики шрифтов / Font design metrics</em></small>
    - [swf10_geometry](#example-actionscript-swf10_geometry) — <small><em>Матрицы, камера и проекция точки / Matrix, camera and point projection</em></small>
    - [swf10_gesture_events](#example-actionscript-swf10_gesture_events) — <small><em>События жестов AS3 / AS3 gesture events</em></small>
    - [swf10_host_gestures](#example-actionscript-swf10_host_gestures) — <small><em>Явные жесты хоста / Explicit host gestures</em></small>
    - [swf10_graphics_bitmap_fill](#example-actionscript-swf10_graphics_bitmap_fill) — <small><em>Живая bitmap-заливка / Live bitmap fill</em></small>
    - [swf10_graphics_data](#example-actionscript-swf10_graphics_data) — <small><em>Графические записи и типизированные маркеры / Graphics records and typed markers</em></small>
    - [swf10_graphics_gradient_fill](#example-actionscript-swf10_graphics_gradient_fill) — <small><em>Живой градиент / Live gradient fill</em></small>
    - [swf10_graphics_options](#example-actionscript-swf10_graphics_options) — <small><em>Именованные селекторы Graphics / Named Graphics selectors</em></small>
    - [swf10_graphics_path](#example-actionscript-swf10_graphics_path) — <small><em>Вложенные контуры и правило заливки / Nested contours and winding</em></small>
    - [swf10_graphics_path_object](#example-actionscript-swf10_graphics_path_object) — <small><em>Живой объект GraphicsPath / Live GraphicsPath object</em></small>
    - [swf10_graphics_shader_fill](#example-actionscript-swf10_graphics_shader_fill) — <small><em>Shader-заливка и обводка / Shader fill and stroke</em></small>
    - [swf10_graphics_stroke](#example-actionscript-swf10_graphics_stroke) — <small><em>Живая обводка / Reusable stroke</em></small>
    - [swf10_graphics_triangles](#example-actionscript-swf10_graphics_triangles) — <small><em>Индексированные треугольники и culling / Indexed triangles and culling</em></small>
    - [swf10_group_element](#example-actionscript-swf10_group_element) — <small><em>Группы и редактирование содержимого / Content groups and editing</em></small>
    - [swf10_shader_async](#example-actionscript-swf10_shader_async) — <small><em>Отложенный ShaderJob / Queued ShaderJob</em></small>
    - [swf10_shader_bitmap](#example-actionscript-swf10_shader_bitmap) — <small><em>ShaderJob в BitmapData / ShaderJob into BitmapData</em></small>
    - [swf10_shader_control](#example-actionscript-swf10_shader_control) — <small><em>Исторические IF/SELECT и обнуление выхода / Historical IF/SELECT and output initialization</em></small>
    - [swf10_shader_data](#example-actionscript-swf10_shader_data) — <small><em>Описания PBJ в AS3 / PBJ descriptors in AS3</em></small>
    - [swf10_shader_declarations](#example-actionscript-swf10_shader_declarations) — <small><em>Квалификаторы PBJ и последний выход / PBJ qualifiers and last output</em></small>
    - [swf10_shader_event](#example-actionscript-swf10_shader_event) — <small><em>Событие шейдера и GC / ShaderEvent and GC</em></small>
    - [swf10_shader_filter](#example-actionscript-swf10_shader_filter) — <small><em>Геометрия ShaderFilter / ShaderFilter geometry</em></small>
    - [swf10_shader_filter_apply](#example-actionscript-swf10_shader_filter_apply) — <small><em>Применение ShaderFilter / ShaderFilter application</em></small>
    - [swf10_shader_filter_layer](#example-actionscript-swf10_shader_filter_layer) — <small><em>Фильтр сцены ShaderFilter / ShaderFilter scene layer</em></small>
    - [swf10_shader_filter_layer_textures](#example-actionscript-swf10_shader_filter_layer_textures) — <small><em>Дополнительные текстуры сцены / Additional layer textures</em></small>
    - [swf10_shader_filter_snapshot](#example-actionscript-swf10_shader_filter_snapshot) — <small><em>Снимок ShaderFilter / ShaderFilter snapshot</em></small>
    - [swf10_shader_flow](#example-actionscript-swf10_shader_flow) — <small><em>Условные ветви PBJ / PBJ conditions</em></small>
    - [swf10_shader_integer](#example-actionscript-swf10_shader_integer) — <small><em>Целая арифметика PBJ / PBJ integer arithmetic</em></small>
    - [swf10_shader_job](#example-actionscript-swf10_shader_job) — <small><em>Синхронная сетка PBJ / Synchronous PBJ grid</em></small>
    - [swf10_shader_math](#example-actionscript-swf10_shader_math) — <small><em>Математика PBJ / PBJ math</em></small>
    - [swf10_shader_matrix](#example-actionscript-swf10_shader_matrix) — <small><em>Матричная математика PBJ / PBJ matrix math</em></small>
    - [swf10_shader_number](#example-actionscript-swf10_shader_number) — <small><em>Точные числовые параметры PBJ / Exact numeric PBJ uniforms</em></small>
    - [swf10_shader_projective](#example-actionscript-swf10_shader_projective) — <small><em>Перспективные Shader-стили / Projective Shader paint</em></small>
    - [swf10_shader_texture](#example-actionscript-swf10_shader_texture) — <small><em>Текстуры ShaderJob / ShaderJob textures</em></small>
    - [swf10_shader_typed](#example-actionscript-swf10_shader_typed) — <small><em>Типизированные регистры PBJ / Typed PBJ registers</em></small>
    - [swf10_shader_vector_math](#example-actionscript-swf10_shader_vector_math) — <small><em>Векторная математика PBJ / PBJ vector math</em></small>
    - [swf10_space_justifier](#example-actionscript-swf10_space_justifier) — <small><em>Межсловное выравнивание / Interword justification</em></small>
    - [swf10_text_block](#example-actionscript-swf10_text_block) — <small><em>Владение абзацем и независимые настройки / Paragraph ownership and isolated settings</em></small>
    - [swf10_file_load](#example-actionscript-swf10_file_load) — <small><em>Локальная загрузка FileReference / Approved local file loading</em></small>
    - [swf10_file_save](#example-actionscript-swf10_file_save) — <small><em>Запись снимка FileReference / Approved snapshot save</em></small>
    - [swf10_native_file_save](#example-actionscript-swf10_native_file_save) — <small><em>Локальная запись GTK / Native GTK local save</em></small>
    - [swf10_native_file_load](#example-actionscript-swf10_native_file_load) — <small><em>Локальный выбор GTK без HTTP / Real native local load without HTTP</em></small>
    - [swf10_sample_data_event](#example-actionscript-swf10_sample_data_event) — <small><em>Аудиособытие и общий ByteArray / Audio event and shared ByteArray</em></small>
    - [swf10_dynamic_sound](#example-actionscript-swf10_dynamic_sound) — <small><em>Генерация звука / Dynamic Sound</em></small>
    - [swf10_sound_extract](#example-actionscript-swf10_sound_extract) — <small><em>Извлечение PCM / Sound PCM extraction</em></small>
    - [swf10_spatial_basis](#example-actionscript-swf10_spatial_basis) — <small><em>Пространственные масштабы и углы / Spatial scales and angles</em></small>
    - [swf10_spatial_bitmap_draw](#example-actionscript-swf10_spatial_bitmap_draw) — <small><em>Пространственное рисование в BitmapData / Spatial drawing into BitmapData</em></small>
    - [swf10_spatial_bitmap_mask](#example-actionscript-swf10_spatial_bitmap_mask) — <small><em>Пространственная маска в BitmapData / Spatial bitmap mask</em></small>
    - [swf10_spatial_bounds](#example-actionscript-swf10_spatial_bounds) — <small><em>Пространственные границы сцены / Projected Stage bounds</em></small>
    - [swf10_spatial_copy](#example-actionscript-swf10_spatial_copy) — <small><em>Копирование пространственного Transform / Spatial Transform copy</em></small>
    - [swf10_spatial_hit](#example-actionscript-swf10_spatial_hit) — <small><em>Пространственное попадание в форму / Spatial shape point query</em></small>
    - [swf10_mouse_cursor](#example-actionscript-swf10_mouse_cursor) — <small><em>Стандартные запросы курсора / Standard cursor requests</em></small>
    - [swf11_mouse_cursor_data](#example-actionscript-swf11_mouse_cursor_data) — <small><em>Регистрация курсора / Register custom cursor</em></small>
    - [swf11_stage_video_events](#example-actionscript-swf11_stage_video_events) — <small><em>События StageVideo / StageVideo events</em></small>
    - [swf12_enhanced_microphone](#example-actionscript-swf12_enhanced_microphone) — <small><em>Enhanced microphone / Микрофон FP10.3</em></small>
    - [swf11_stage_video_objects](#example-actionscript-swf11_stage_video_objects) — <small><em>Объекты StageVideo / StageVideo objects</em></small>
    - [swf13_gc_hint](#example-actionscript-swf13_gc_hint) — <small><em>Подсказка GC / GC scheduling hint</em></small>
    - [swf13_net_stream_dispose](#example-actionscript-swf13_net_stream_dispose) — <small><em>Освобождение потока / Stream disposal</em></small>
    - [swf13_output_progress](#example-actionscript-swf13_output_progress) — <small><em>Ход записи TCP / TCP output progress</em></small>
    - [swf13_remove_children](#example-actionscript-swf13_remove_children) — <small><em>Удаление диапазона / Child range removal</em></small>
    - [swf13_stage3d](#example-actionscript-swf13_stage3d) — <small><em>Программная Stage3D / Software Stage3D</em></small>
    - [swf13_stage3d_atf](#example-actionscript-swf13_stage3d_atf) — <small><em>Сжатые текстуры ATF / Compressed ATF textures</em></small>
    - [swf13_stage3d_draw](#example-actionscript-swf13_stage3d_draw) — <small><em>Треугольники и текстуры AGAL / AGAL triangles and textures</em></small>
    - [swf13_stage3d_multisample](#example-actionscript-swf13_stage3d_multisample) — <small><em>Многовыборочные backbuffer и RTT / Multisample backbuffer and RTT</em></small>
    - [swf13_zws](#example-actionscript-swf13_zws) — <small><em>Один документ, три контейнера / One document, three containers</em></small>
    - [swf10_multitouch](#example-actionscript-swf10_multitouch) — <small><em>Возможности хоста и режим касаний / Host capabilities and requested touch mode</em></small>
    - [swf10_projective_mesh](#example-actionscript-swf10_projective_mesh) — <small><em>Перспективный bitmap mesh / Projected bitmap mesh</em></small>
    - [swf10_projective_paint](#example-actionscript-swf10_projective_paint) — <small><em>Перспективные заливки / Projective path paint</em></small>
    - [swf10_projective_stroke](#example-actionscript-swf10_projective_stroke) — <small><em>Перспективные обводки / Projective strokes</em></small>
    - [swf10_spatial_input](#example-actionscript-swf10_spatial_input) — <small><em>Реальный пространственный ввод / Actual spatial pointer input</em></small>
    - [swf10_spatial_points](#example-actionscript-swf10_spatial_points) — <small><em>Прямая и обратная проекция координат / Forward and inverse point projection</em></small>
    - [swf10_spatial_render](#example-actionscript-swf10_spatial_render) — <small><em>Пространственная заливка, viewport и маска / Projective solid fill, viewport and mask</em></small>
    - [swf10_spatial_tree](#example-actionscript-swf10_spatial_tree) — <small><em>Пространственная поза и относительная матрица / Spatial pose and relative matrix</em></small>
    - [swf10_text_options](#example-actionscript-swf10_text_options) — <small><em>Константы FTE и версии / FTE constants and versions</em></small>
    - [swf10_touch](#example-actionscript-swf10_touch) — <small><em>Явные контакты TouchEvent / Explicit TouchEvent contacts</em></small>
    - [swf10_string_vectors](#example-actionscript-swf10_string_vectors) — <small><em>Векторы строк и AMF3 / String vectors and AMF3</em></small>
    - [swf10_typed_data](#example-actionscript-swf10_typed_data) — <small><em>Типизированный Vector и граф AMF3 / Typed Vector and AMF3 graph</em></small>
- [debugger](#group-debugger)
  - [inspection](#group-debugger-inspection)
    - [channel_inspection](#example-debugger-channel_inspection) — <small><em>Заморозка очереди и просмотр сообщения</em></small>
    - [resource_snapshots](#example-debugger-resource_snapshots) — <small><em>Объекты, функции и владельцы mutex</em></small>
  - [stops](#group-debugger-stops)
    - [backtrace](#example-debugger-backtrace) — <small><em>JSON-бэктрейс после ошибки VM</em></small>
    - [jit_dump](#example-debugger-jit_dump) — <small><em>ZIP-дамп VM с исходным и JIT-кодом</em></small>
    - [live_variables](#example-debugger-live_variables) — <small><em>Живые аргументы, локальные и регистры</em></small>
    - [resource_debugger](#example-debugger-resource_debugger) — <small><em>Два наблюдателя, claim и продолжение через очередь</em></small>
    - [source_breakpoints](#example-debugger-source_breakpoints) — <small><em>SWF/SWD, breakpoint и строка исходника</em></small>
- [embedding](#group-embedding)
  - [lease_button](#example-embedding-lease_button) — <small><em>Одна кнопка AS3, обработчики C и DisVM / One button, C and DisVM handlers</em></small>
  - [avm2_api_profile](#example-embedding-avm2_api_profile) — <small><em>Профили API до FP24 / API profile through FP24</em></small>
  - [compute_acceleration](#example-embedding-compute_acceleration) — <small><em>Выбор CPU FFT и безопасная копия / CPU FFT and byte transfer</em></small>
  - [cursor_image](#example-embedding-cursor_image) — <small><em>Снимки собственных курсоров / Custom cursor snapshots</em></small>
  - [cursor_state](#example-embedding-cursor_state) — <small><em>Независимые запросы курсора / Independent cursor requests</em></small>
  - [channels](#group-embedding-channels)
    - [channel_cpp98](#example-embedding-channel_cpp98) — <small><em>RAII-владение каналом в C++98</em></small>
    - [channel_values](#example-embedding-channel_values) — <small><em>Копирование и освобождение channel handle</em></small>
    - [channels](#example-embedding-channels) — <small><em>Отправка и получение через FIFO</em></small>
    - [file_channels](#example-embedding-file_channels) — <small><em>Перенос графа через файловый канал</em></small>
    - [hybrid_heartbeat](#example-embedding-hybrid_heartbeat) — <small><em>Раздельные UDP/TCP таймеры и запрос проверки TCP</em></small>
    - [media_parts](#example-embedding-media_parts) — <small><em>Компактное управление, части файлов и live без повторов</em></small>
    - [resource_9p](#example-embedding-resource_9p) — <small><em>Клиентские кадры 9P2000 и чтение файла ресурса</em></small>
    - [resource_broker](#example-embedding-resource_broker) — <small><em>Живой ресурс через TCP-брокер</em></small>
    - [resource_events](#example-embedding-resource_events) — <small><em>Независимые очереди наблюдателей и отзыв сессии</em></small>
    - [resource_files](#example-embedding-resource_files) — <small><em>Файлы операций, частичное чтение и явный owner pump</em></small>
    - [shared_mutex](#example-embedding-shared_mutex) — <small><em>Общая блокировка из разных VM</em></small>
    - [srecords](#example-embedding-srecords) — <small><em>Двоичные теги направлений, порции и файловый обмен</em></small>
  - [functions](#group-embedding-functions)
    - [cpp98_stack](#example-embedding-cpp98_stack) — <small><em>RAII-стек значений и индексы C++98</em></small>
    - [function_parameters](#example-embedding-function_parameters) — <small><em>Параметры AVM1-функции — AS-исходник</em></small>
    - [function_rpc](#example-embedding-function_rpc) — <small><em>Вызовы между потоками, процессами и LAN</em></small>
    - [get_timer](#example-embedding-get_timer) — <small><em>Монотонные часы контекста через getTimer</em></small>
    - [object_methods](#example-embedding-object_methods) — <small><em>Native-метод, receiver и аргументы</em></small>
    - [script_functions](#example-embedding-script_functions) — <small><em>Объявление script-функции — AS-исходник</em></small>
    - [script_methods](#example-embedding-script_methods) — <small><em>Метод объекта и this — AS-исходник</em></small>
    - [timers](#example-embedding-timers) — <small><em>Пробуждение, poll, updateAfterEvent и отмена interval</em></small>
  - [gc](#group-embedding-gc)
    - [cycle_collection](#example-embedding-cycle_collection) — <small><em>Недостижимые циклы — заметка о GC</em></small>
    - [gc](#example-embedding-gc) — <small><em>Pin/unpin объекта и ручная сборка</em></small>
    - [manual_collection](#example-embedding-manual_collection) — <small><em>Безопасные точки ручной GC — заметка</em></small>
    - [mode_tuning](#example-embedding-mode_tuning) — <small><em>Режим и порог сборщика — заметка</em></small>
    - [resurrection](#example-embedding-resurrection) — <small><em>Возврат объекта из финализатора — заметка</em></small>
  - [graphics](#group-embedding-graphics)
    - [binary_text](#example-embedding-binary_text) — <small><em>C90: Base64 и hex / Binary text</em></small>
    - [bitmap_fill](#example-embedding-bitmap_fill) — <small><em>Живой BitmapData как заливка клипа</em></small>
    - [clip_actions](#example-embedding-clip_actions) — <small><em>Load, MouseMove и KeyPress</em></small>
    - [color_matrix_filter](#example-embedding-color_matrix_filter) — <small><em>Изменение RGBA через матрицу цвета</em></small>
    - [cubic_extrema](#example-embedding-cubic_extrema) — <small><em>C89: экстремумы малой кубической Bezier</em></small>
    - [drawing](#example-embedding-drawing) — <small><em>Рисование и host-интеграция — AS-эскиз</em></small>
    - [geometry](#example-embedding-geometry) — <small><em>Point, Matrix и Rectangle — AS-исходник</em></small>
    - [gradients](#example-embedding-gradients) — <small><em>Градиенты, RGB/linearRGB и внутренние focal-позиции</em></small>
    - [graphics_atf](#example-embedding-graphics_atf) — <small><em>C90: импорт raw ATF / Raw ATF decode and upload</em></small>
    - [graphics_atf_queue](#example-embedding-graphics_atf_queue) — <small><em>C90: фоновая очередь ATF / Background ATF queue</em></small>
    - [graphics_buffers](#example-embedding-graphics_buffers) — <small><em>C90: буферы вершин и индексов / Vertex and index buffers</em></small>
    - [graphics_depth](#example-embedding-graphics_depth) — <small><em>C90: D24S8, depth и stencil / D24S8 depth and stencil</em></small>
    - [graphics_draw](#example-embedding-graphics_draw) — <small><em>C90: эталонное рисование треугольников, текстуры и RTT / indexed color and texture draw, RTT</em></small>
    - [graphics_multisample](#example-embedding-graphics_multisample) — <small><em>C90: пробы CPU и resolve / CPU sample storage and resolve</em></small>
    - [graphics_program](#example-embedding-graphics_program) — <small><em>C90: пары AGAL1 / AGAL1 program pairs</em></small>
    - [graphics_mesh](#example-embedding-graphics_mesh) — <small><em>C89: индексы, отсечение и UVT треугольников / Triangle indices, culling and UVT</em></small>
    - [graphics_mesh_draw](#example-embedding-graphics_mesh_draw) — <small><em>C89: текстурный растр треугольников / Textured triangle raster</em></small>
    - [graphics_mesh_project](#example-embedding-graphics_mesh_project) — <small><em>C89: перспектива UVT / UVT projection</em></small>
    - [graphics_mesh_record](#example-embedding-graphics_mesh_record) — <small><em>C++98: независимая запись текстуры и mesh / Detached mesh and texture recording</em></small>
    - [graphics_mesh_transform](#example-embedding-graphics_mesh_transform) — <small><em>C89: affine-снимок mesh / Affine mesh snapshot</em></small>
    - [graphics_path](#example-embedding-graphics_path) — <small><em>C89: декодирование, хранение и winding графического пути / Decode, retain and apply winding</em></small>
    - [graphics_textures](#example-embedding-graphics_textures) — <small><em>C89: хранилище и выборка RGBA8 mip/cube / RGBA8 mip/cube storage and sampling</em></small>
    - [graphics_path_vector](#example-embedding-graphics_path_vector) — <small><em>C++98: живые типизированные векторы пути / Live typed path vectors</em></small>
    - [graphics_triangles](#example-embedding-graphics_triangles) — <small><em>C89: сохраняемые индексированные треугольники / Retained indexed triangles</em></small>
    - [image_codecs](#example-embedding-image_codecs) — <small><em>Разбор SVG, растеризация и PNG</em></small>
    - [image_codecs_loading](#example-embedding-image_codecs_loading) — <small><em>C89: атомарная замена PNG, GC, RGBA и очистка без SDL</em></small>
    - [media](#example-embedding-media) — <small><em>Подключение звука и видео — AS-эскиз</em></small>
    - [microphone_reference](#example-embedding-microphone_reference) — <small><em>C90: опора уже проигранного PCM / Played PCM reference</em></small>
    - [movie_raster_poll](#example-embedding-movie_raster_poll) — <small><em>C90: атомарный вывод сцены с опросом / Atomic polled scene replay</em></small>
    - [movieclip](#example-embedding-movieclip) — <small><em>Бюджеты ticks/ActionCall/init, глубины и отрисовка</em></small>
    - [parallel_render](#example-embedding-parallel_render) — <small><em>Синхронные задания и фоновая очередь кадров</em></small>
    - [pbj_affine_grid](#example-embedding-pbj_affine_grid) — <small><em>C90: аффинная и отображаемая сетка / Affine and mapped PBJ grid</em></small>
    - [pbj_filter](#example-embedding-pbj_filter) — <small><em>C90: геометрия фильтра PBJ / PBJ filter geometry</em></small>
    - [pbj_filter_render](#example-embedding-pbj_filter_render) — <small><em>C90: нативный растровый фильтр PBJ / Native PBJ raster filter</em></small>
    - [pbj_filter_textures](#example-embedding-pbj_filter_textures) — <small><em>C90: дополнительные текстуры PBJ / Additional PBJ filter textures</em></small>
    - [pbj_float](#example-embedding-pbj_float) — <small><em>C90: выполнение float-плана PBJ / PBJ float execution</em></small>
    - [pbj_flow](#example-embedding-pbj_flow) — <small><em>C90: условные ветви PBJ / PBJ conditions</em></small>
    - [pbj_grid](#example-embedding-pbj_grid) — <small><em>C90: исполнение сетки PBJ / PBJ grid execution</em></small>
    - [pbj_info](#example-embedding-pbj_info) — <small><em>C90: типизированные метаданные PBJ / typed PBJ metadata</em></small>
    - [pbj_integer](#example-embedding-pbj_integer) — <small><em>C90: целая арифметика PBJ / PBJ integer arithmetic</em></small>
    - [pbj_math](#example-embedding-pbj_math) — <small><em>C90: конечная математика PBJ / PBJ finite math</em></small>
    - [pbj_matrix](#example-embedding-pbj_matrix) — <small><em>C90: матричная математика PBJ / PBJ matrix math</em></small>
    - [pbj_number](#example-embedding-pbj_number) — <small><em>C90: точные входы signed32 / Exact signed32 inputs</em></small>
    - [pbj_player10](#example-embedding-pbj_player10) — <small><em>C90: явный исторический профиль PBJ / Explicit historical PBJ profile</em></small>
    - [pbj_prepare](#example-embedding-pbj_prepare) — <small><em>C90: отмена подготовки PBJ / PBJ preparation cancellation</em></small>
    - [pbj_records](#example-embedding-pbj_records) — <small><em>C90: каталог записей PBJ / PBJ record directory</em></small>
    - [pbj_rgba](#example-embedding-pbj_rgba) — <small><em>C90: преобразование цвета PBJ / PBJ color conversion</em></small>
    - [pbj_sample_plan](#example-embedding-pbj_sample_plan) — <small><em>C90: текстурный план PBJ / Sampled PBJ plan</em></small>
    - [pbj_shader_layer](#example-embedding-pbj_shader_layer) — <small><em>C++98: независимый слой PBJ / Detached PBJ layer</em></small>
    - [pbj_typed](#example-embedding-pbj_typed) — <small><em>C90: типизированные регистры PBJ / Typed PBJ registers</em></small>
    - [pbj_vector](#example-embedding-pbj_vector) — <small><em>C90: векторная математика PBJ / PBJ vector math</em></small>
    - [projective_paint](#example-embedding-projective_paint) — <small><em>C89: обратная проекция / Inverse projection</em></small>
    - [scene3d_bounds](#example-embedding-scene3d_bounds) — <small><em>C89: пространственные границы сцены / Projected Stage bounds</em></small>
    - [scene3d_clip](#example-embedding-scene3d_clip) — <small><em>C89: поза реального дерева клипов / Native clip tree pose</em></small>
    - [scene3d_clip_rect](#example-embedding-scene3d_clip_rect) — <small><em>C89: однородное отсечение прямоугольника / Homogeneous rectangle clipping</em></small>
    - [scene3d_copy](#example-embedding-scene3d_copy) — <small><em>C89: атомарное копирование позы и цвета / Atomic pose and color copy</em></small>
    - [scene3d_hit](#example-embedding-scene3d_hit) — <small><em>C89: пространственное попадание в форму / Spatial shape point query</em></small>
    - [scene3d_input](#example-embedding-scene3d_input) — <small><em>C89: пространственные координаты указателя / Spatial pointer coordinates</em></small>
    - [scene3d_path](#example-embedding-scene3d_path) — <small><em>C89: перспективный путь заливки / Projective filled path</em></small>
    - [scene3d_path_device](#example-embedding-scene3d_path_device) — <small><em>C89: перспективный путь в координатах устройства / Projective path in device coordinates</em></small>
    - [scene3d_pick](#example-embedding-scene3d_pick) — <small><em>C89: перспектива и обратный выбор плоскости / Perspective and plane picking</em></small>
    - [scene3d_plane](#example-embedding-scene3d_plane) — <small><em>C89: подготовленная проекция и границы плоскости / Prepared plane projection and bounds</em></small>
    - [scene3d_points](#example-embedding-scene3d_points) — <small><em>C89: проекция точки и обратный луч / Point projection and inverse ray</em></small>
    - [scene3d_projection](#example-embedding-scene3d_projection) — <small><em>C89: локальная и ближайшая камера / Local and nearest cameras</em></small>
    - [sound_pcm_extract](#example-embedding-sound_pcm_extract) — <small><em>C89: PCM без VM / PCM conversion without VM</em></small>
    - [sound_sample_data](#example-embedding-sound_sample_data) — <small><em>C89: float32 в S16 / float32 to S16</em></small>
    - [stage_quality](#example-embedding-stage_quality) — <small><em>ToggleQuality и края треугольника LOW/HIGH</em></small>
    - [enhanced_microphone](#example-embedding-enhanced_microphone) — <small><em>C90: согласование микрофона / Capture negotiation</em></small>
    - [stage_video](#example-embedding-stage_video) — <small><em>C90: нативные видеоплоскости / Native video planes</em></small>
    - [stroke_outline](#example-embedding-stroke_outline) — <small><em>C89: покрытие обводки и проекция / Stroke coverage and projection</em></small>
    - [stroke_styles](#example-embedding-stroke_styles) — <small><em>C89: торцы, round/линейные кривые и bounds</em></small>
  - [input](#group-embedding-input)
    - [event_work_budget](#example-embedding-event_work_budget) — <small><em>Общий бюджет события и сохранение опубликованной позиции</em></small>
    - [gesture_dispatch](#example-embedding-gesture_dispatch) — <small><em>Жест преобразуется в C callback мыши</em></small>
    - [gesture_recognizer](#example-embedding-gesture_recognizer) — <small><em>Распознавание tap по событиям касания</em></small>
    - [host_gestures](#example-embedding-host_gestures) — <small><em>Хост событий жестов C90 / C90 gesture-event host</em></small>
    - [input](#example-embedding-input) — <small><em>Правила преобразования tap и swipe</em></small>
    - [input_queue](#example-embedding-input_queue) — <small><em>Очередь ввода и обработка на VM-потоке</em></small>
    - [keyboard](#group-embedding-input-keyboard)
      - [keyboard_listeners](#example-embedding-keyboard_listeners) — <small><em>Слушатели Key, явный выбор клипа и короткие нажатия</em></small>
      - [keyboard_polling](#example-embedding-keyboard_polling) — <small><em>Опрос Key, одновременные клавиши и сброс фокуса</em></small>
      - [selection](#example-embedding-selection) — <small><em>Selection: выбор клипа, уведомления и наблюдатели</em></small>
    - [mixed_input](#example-embedding-mixed_input) — <small><em>Одна очередь Mouse/Key, снимки и отмена пакета</em></small>
    - [mouse](#group-embedding-input-mouse)
      - [mouse_cursor](#example-embedding-mouse_cursor) — <small><em>Запрос видимости курсора без оконного SDK</em></small>
    - [mouse_listeners](#example-embedding-mouse_listeners) — <small><em>Слушатели указателя: касание, движение и отпускание</em></small>
    - [mouse_wheel](#example-embedding-mouse_wheel) — <small><em>Знаковые строки колеса и onMouseWheel</em></small>
    - [touch_input](#example-embedding-touch_input) — <small><em>Явные фазы контакта / Explicit contact phases</em></small>
  - [jit](#group-embedding-jit)
    - [execution_modes](#example-embedding-execution_modes) — <small><em>Режимы исполнения и replay ошибки</em></small>
    - [jit](#example-embedding-jit) — <small><em>Ручной JIT, сравнение с интерпретатором и подготовка ОС</em></small>
    - [jit_debug](#example-embedding-jit_debug) — <small><em>Source map, breakpoint и статистика JIT</em></small>
    - [jit_instances](#example-embedding-jit_instances) — <small><em>Две VM, строгий JIT и вызов после teardown другой VM</em></small>
    - [jit_workers](#example-embedding-jit_workers) — <small><em>Два worker с отдельными VM и JIT</em></small>
  - [objects](#group-embedding-objects)
    - [broadcaster](#example-embedding-broadcaster) — <small><em>Пользовательские события, живой Array и снимок получателей</em></small>
    - [main](#example-embedding-main) — <small><em>Runtime, объект и nativeSum: базовый C-хост</em></small>
    - [objects](#example-embedding-objects) — <small><em>Объекты, свойства и глобальные значения</em></small>
    - [property_resolve](#example-embedding-property_resolve) — <small><em>Ленивое разрешение свойств через __resolve</em></small>
    - [prototypes](#example-embedding-prototypes) — <small><em>Цепочка прототипов и унаследованные поля</em></small>
    - [standard_boolean](#example-embedding-standard_boolean) — <small><em>Boolean как функция и boxed-объект</em></small>
    - [tables_debug](#example-embedding-tables_debug) — <small><em>Именованные поля, индексы и инспекция</em></small>
  - [platform](#group-embedding-platform)
    - [network](#example-embedding-network) — <small><em>Сетевой host bridge — AS-эскиз</em></small>
    - [os_ports](#example-embedding-os_ports) — <small><em>Native-ввод и TCP connect/send/close</em></small>
  - [text](#group-embedding-text)
    - [font_libraries](#example-embedding-font_libraries) — <small><em>Шрифты, shaping и редактируемые контуры</em></small>
    - [standard_text](#example-embedding-standard_text) — <small><em>TextField, default/custom tabs и авторазмер</em></small>
    - [text](#example-embedding-text) — <small><em>Проверка UTF-8 и поиск регулярным выражением</em></small>
    - [text_layout](#example-embedding-text_layout) — <small><em>Строки, default/custom tabs и контуры</em></small>
    - [url_encoding](#example-embedding-url_encoding) — <small><em>URL-функции AS1/AS2, UTF-16 и NUL без потери длины</em></small>
  - [workers](#group-embedding-workers)
    - [worker_channels](#example-embedding-worker_channels) — <small><em>Обмен host↔worker по двум каналам</em></small>
    - [worker_lifecycle](#example-embedding-worker_lifecycle) — <small><em>Отложенный запуск, state и join</em></small>
    - [worker_stop](#example-embedding-worker_stop) — <small><em>Кооперативная остановка группы worker</em></small>
    - [workers](#example-embedding-workers) — <small><em>Native callback в потоке со своей VM</em></small>
- [extending](#group-extending)
  - [callbacks](#group-extending-callbacks)
    - [callable_objects](#example-extending-callable_objects) — <small><em>Вызываемый объект со стеком аргументов</em></small>
    - [lua_style](#example-extending-lua_style) — <small><em>Native add через Lua-подобный API</em></small>
    - [main](#example-extending-main) — <small><em>Регистрация makePoint и возврат объекта</em></small>
    - [meta_call](#example-extending-meta_call) — <small><em>Явный __call — описание тестового сценария</em></small>
    - [native_api](#example-extending-native_api) — <small><em>C89: согласование таблицы нативных функций / Native API negotiation</em></small>
    - [native_functions](#example-extending-native_functions) — <small><em>Вызов функции хоста — AS-эскиз</em></small>
    - [stack_c](#example-extending-stack_c) — <small><em>Стековый C callback и один результат</em></small>
  - [integration](#group-extending-integration)
    - [channel_worker](#example-extending-channel_worker) — <small><em>Worker с удерживаемым channel handle</em></small>
    - [drawing](#example-extending-drawing) — <small><em>Drawing bridge расширения — AS-эскиз</em></small>
    - [media](#example-extending-media) — <small><em>Медиа bridge расширения — AS-эскиз</em></small>
    - [movieclip](#example-extending-movieclip) — <small><em>MovieClip в расширении — AS-эскиз</em></small>
    - [network](#example-extending-network) — <small><em>Сетевое расширение — AS-эскиз</em></small>
    - [prototypes](#example-extending-prototypes) — <small><em>Native-объекты на прототипах — заметка</em></small>
    - [sqlite](#example-extending-sqlite) — <small><em>SQLite в памяти и целочисленный запрос</em></small>
- [frontends](#group-frontends)
  - [devices](#group-frontends-devices)
    - [linux_fb](#example-frontends-linux_fb) — <small><em>fbdev, evdev/mousedev и MMAP V4L2</em></small>
  - [memory](#group-frontends-memory)
    - [headless](#example-frontends-headless) — <small><em>Кадр и ввод без оконного SDK</em></small>
  - [windows](#group-frontends-windows)
    - [clutter3d](#example-frontends-clutter3d) — <small><em>Текстура и касания в Clutter/Cogl из выбранного Git</em></small>
    - [gtk3](#example-frontends-gtk3) — <small><em>GTK3: RGBA DrawingArea и масштабируемый ввод</em></small>
    - [qt5](#example-frontends-qt5) — <small><em>Qt5: QWidget, QImage и нативный цикл</em></small>
    - [sdl](#example-frontends-sdl) — <small><em>SDL2: streaming RGBA, мышь и первое касание</em></small>
- [multimedia](#group-multimedia)
  - [bridges](#group-multimedia-bridges)
    - [alsa_output](#example-multimedia-alsa_output) — <small><em>Linux ALSA: PCM-устройство и StopSounds</em></small>
    - [audio_channels](#example-multimedia-audio_channels) — <small><em>Регистрация PCM-выхода и остановка через AVM1</em></small>
    - [custom_audio_bridge](#example-multimedia-custom_audio_bridge) — <small><em>Свой источник PCM через stdio</em></small>
    - [custom_video_output](#example-multimedia-custom_video_output) — <small><em>Свой вывод RGBA в реальный PPM файл</em></small>
    - [microphone_spectral](#example-multimedia-microphone_spectral) — <small><em>FFT: пятая полоса в третью, офлайн-преобразование PCM</em></small>
    - [stop_binding](#example-multimedia-stop_binding) — <small><em>Остановка подготовленного звука через stopAllSounds</em></small>
  - [decoding](#group-multimedia-decoding)
    - [ffmpeg_decode](#example-multimedia-ffmpeg_decode) — <small><em>FFmpeg: декодирование файлов и явная камера</em></small>
    - [swf_audio](#example-multimedia-swf_audio) — <small><em>DefineSound/StartSound: ресурсы, события и экспорт PCM</em></small>
    - [swf_mp3](#example-multimedia-swf_mp3) — <small><em>MP3 StartSound/stream в native FILE после VM teardown</em></small>
    - [swf_stream](#example-multimedia-swf_stream) — <small><em>Потоковый SWF PCM: блоки, native курсор и FILE после VM teardown</em></small>
    - [swf_stream_adpcm](#example-multimedia-swf_stream_adpcm) — <small><em>Неполный ADPCM: явные длины, native PCM и ranges после VM teardown</em></small>
    - [swf_stream_mix](#example-multimedia-swf_stream_mix) — <small><em>Потоковый PCM, queued-ID, tail-pump, FIFO-счётчик и retry</em></small>
    - [swf_stream_mp3](#example-multimedia-swf_stream_mp3) — <small><em>MP3-префиксы, проверка и экспорт PCM после уничтожения VM</em></small>
  - [devices](#group-multimedia-devices)
    - [system_devices](#example-multimedia-system_devices) — <small><em>Свой опрос устройств через Linux evdev</em></small>
  - [mixing](#group-multimedia-mixing)
    - [swf_audio_queue](#example-multimedia-swf_audio_queue) — <small><em>Сменная FIFO PCM, повтор записи, часы потребления и SDL2</em></small>
    - [swf_event_mixer](#example-multimedia-swf_event_mixer) — <small><em>StartSound-микшер: manual/timeline, 48 kHz stereo и stop</em></small>
    - [swf_mix](#example-multimedia-swf_mix) — <small><em>Два голоса в PCM-файл; StopSounds через interpreter/JIT</em></small>
    - [swf_polyphony](#example-multimedia-swf_polyphony) — <small><em>Несколько голосов, no-multiple и stop по ресурсу</em></small>
    - [swf_queued_identity](#example-multimedia-swf_queued_identity) — <small><em>NoMultiple до конца FIFO, write retry и управление после VM teardown</em></small>
    - [swf_voice_reuse](#example-multimedia-swf_voice_reuse) — <small><em>Шаблон PCM, clone/seek и два воспроизведения после VM teardown</em></small>
  - [speech](#group-multimedia-speech)
    - [speech_android](#example-multimedia-speech_android) — <small><em>Android: Context, permissions, JNI и речевые службы</em></small>
    - [speech_macos](#example-multimedia-speech_macos) — <small><em>macOS: реальные speech и microphone permissions</em></small>
    - [speech_stt](#example-multimedia-speech_stt) — <small><em>Системный STT: разрешения и захват настоящей речи</em></small>
    - [speech_tts](#example-multimedia-speech_tts) — <small><em>Системный TTS: подготовка голоса и реальная речь</em></small>
- [player](#group-player)
  - [animation_audio](#example-player-animation_audio) — <small><em>Три SWF: анимация, клавиши/мышь и PCM/ADPCM в interpreter/JIT</em></small>
  - [async_loading](#example-player-async_loading) — <small><em>Timeline/timers во время HTTP/TLS, безопасная доставка и C/AS пример</em></small>
  - [background_loading](#example-player-background_loading) — <small><em>Worker fetch, отмена и native события без VM в потоке</em></small>
  - [configured_host](#example-player-configured_host) — <small><em>Запуск C89 через структуру без CLI-парсера</em></small>
  - [embedded_movie](#example-player-embedded_movie) — <small><em>SWF в исполняемом файле без runtime-файла</em></small>
  - [frame_capture](#example-player-frame_capture) — <small><em>C89: RGBA/PPM, bounded кадры ресурсов и owner control</em></small>
  - [frame_parts](#example-player-frame_parts) — <small><em>Кадры SWF, FILE/LIVE и адаптация частей по обратной связи</em></small>
  - [image_loading](#example-player-image_loading) — <small><em>PNG/GIF/JPEG, URL/embedded старт и image-to-SWF reload</em></small>
  - [loading](#example-player-loading) — <small><em>Встроенный старт, дочерний SWF и form-переменные</em></small>
  - [muted_stream](#example-player-muted_stream) — <small><em>Корневой PCM stream без звука: явный импорт, C89 и GC</em></small>
  - [monitored_loading](#example-player-monitored_loading) — <small><em>Owner callbacks, общий дедлайн и отмена старта из C</em></small>
  - [pcm_stream](#example-player-pcm_stream) — <small><em>PCM/ADPCM stream: headers, цвет и тон через одну SDL очередь</em></small>
  - [playback_control](#example-player-playback_control) — <small><em>C89: пауза, шаг, продолжение и STOP для file/embedded/HTTP</em></small>
  - [playback_mailbox](#example-player-playback_mailbox) — <small><em>C89: OS-поток контроллера, подтверждённые шаги и копии без VM-указателей</em></small>
  - [redirect_loading](#example-player-redirect_loading) — <small><em>Ограниченные redirects и конечные root/child/form origin через C API</em></small>
  - [socket_loading](#example-player-socket_loading) — <small><em>HTTP через POSIX/Winsock без libcurl</em></small>
  - [unload_loading](#example-player-unload_loading) — <small><em>Очистка child, отмена поддерева, сохранение peer и новая загрузка</em></small>
  - [wheel_cursor](#example-player-wheel_cursor) — <small><em>Остановленный SWF8: колесо в trace и нативный Mouse.hide/show</em></small>
- [Сборка, типы примеров и чтение API](#using-examples)
- [Глоссарий — алфавитный список всех примеров](#glossary)

<a id="using-examples"></a>
## Сборка, типы примеров и чтение API

Основные группы соответствуют подпапкам `actionscript/`, `debugger/`,
`embedding/`, `extending/`, `frontends/`, `multimedia/`, `player/`. Тематические подгруппы ниже объединяют одну идею;
имя подгруппы занимает своё алфавитное место, а её примеры также отсортированы.
Тематические группы обычно сохраняют пути и CMake-имена; перенос frontend-хоста явно отмечен выше. Например, например, подгруппа
`embedding/jit` в каталоге объединяет `jit/`, `jit_debug/`, `jit_instances/` и
`jit_workers/`. Вспомогательные headers и сопровождающие AS-файлы описываются
в составе своего примера, а не выдаются за самостоятельные программы.

У каждого пункта указаны тип, исходники, назначение и ссылка на локальный README.
**C/C++** означает наличие main, но доступность возможностей зависит от DEFS.
**ActionScript** требует внешнего компилятора в SWF/AVM1; текст .as не передаётся
FlashVM как программа. **Заметка** не имеет самостоятельного исполняемого файла.
Исторические эскизы не являются подтверждением полноты соответствующей подсистемы.
Точные контракты смотрите по ссылкам API и текущему [роудмапу](../doc/ROADMAP.md).

```sh
cmake -S . -B build-examples -DFVM_DEFS_FILE=cmake/profiles/minimal.defs \
  -DFVM_BUILD_EXAMPLES=ON -DFVM_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-examples --parallel
ctest --test-dir build-examples -R flashvm_examples_ --output-on-failure
```

Для графики выберите профиль с AGG/Cairo; minimal отключает графические backend.
OS_PORTS, JIT, codecs и SQLite также зависят от профиля. Некоторые программы
пишут файлы или открывают соединения: перед запуском читайте их README.
CMake-цель получается из пути: `embedding/jit/main.c` →
`flashvm_examples_embedding_jit_main`; соответствующее имя также используется
CTest. Программы запускайте из выбранного рабочего каталога, чтобы явно
контролировать размещение создаваемых файлов.

В README каждого примера есть список непосредственно используемых C API
со ссылками на публичные декларации и файлы руководства. Для AS/заметок
отдельно указаны демонстрируемые script API или связанные C API: эти списки
не означают, что в папке присутствует выполняющий их main.

English: this catalog covers every example folder and standalone ActionScript
sample. Groups match the existing directories; conceptual subgroups and entries
are alphabetically sorted. Each entry distinguishes executable C/C++, external-
compiler ActionScript and documentation-only notes. Per-example README files
link demonstrated API functions to public headers and feature guides.

<a id="group-actionscript"></a>
## actionscript

<a id="group-actionscript-language"></a>
### language

<a id="example-actionscript-error-as"></a>
#### error.as

**Тип:** ActionScript — исходник для внешнего AVM1-компилятора. **README:** [actionscript/error.md](actionscript/error.md).

Показывает создание Error, throw, проверку instanceof в catch и выполнение finally. Полезен для понимания обработки ошибки на уровне AS1/AS2; исполняемая проверка соответствующего байткода находится в tests/actionscript_error.cpp.

**Файлы:** [error.as](actionscript/error.as).

[К оглавлению](#оглавление).

<a id="example-actionscript-parsing-as"></a>
#### parsing.as

**Тип:** ActionScript — исходник для внешнего AVM1-компилятора. **README:** [actionscript/parsing.md](actionscript/parsing.md).

Сравнивает parseInt с автоматическим и явным основанием и parseFloat с числовым префиксом. Примеры 0777, шестнадцатеричного 3E8 и строки с единицами показывают, почему основание и границы числового префикса важны.

**Файлы:** [parsing.as](actionscript/parsing.as).

[К оглавлению](#оглавление).

<a id="example-actionscript-string-as"></a>
#### string.as

**Тип:** ActionScript — исходник для внешнего AVM1-компилятора. **README:** [actionscript/string.md](actionscript/string.md).

Показывает String.length, substring, indexOf, charCodeAt и fromCharCode на смешанной латинице, кириллице и emoji. Позволяет отличить число кодовых единиц UTF-16 от числа видимых символов; это исходник для внешнего AVM1-компилятора.

**Файлы:** [string.as](actionscript/string.as).

[К оглавлению](#оглавление).

<a id="group-actionscript-resources"></a>
### resources

<a id="example-actionscript-file_channels-as"></a>
#### file_channels.as

**Тип:** ActionScript — исходник для внешнего AVM1-компилятора. **README:** [actionscript/file_channels.md](actionscript/file_channels.md).

Сохраняет циклический граф объектов в файловый канал, закрывает его и читает граф обратно. Различает receive и recv на EOF и описывает режим добавления; расширения устанавливает приложение через [fvm_extensions_install](../include/flashvm/extensions.h#L19).

**Файлы:** [file_channels.as](actionscript/file_channels.as).

[К оглавлению](#оглавление).

<a id="example-actionscript-gc_workers_channels-as"></a>
#### gc_workers_channels.as

**Тип:** ActionScript — исходник для внешнего AVM1-компилятора. **README:** [actionscript/gc_workers_channels.md](actionscript/gc_workers_channels.md).

Связывает именованную worker-функцию, отложенный запуск, передачу сообщения по общему каналу и join. После завершения убирает ссылку на worker и вызывает GC; демонстрирует координацию ресурсов между изолированными VM.

**Файлы:** [gc_workers_channels.as](actionscript/gc_workers_channels.as).

[К оглавлению](#оглавление).

<a id="example-actionscript-resource_exceptions-as"></a>
#### resource_exceptions.as

**Тип:** ActionScript — исходник для внешнего AVM1-компилятора. **README:** [actionscript/resource_exceptions.md](actionscript/resource_exceptions.md).

Использует try/catch/finally для захвата и гарантированного освобождения mutex. В catch рассматривает структурированные поля ресурсной ошибки, включая транспорт и путь; подходит как шаблон очистки после отказа операции.

**Файлы:** [resource_exceptions.as](actionscript/resource_exceptions.as).

[К оглавлению](#оглавление).

<a id="example-actionscript-shared_mutex-as"></a>
#### shared_mutex.as

**Тип:** ActionScript — исходник для внешнего AVM1-компилятора. **README:** [actionscript/shared_mutex.md](actionscript/shared_mutex.md).

Передаёт worker-потоку объект с mutex и каналом. Рабочая функция захватывает общий ресурс, отправляет сообщение и освобождает его; показывает различие общей идентичности ресурса и копирования обычного графа.

**Файлы:** [shared_mutex.as](actionscript/shared_mutex.as).

[К оглавлению](#оглавление).

<a id="example-actionscript-sprite_resources-as"></a>
#### sprite_resources.as

**Тип:** ActionScript — исходник для внешнего AVM1-компилятора. **README:** [actionscript/sprite_resources.md](actionscript/sprite_resources.md).

Создаёт два независимых экземпляра экспортированного спрайта Hero и обращается к его таймлайну. Требует заранее загруженного SWF с ExportAssets и меткой second; показывает использование ресурсов документа, а не создание спрайта из пустого объекта.

**Файлы:** [sprite_resources.as](actionscript/sprite_resources.as).

[К оглавлению](#оглавление).

<a id="group-actionscript-swf10"></a>
### swf10

<a id="example-actionscript-swf10_api_profile"></a>
#### swf10_api_profile

**README:** [EN](actionscript/swf10_api_profile/README.md) / [RU](actionscript/swf10_api_profile/README.ru.md).

[ProfileReflectionMovie.as](actionscript/swf10_api_profile/ProfileReflectionMovie.as), [API guide](../doc/AVM2_API_PROFILE.md) / [RU](../doc/AVM2_API_PROFILE.ru.md).

<a id="example-actionscript-swf10_attached_projection"></a>

#### swf10_attached_projection

**README:** [EN](actionscript/swf10_attached_projection/README.md) / [RU](actionscript/swf10_attached_projection/README.ru.md).

Раздельные камеры Stage/корня, копия источника и две живые обёртки. Separate Stage/root cameras, copied assignment and two live proxies.

[ProjectionTutorial.as](actionscript/swf10_attached_projection/ProjectionTutorial.as), [Transform.perspectiveProjection](../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) / [RU](../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md).

<a id="example-actionscript-swf10_avc_playback"></a>
#### swf10_avc_playback

**README:** [EN](actionscript/swf10_avc_playback/README.md) / [RU](actionscript/swf10_avc_playback/README.ru.md).

Порционная доставка FLV, декодирование B-кадров и показ по PTS. Progressive FLV delivery, B-frame decode and presentation by PTS.

[AVCPlaybackMovie.as](actionscript/swf10_avc_playback/AVCPlaybackMovie.as) · [AVC guide](../doc/FLV_AVC_PLAYBACK.md) / [RU](../doc/FLV_AVC_PLAYBACK.ru.md).

<a id="example-actionscript-swf10_content_element"></a>
#### swf10_content_element

**README:** [EN](actionscript/swf10_content_element/README.md) / [RU](actionscript/swf10_content_element/README.ru.md).

Элементы текста и графики, блокировка стиля, редактирование в UTF-16 и типизированное удержание. Text and graphic leaves, style locking, UTF-16 editing and typed retention.

[ContentElementMovie.as](actionscript/swf10_content_element/ContentElementMovie.as) · [ContentElement, TextElement.replaceText, GraphicElement, Vector.<ContentElement>](../doc/AVM2_SWF10_CONTENT_ELEMENT.md) / [RU](../doc/AVM2_SWF10_CONTENT_ELEMENT.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_draw_graphics_data"></a>
#### swf10_draw_graphics_data

**Тип / Type:** AS3, SWF 10, запускаемый через ASC и FlashVM / runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_draw_graphics_data/README.md) / [RU](actionscript/swf10_draw_graphics_data/README.ru.md).

Пакетное рисование пути и mesh с независимыми заливками. Batch drawing a path and mesh with independent fills.

[DrawGraphicsDataTutorial.as](actionscript/swf10_draw_graphics_data/DrawGraphicsDataTutorial.as), [API](../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.md) / [RU](../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_element_format"></a>
#### swf10_element_format

**README:** [EN](actionscript/swf10_element_format/README.md) / [RU](actionscript/swf10_element_format/README.ru.md).

Настройка 17 полей, блокировка и независимые копии формата. Configure 17 fields, lock and clone the format.

[ElementFormatMovie.as](actionscript/swf10_element_format/ElementFormatMovie.as) · [ElementFormat, locked, clone](../doc/AVM2_SWF10_ELEMENT_FORMAT.md) / [RU](../doc/AVM2_SWF10_ELEMENT_FORMAT.ru.md).

<a id="example-actionscript-swf10_font4"></a>
#### swf10_font4

**README:** [EN](actionscript/swf10_font4/README.md) / [RU](actionscript/swf10_font4/README.ru.md).

Проверка надписи после GC и привязка шрифта через SymbolClass. Bind a CFF face with SymbolClass and test a caption after GC.

[Font4Movie.as](actionscript/swf10_font4/Font4Movie.as) · [Font.registerFont, enumerateFonts, hasGlyphs, FontType.EMBEDDED_CFF](../doc/AVM2_SWF10_FONT4.md) / [RU](../doc/AVM2_SWF10_FONT4.ru.md) · [fvm_swf_font4_open](../doc/FVM_SWF_FONT4_OPEN.md) / [RU](../doc/FVM_SWF_FONT4_OPEN.ru.md).

<a id="example-actionscript-swf10_font_description"></a>
#### swf10_font_description

**README:** [EN](actionscript/swf10_font_description/README.md) / [RU](actionscript/swf10_font_description/README.ru.md).

Настройка и блокировка шаблона, изменение отдельной копии. Lock a template and edit a separate copy.

[FontRequestMovie.as](actionscript/swf10_font_description/FontRequestMovie.as) · [FontDescription, locked, clone, isFontCompatible](../doc/AVM2_SWF10_FONT_DESCRIPTION.md) / [RU](../doc/AVM2_SWF10_FONT_DESCRIPTION.ru.md).

<a id="example-actionscript-swf10_font_metrics"></a>
#### swf10_font_metrics

**README:** [EN](actionscript/swf10_font_metrics/README.md) / [RU](actionscript/swf10_font_metrics/README.ru.md).

Измерение проектных метрик встроенных и зарегистрированных шрифтов; независимые снимки. Measure embedded and host-registered font design metrics; independent snapshots.

[FontMetricsMovie.as](actionscript/swf10_font_metrics/FontMetricsMovie.as) · [DeviceMetricsMovie.as](actionscript/swf10_font_metrics/DeviceMetricsMovie.as) · [FontMetrics](../doc/AVM2_SWF10_FONT_METRICS.md) / [RU](../doc/AVM2_SWF10_FONT_METRICS.ru.md) · [getFontMetrics](../doc/AVM2_ELEMENT_FORMAT_GET_FONT_METRICS.md) / [RU](../doc/AVM2_ELEMENT_FORMAT_GET_FONT_METRICS.ru.md) · [Native line composition](../doc/AVM2_FTE_LINE_LAYOUT.md) / [RU](../doc/AVM2_FTE_LINE_LAYOUT.ru.md) · [TextLine display](../doc/AVM2_SWF10_TEXT_LINE.md) / [RU](../doc/AVM2_SWF10_TEXT_LINE.ru.md) · [FTE atoms and validity](../doc/AVM2_FTE_ATOMS.md) / [RU](../doc/AVM2_FTE_ATOMS.ru.md) · [TextBlock navigation](../doc/AVM2_FTE_BOUNDARY.md) / [RU](../doc/AVM2_FTE_BOUNDARY.ru.md) · [Homogeneous group layout](../doc/AVM2_FTE_GROUP_LAYOUT.md) / [RU](../doc/AVM2_FTE_GROUP_LAYOUT.ru.md) · [Mixed faces](../doc/AVM2_FTE_MIXED_FACES.md) / [RU](../doc/AVM2_FTE_MIXED_FACES.ru.md) · [Aligned tab stops](../doc/AVM2_FTE_START_TABS.md) / [RU](../doc/AVM2_FTE_START_TABS.ru.md).

<a id="example-actionscript-swf10_geometry"></a>
#### swf10_geometry

**Тип / Type:** AS3, SWF 10, запускаемый через ASC и FlashVM / runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_geometry/README.md) / [RU](actionscript/swf10_geometry/README.ru.md).

Композиция, декомпозиция, обратная матрица и проекция дробной точки автономной камерой. Compose, decompose, invert and project a fractional point with a standalone camera.
[GeometryTutorial.as](actionscript/swf10_geometry/GeometryTutorial.as), [API guide](../doc/AVM2_SWF10_GEOMETRY.md) / [RU](../doc/AVM2_SWF10_GEOMETRY.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_host_gestures"></a>
#### swf10_host_gestures

Шесть событий распознанных жестов, проекция, вектор возможностей и общая FIFO. Six recognized gesture events, projection, capabilities and shared FIFO.

**README:** [EN](actionscript/swf10_host_gestures/README.md) / [RU](actionscript/swf10_host_gestures/README.ru.md).

[HostGestureMovie.as](actionscript/swf10_host_gestures/HostGestureMovie.as) · [API EN](../doc/AVM2_GESTURE_EVENTS.md) / [RU](../doc/AVM2_GESTURE_EVENTS.ru.md).

<a id="example-actionscript-swf10_gesture_events"></a>

#### swf10_gesture_events

Нативные классы жестов, две точки и распространение по сцене.
Native gesture event classes, two locations and display-path delivery.

**README:** [EN](actionscript/swf10_gesture_events/README.md) / [RU](actionscript/swf10_gesture_events/README.ru.md).

[GestureMovie.as](actionscript/swf10_gesture_events/GestureMovie.as) · [Gesture events API](../doc/AVM2_GESTURE_EVENTS.md) / [RU](../doc/AVM2_GESTURE_EVENTS.ru.md).

<a id="example-actionscript-swf10_graphics_bitmap_fill"></a>
#### swf10_graphics_bitmap_fill

**Тип / Type:** AS3, SWF 10, запускаемый через ASC и FlashVM / runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_graphics_bitmap_fill/README.md) / [RU](actionscript/swf10_graphics_bitmap_fill/README.ru.md).

Живые пиксели и копия матрицы в bitmap-заливке пакета. Live pixels and copied matrix in the bitmap batch paint.

[GraphicsBitmapFillTutorial.as](actionscript/swf10_graphics_bitmap_fill/GraphicsBitmapFillTutorial.as), [API](../doc/AVM2_SWF10_GRAPHICS_BITMAP_FILL.md) / [RU](../doc/AVM2_SWF10_GRAPHICS_BITMAP_FILL.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_graphics_data"></a>
#### swf10_graphics_data

**Тип / Type:** AS3, SWF 10, запускаемый через ASC и FlashVM / runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_graphics_data/README.md) / [RU](actionscript/swf10_graphics_data/README.ru.md).

Типизированные записи треугольников и заливки, живые векторы, отрисовка через существующий API. Typed triangle and fill records, live vectors, drawing through the existing API.

[GraphicsDataTutorial.as](actionscript/swf10_graphics_data/GraphicsDataTutorial.as), [API](../doc/AVM2_SWF10_GRAPHICS_DATA.md) / [RU](../doc/AVM2_SWF10_GRAPHICS_DATA.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_graphics_gradient_fill"></a>
#### swf10_graphics_gradient_fill

**README:** [EN](actionscript/swf10_graphics_gradient_fill/README.md) / [RU](actionscript/swf10_graphics_gradient_fill/README.ru.md).

Живая запись градиента и независимая копия стиля. / Live gradient record and independent retained paint.

[GraphicsGradientFillTutorial.as](actionscript/swf10_graphics_gradient_fill/GraphicsGradientFillTutorial.as), [API](../doc/AVM2_SWF10_GRAPHICS_GRADIENT_FILL.md) / [RU](../doc/AVM2_SWF10_GRAPHICS_GRADIENT_FILL.ru.md).

<a id="example-actionscript-swf10_graphics_options"></a>
#### swf10_graphics_options

**Тип / Type:** AS3, SWF 10, запускаемый через ASC и FlashVM / runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_graphics_options/README.md) / [RU](actionscript/swf10_graphics_options/README.ru.md).

Именованные селекторы, рефлективное имя класса, нативные пути и треугольники. Named selectors, reflective class lookup, native paths and triangles.

[GraphicsOptionsTutorial.as](actionscript/swf10_graphics_options/GraphicsOptionsTutorial.as), [API](../doc/AVM2_SWF10_GRAPHICS_OPTIONS.md) / [RU](../doc/AVM2_SWF10_GRAPHICS_OPTIONS.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_graphics_path"></a>
#### swf10_graphics_path

**Тип / Type:** AS3, SWF 10, запускаемый через ASC и FlashVM / runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_graphics_path/README.md) / [RU](actionscript/swf10_graphics_path/README.ru.md).

Вложенные контуры с evenOdd и nonZero, точное попадание. Nested contours with evenOdd and nonZero, precise hit testing.

[GraphicsPathTutorial.as](actionscript/swf10_graphics_path/GraphicsPathTutorial.as), [API](../doc/AVM2_GRAPHICS_DRAWPATH.md) / [RU](../doc/AVM2_GRAPHICS_DRAWPATH.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_graphics_path_object"></a>
#### swf10_graphics_path_object

**Тип / Type:** AS3, SWF 10, запускаемый через ASC и FlashVM / runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_graphics_path_object/README.md) / [RU](actionscript/swf10_graphics_path_object/README.ru.md).

Живые векторы двух объектов GraphicsPath, редактирование и отображение. Live vectors shared by two GraphicsPath objects, editing and drawing.

[GraphicsPathObjectTutorial.as](actionscript/swf10_graphics_path_object/GraphicsPathObjectTutorial.as), [API](../doc/AVM2_SWF10_GRAPHICS_PATH_OBJECT.md) / [RU](../doc/AVM2_SWF10_GRAPHICS_PATH_OBJECT.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_graphics_shader_fill"></a>
#### swf10_graphics_shader_fill

Shader-заливка и обводка / Shader fill and stroke.

**README:** [EN](actionscript/swf10_graphics_shader_fill/README.md) / [RU](actionscript/swf10_graphics_shader_fill/README.ru.md).

[GraphicsShaderFillMovie.as](actionscript/swf10_graphics_shader_fill/GraphicsShaderFillMovie.as) · [API](../doc/AVM2_SWF10_GRAPHICS_SHADER_FILL.md) / [RU](../doc/AVM2_SWF10_GRAPHICS_SHADER_FILL.ru.md).

<a id="example-actionscript-swf10_graphics_stroke"></a>
#### swf10_graphics_stroke

**Тип / Type:** AS3, SWF 10, запускаемый через ASC и FlashVM / runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_graphics_stroke/README.md) / [RU](actionscript/swf10_graphics_stroke/README.ru.md).

Повторно используемая запись линии, изменение толщины и цвета без изменения прежних путей. Reuse an editable stroke record; change width and color without changing earlier paths.

[GraphicsStrokeTutorial.as](actionscript/swf10_graphics_stroke/GraphicsStrokeTutorial.as), [API](../doc/AVM2_SWF10_GRAPHICS_STROKE.md) / [RU](../doc/AVM2_SWF10_GRAPHICS_STROKE.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_graphics_triangles"></a>
#### swf10_graphics_triangles

**Тип / Type:** AS3, SWF 10, запускаемый через ASC и FlashVM / runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_graphics_triangles/README.md) / [RU](actionscript/swf10_graphics_triangles/README.ru.md).

Индексированные треугольники, локальный отбор по обходу и независимость от массивов. Indexed triangles, local orientation culling, independent numeric geometry.

[GraphicsTrianglesTutorial.as](actionscript/swf10_graphics_triangles/GraphicsTrianglesTutorial.as), [API](../doc/AVM2_GRAPHICS_DRAWTRIANGLES.md) / [RU](../doc/AVM2_GRAPHICS_DRAWTRIANGLES.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_group_element"></a>
#### swf10_group_element

**README:** [EN](actionscript/swf10_group_element/README.md) / [RU](actionscript/swf10_group_element/README.ru.md).

Группировка и редактирование текста и встроенной графики с сохранением идентичности и GC. Compose and edit text and inline graphics while retaining identity and GC edges.

[GroupElementMovie.as](actionscript/swf10_group_element/GroupElementMovie.as) · [GroupElement](../doc/AVM2_SWF10_GROUP_ELEMENT.md) / [RU](../doc/AVM2_SWF10_GROUP_ELEMENT.ru.md).

<a id="example-actionscript-swf10_shader_async"></a>
#### swf10_shader_async

**Тип / Type:** SWF/AS3 из исходников / source-built SWF/AS3.
**README:** [EN](actionscript/swf10_shader_async/README.md) / [RU](actionscript/swf10_shader_async/README.ru.md).

Порции владельца, GC, отмена и завершение ShaderJob. Owner slices, GC, cancellation and ShaderJob completion.

[ShaderAsyncMovie.as](actionscript/swf10_shader_async/ShaderAsyncMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_JOB.md) / [RU](../doc/AVM2_SWF10_SHADER_JOB.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_bitmap"></a>
#### swf10_shader_bitmap

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_bitmap/README.md) / [RU](actionscript/swf10_shader_bitmap/README.ru.md).

Формирует PBJ и выводит ShaderJob в прозрачный и непрозрачный растр. Builds PBJ and runs ShaderJob into transparent and opaque bitmaps.

[ShaderBitmapMovie.as](actionscript/swf10_shader_bitmap/ShaderBitmapMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_JOB.md) / [RU](../doc/AVM2_SWF10_SHADER_JOB.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_control"></a>
#### swf10_shader_control

**Тип / Type:** исполняемый / runnable AS3.
**README:** [EN](actionscript/swf10_shader_control/README.md) / [RU](actionscript/swf10_shader_control/README.ru.md).

Исторические IF/SELECT и обнуление выхода / Historical IF/SELECT and output initialization.

[ShaderControlMovie.as](actionscript/swf10_shader_control/ShaderControlMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_JOB.md) / [RU](../doc/AVM2_SWF10_SHADER_JOB.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_data"></a>
#### swf10_shader_data

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_data/README.md) / [RU](actionscript/swf10_shader_data/README.ru.md).

Формирует PBJ в ByteArray и читает управляемые параметры и текстуры. Builds PBJ in ByteArray and reads managed register and texture descriptors.

[ShaderDataMovie.as](actionscript/swf10_shader_data/ShaderDataMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_DATA.md) / [RU](../doc/AVM2_SWF10_SHADER_DATA.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_declarations"></a>
#### swf10_shader_declarations

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_declarations/README.md) / [RU](actionscript/swf10_shader_declarations/README.ru.md).

Проверяет все 256 квалификаторов, выбор последнего выхода и откат при отказе. Tests all 256 qualifiers, last output selection and rollback on rejection.

[ShaderDeclarationsMovie.as](actionscript/swf10_shader_declarations/ShaderDeclarationsMovie.as) · [API EN](../doc/FVM_PBJ_LAST_OUTPUT.md) / [RU](../doc/FVM_PBJ_LAST_OUTPUT.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_event"></a>
#### swf10_shader_event

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_event/README.md) / [RU](actionscript/swf10_shader_event/README.ru.md).

Создаёт ShaderEvent, проверяет тип данных, клонирование, GC и доставку на ShaderJob. Constructs ShaderEvent and tests payload types, cloning, GC and dispatch on ShaderJob.

[ShaderEventMovie.as](actionscript/swf10_shader_event/ShaderEventMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_EVENT.md) / [RU](../doc/AVM2_SWF10_SHADER_EVENT.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_filter"></a>
#### swf10_shader_filter

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_filter/README.md) / [RU](actionscript/swf10_shader_filter/README.ru.md).

Проверяет свойства и границы ShaderFilter. Checks ShaderFilter properties and bounds.

[ShaderFilterMovie.as](actionscript/swf10_shader_filter/ShaderFilterMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_FILTER.md) / [RU](../doc/AVM2_SWF10_SHADER_FILTER.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_filter_apply"></a>
#### swf10_shader_filter_apply

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_filter_apply/README.md) / [RU](actionscript/swf10_shader_filter_apply/README.ru.md).

Применяет фильтр PBJ к растру с расширением области, обрезкой и на месте. Applies PBJ filter with signed output extensions, clipping and in-place output.

[ShaderFilterApplyMovie.as](actionscript/swf10_shader_filter_apply/ShaderFilterApplyMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_FILTER.md) / [RU](../doc/AVM2_SWF10_SHADER_FILTER.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_filter_layer"></a>
#### swf10_shader_filter_layer

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_filter_layer/README.md) / [RU](actionscript/swf10_shader_filter_layer/README.ru.md).

Проверяет присваивание фильтра сцене, независимые getter, порядок, выборку и GC. Checks scene assignment, independent getters, filter order, source sampling and GC.

[ShaderFilterLayerMovie.as](actionscript/swf10_shader_filter_layer/ShaderFilterLayerMovie.as) · [API EN](../doc/PBJ_SHADER_LAYER.md) / [RU](../doc/PBJ_SHADER_LAYER.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_filter_layer_textures"></a>
#### swf10_shader_filter_layer_textures

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_filter_layer_textures/README.md) / [RU](actionscript/swf10_shader_filter_layer_textures/README.ru.md).

Дополнительные входы ShaderFilter, копии BitmapData, Vector и ByteArray, повторное присваивание и GC. Additional ShaderFilter inputs, detached BitmapData, Vector and ByteArray, reassignment and GC.

[ShaderFilterLayerTexturesMovie.as](actionscript/swf10_shader_filter_layer_textures/ShaderFilterLayerTexturesMovie.as) · [API EN](../doc/PBJ_SHADER_LAYER.md) / [RU](../doc/PBJ_SHADER_LAYER.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_filter_snapshot"></a>
#### swf10_shader_filter_snapshot

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_filter_snapshot/README.md) / [RU](actionscript/swf10_shader_filter_snapshot/README.ru.md).

Проверяет частный снимок программы, параметров и привязок ShaderFilter. Checks the private program, parameter and input-binding snapshot.

[ShaderFilterSnapshotMovie.as](actionscript/swf10_shader_filter_snapshot/ShaderFilterSnapshotMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_FILTER.md) / [RU](../doc/AVM2_SWF10_SHADER_FILTER.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_flow"></a>
#### swf10_shader_flow

**Тип / Type:** SWF/AS3 из исходников / source-built SWF/AS3.
**README:** [EN](actionscript/swf10_shader_flow/README.md) / [RU](actionscript/swf10_shader_flow/README.ru.md).

Структурные переходы и SELECT PBJ через ShaderJob. Structured PBJ branches and SELECT through ShaderJob.

[ShaderFlowMovie.as](actionscript/swf10_shader_flow/ShaderFlowMovie.as) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_integer"></a>
#### swf10_shader_integer

**Тип / Type:** SWF/AS3 из исходников / source-built SWF/AS3.
**README:** [EN](actionscript/swf10_shader_integer/README.md) / [RU](actionscript/swf10_shader_integer/README.ru.md).

Проверенная целая арифметика и историческая логика PBJ через ShaderJob. Checked integer arithmetic and historical PBJ logic through ShaderJob.

[ShaderIntegerMovie.as](actionscript/swf10_shader_integer/ShaderIntegerMovie.as) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_job"></a>
#### swf10_shader_job

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_job/README.md) / [RU](actionscript/swf10_shader_job/README.ru.md).

Формирует PBJ и выполняет ShaderJob в ByteArray и Vector чисел. Builds PBJ and runs ShaderJob into ByteArray and numeric Vector.

[ShaderJobMovie.as](actionscript/swf10_shader_job/ShaderJobMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_JOB.md) / [RU](../doc/AVM2_SWF10_SHADER_JOB.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_math"></a>
#### swf10_shader_math

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_math/README.md) / [RU](actionscript/swf10_shader_math/README.ru.md).

Выполняет конечную математику PBJ через ShaderJob и проверяет откат ошибки области. Executes finite PBJ math with ShaderJob and checks domain-error rollback.

[ShaderMathMovie.as](actionscript/swf10_shader_math/ShaderMathMovie.as) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_matrix"></a>
#### swf10_shader_matrix

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_matrix/README.md) / [RU](actionscript/swf10_shader_matrix/README.ru.md).

Вычисляет матричные произведения PBJ через ShaderJob. Computes PBJ matrix products through ShaderJob.

[ShaderMatrixMovie.as](actionscript/swf10_shader_matrix/ShaderMatrixMovie.as) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_number"></a>
#### swf10_shader_number

**Тип / Type:** исполняемый / runnable AS3.
**README:** [EN](actionscript/swf10_shader_number/README.md) / [RU](actionscript/swf10_shader_number/README.ru.md).

Точные числовые параметры PBJ / Exact numeric PBJ uniforms. Смешанный числовой план с независимыми банками / Mixed numeric plan with independent banks.

[ShaderNumberMovie.as](actionscript/swf10_shader_number/ShaderNumberMovie.as) · [API EN](../doc/PBJ_NUMBER_PLAN.md) / [RU](../doc/PBJ_NUMBER_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_projective"></a>
#### swf10_shader_projective

**Тип / Type:** исполняемый / runnable AS3.
**README:** [EN](actionscript/swf10_shader_projective/README.md) / [RU](actionscript/swf10_shader_projective/README.ru.md).

Перспективная Shader-заливка и обводка / Projective Shader fill and stroke.

**Source / Исходники:** [GraphicsShaderProjectivePaintMovie.as](actionscript/swf10_shader_projective/GraphicsShaderProjectivePaintMovie.as) · [GraphicsShaderProjectiveStrokeMovie.as](actionscript/swf10_shader_projective/GraphicsShaderProjectiveStrokeMovie.as) · [API EN](../doc/AVM2_SWF10_GRAPHICS_SHADER_FILL.md) / [RU](../doc/AVM2_SWF10_GRAPHICS_SHADER_FILL.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_texture"></a>
#### swf10_shader_texture

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_texture/README.md) / [RU](actionscript/swf10_shader_texture/README.ru.md).

Выбирает текстуры из BitmapData, ByteArray и Vector, в том числе на месте. Samples BitmapData, ByteArray and Vector textures, including in-place output.

[ShaderTextureMovie.as](actionscript/swf10_shader_texture/ShaderTextureMovie.as) · [API EN](../doc/AVM2_SWF10_SHADER_JOB.md) / [RU](../doc/AVM2_SWF10_SHADER_JOB.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_typed"></a>
#### swf10_shader_typed

**Тип / Type:** SWF/AS3 из исходников / source-built SWF/AS3.
**README:** [EN](actionscript/swf10_shader_typed/README.md) / [RU](actionscript/swf10_shader_typed/README.ru.md).

Преобразования и сравнения PBJ через ShaderJob. PBJ conversions and comparisons through ShaderJob.

[ShaderTypedMovie.as](actionscript/swf10_shader_typed/ShaderTypedMovie.as) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_shader_vector_math"></a>
#### swf10_shader_vector_math

**Тип / Type:** исполняемый AS3 / runnable AS3.
**README:** [EN](actionscript/swf10_shader_vector_math/README.md) / [RU](actionscript/swf10_shader_vector_math/README.ru.md).

Выполняет векторные редукции и произведения PBJ через ShaderJob. Executes PBJ vector reductions/products through ShaderJob.

[ShaderVectorMathMovie.as](actionscript/swf10_shader_vector_math/ShaderVectorMathMovie.as) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_space_justifier"></a>
#### swf10_space_justifier

**README:** [EN](actionscript/swf10_space_justifier/README.md) / [RU](actionscript/swf10_space_justifier/README.ru.md).

SpaceJustifier uses common native interword layout across admitted mixed font/paint spans and explicit breaks, preserving natural and placed widths. SpaceJustifier использует общую межсловную раскладку для допустимых участков шрифтов и краски и обязательных разрывов, сохраняя естественную и фактическую ширину.

[SpaceJustifierMovie.as](actionscript/swf10_space_justifier/SpaceJustifierMovie.as) · [API EN](../doc/AVM2_FTE_SPACE_JUSTIFIER.md) / [RU](../doc/AVM2_FTE_SPACE_JUSTIFIER.ru.md).

<a id="example-actionscript-swf10_text_block"></a>
#### swf10_text_block

**README:** [EN](actionscript/swf10_text_block/README.md) / [RU](actionscript/swf10_text_block/README.ru.md).

Логические индексы, владение блоком и копирование настроек табуляции и выравнивания. Live logical indices, block ownership and isolated tabs/justification.

[TextBlockMovie.as](actionscript/swf10_text_block/TextBlockMovie.as) · [TextBlock, TabStop, TextJustifier](../doc/AVM2_SWF10_TEXT_BLOCK.md) / [RU](../doc/AVM2_SWF10_TEXT_BLOCK.ru.md).

<a id="example-actionscript-swf10_file_load"></a>
#### swf10_file_load

**Тип / Type:** AS3, SWF 10, тестовый хост / runnable with ASC and the test host.
**README:** [EN](actionscript/swf10_file_load/README.md) / [RU](actionscript/swf10_file_load/README.ru.md).

Чтение выбранных байтов, асинхронное завершение, отмена и GC. Approved byte loading, asynchronous completion, cancellation and GC.

[FileReferenceLoadTutorial.as](actionscript/swf10_file_load/FileReferenceLoadTutorial.as), [API](../doc/AVM2_SWF10_FILE_LOAD.md) / [RU](../doc/AVM2_SWF10_FILE_LOAD.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_file_save"></a>
#### swf10_file_save

**README:** [EN](actionscript/swf10_file_save/README.md) / [RU](actionscript/swf10_file_save/README.ru.md).

Запись String, ByteArray и XML через разрешение хоста / Save String, ByteArray and XML via host approval.

[FileReferenceSaveTutorial.as](actionscript/swf10_file_save/FileReferenceSaveTutorial.as), [API](../doc/AVM2_FILE_REFERENCE_SAVE.md) / [RU](../doc/AVM2_FILE_REFERENCE_SAVE.ru.md).

<a id="example-actionscript-swf10_native_file_save"></a>
#### swf10_native_file_save

**README:** [EN](actionscript/swf10_native_file_save/README.md) / [RU](actionscript/swf10_native_file_save/README.ru.md).

Запись после выбора пользователя через GTK / Write after user selection in GTK.

[NativeFileSaveTutorial.as](actionscript/swf10_native_file_save/NativeFileSaveTutorial.as), [API](../doc/LINUX_FILE_REFERENCE_SAVE.md) / [RU](../doc/LINUX_FILE_REFERENCE_SAVE.ru.md).

<a id="example-actionscript-swf10_native_file_load"></a>
#### swf10_native_file_load

**Тип / Type:** AS3, SWF 10, нативный Linux GTK / native Linux GTK.
**README:** [EN](actionscript/swf10_native_file_load/README.md) / [RU](actionscript/swf10_native_file_load/README.ru.md).

Настоящий выбор, чтение бинарных и пустых файлов, отмена повторного запроса без HTTP. Real chooser, binary and empty file reads, cancelling a retry without HTTP.

[NativeFileLoadTutorial.as](actionscript/swf10_native_file_load/NativeFileLoadTutorial.as), [API](../doc/LINUX_FILE_REFERENCE_LOAD.md) / [RU](../doc/LINUX_FILE_REFERENCE_LOAD.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_sample_data_event"></a>
#### swf10_sample_data_event

**Тип / Type:** AS3, SWF 10, запускаемый через ASC и FlashVM / runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_sample_data_event/README.md) / [RU](actionscript/swf10_sample_data_event/README.ru.md).

Управляемый буфер аудиособытия и его общий курсор после клонирования. Managed audio event buffer and shared cursor after cloning.

[SampleDataEventTutorial.as](actionscript/swf10_sample_data_event/SampleDataEventTutorial.as), [API](../doc/AVM2_SWF10_SAMPLE_DATA_EVENT.md) / [RU](../doc/AVM2_SWF10_SAMPLE_DATA_EVENT.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_dynamic_sound"></a>
#### swf10_dynamic_sound

**Тип / Type:** AS3 / SWF 10, runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_dynamic_sound/README.md) / [RU](actionscript/swf10_dynamic_sound/README.ru.md).

Генерация двух блоков и естественное завершение через общий микшер. / Produce two blocks and natural completion through the common mixer.

[SoundDynamicTutorial.as](actionscript/swf10_dynamic_sound/SoundDynamicTutorial.as), [API](../doc/AVM2_SOUND_PLAY.md) / [RU](../doc/AVM2_SOUND_PLAY.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_sound_extract"></a>
#### swf10_sound_extract

**Тип / Type:** AS3 / SWF 10, runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_sound_extract/README.md) / [RU](actionscript/swf10_sound_extract/README.ru.md).

Извлечение PCM и анализ пика без устройства. / Extract PCM and analyze its peak without a device.

[SoundExtractTutorial.as](actionscript/swf10_sound_extract/SoundExtractTutorial.as), [API](../doc/AVM2_SOUND_EXTRACT.md) / [RU](../doc/AVM2_SOUND_EXTRACT.ru.md).

<a id="example-actionscript-swf10_spatial_basis"></a>
#### swf10_spatial_basis

**Тип / Type:** AS3, SWF 10, запускаемый через ASC и FlashVM / runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_spatial_basis/README.md) / [RU](actionscript/swf10_spatial_basis/README.ru.md).

Масштаб со знаком, восстановление нулевой оси, повороты и сохранение живой Matrix3D. Signed scale, zero-axis recovery, rotation and retained live Matrix3D.
[SpatialBasisTutorial.as](actionscript/swf10_spatial_basis/SpatialBasisTutorial.as), [API guide](../doc/AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md) / [RU](../doc/AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_spatial_bitmap_draw"></a>

#### swf10_spatial_bitmap_draw

**README:** [EN](actionscript/swf10_spatial_bitmap_draw/README.md) / [RU](actionscript/swf10_spatial_bitmap_draw/README.ru.md).

Проекция потомка относительно корня рисования и проверка пикселей. / Project a descendant relative to its drawing root and check pixels.

[SpatialBitmapDrawTutorial.as](actionscript/swf10_spatial_bitmap_draw/SpatialBitmapDrawTutorial.as), [API](../doc/FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.md) / [RU](../doc/FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.ru.md).

<a id="example-actionscript-swf10_spatial_bitmap_mask"></a>

#### swf10_spatial_bitmap_mask

**README:** [EN](actionscript/swf10_spatial_bitmap_mask/README.md) / [RU](actionscript/swf10_spatial_bitmap_mask/README.ru.md).

Пересечение проекций цели и маски в источнике рисования. / Intersect target and mask projections in the drawing source.

[SpatialBitmapMaskTutorial.as](actionscript/swf10_spatial_bitmap_mask/SpatialBitmapMaskTutorial.as), [API](../doc/AVM2_SPATIAL_RENDER.md) / [RU](../doc/AVM2_SPATIAL_RENDER.ru.md).

<a id="example-actionscript-swf10_spatial_bounds"></a>

#### swf10_spatial_bounds

**README:** [EN](actionscript/swf10_spatial_bounds/README.md) / [RU](actionscript/swf10_spatial_bounds/README.ru.md).

Сравнение локальных границ и границ сцены при задании глубины. Compare local and Stage bounds after setting Z.

[SpatialBoundsTutorial.as](actionscript/swf10_spatial_bounds/SpatialBoundsTutorial.as), [API](../doc/AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.md) / [RU](../doc/AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.ru.md).

<a id="example-actionscript-swf10_spatial_copy"></a>

#### swf10_spatial_copy

**README:** [EN](actionscript/swf10_spatial_copy/README.md) / [RU](actionscript/swf10_spatial_copy/README.ru.md).

Копия пространственной матрицы и цвета, сохранение камеры назначения, возврат к 2D. Copy spatial matrix and color, keep destination camera, return to 2D.

[SpatialCopyTutorial.as](actionscript/swf10_spatial_copy/SpatialCopyTutorial.as), [DisplayObject.transform](../doc/AVM2_DISPLAYOBJECT_TRANSFORM.md) / [RU](../doc/AVM2_DISPLAYOBJECT_TRANSFORM.ru.md).

<a id="example-actionscript-swf10_spatial_hit"></a>
#### swf10_spatial_hit
**README:** [EN](actionscript/swf10_spatial_hit/README.md) / [RU](actionscript/swf10_spatial_hit/README.ru.md).

[SpatialHitTutorial.as](actionscript/swf10_spatial_hit/SpatialHitTutorial.as), [hitTestPoint](../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) / [RU](../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md).

<a id="example-actionscript-swf10_mouse_cursor"></a>

#### swf10_mouse_cursor

Стандартная форма, AUTO по цели, видимость / Standard shape, AUTO by target and visibility.
[README EN](actionscript/swf10_mouse_cursor/README.md) / [RU](actionscript/swf10_mouse_cursor/README.ru.md).
[CursorMovie.as](actionscript/swf10_mouse_cursor/CursorMovie.as),
[AutoCursorMovie.as](actionscript/swf10_mouse_cursor/AutoCursorMovie.as),
[AutoCursorTextMovie.as](actionscript/swf10_mouse_cursor/AutoCursorTextMovie.as),
[API](../doc/AVM2_MOUSE_CURSOR.md) / [RU](../doc/AVM2_MOUSE_CURSOR.ru.md).

<a id="example-actionscript-swf11_mouse_cursor_data"></a>

#### swf11_mouse_cursor_data

Снимки кадров из AS3 / Cursor frames from AS3.
[README EN](actionscript/swf11_mouse_cursor_data/README.md) / [RU](actionscript/swf11_mouse_cursor_data/README.ru.md).
[CursorDataMovie.as](actionscript/swf11_mouse_cursor_data/CursorDataMovie.as),
[API](../doc/AVM2_CURSOR_DATA.md) / [RU](../doc/AVM2_CURSOR_DATA.ru.md).

<a id="example-actionscript-swf11_stage_video_events"></a>

#### swf11_stage_video_events

Типизированные события и уведомление о доступности плоскостей / Typed events and plane availability.
[README EN](actionscript/swf11_stage_video_events/README.md) / [RU](actionscript/swf11_stage_video_events/README.ru.md).
[StageVideoEventsMovie.as](actionscript/swf11_stage_video_events/StageVideoEventsMovie.as),
[API](../doc/AVM2_STAGE_VIDEO_EVENTS.md) / [RU](../doc/AVM2_STAGE_VIDEO_EVENTS.ru.md).

<a id="example-actionscript-swf12_enhanced_microphone"></a>

#### swf12_enhanced_microphone

Подтверждённое состояние адаптера / Confirmed adapter options.
[README EN](actionscript/swf12_enhanced_microphone/README.md) / [RU](actionscript/swf12_enhanced_microphone/README.ru.md).
[Source](actionscript/swf12_enhanced_microphone/EnhancedMicrophoneMovie.as), [API](../doc/AVM2_MICROPHONE_ENHANCED.md).

<a id="example-actionscript-swf11_stage_video_objects"></a>

#### swf11_stage_video_objects

Объекты, viewport, NetStream и камера / Handles, viewport, NetStream and Camera.
[README EN](actionscript/swf11_stage_video_objects/README.md) / [RU](actionscript/swf11_stage_video_objects/README.ru.md).
[StageVideoObjectsMovie.as](actionscript/swf11_stage_video_objects/StageVideoObjectsMovie.as),
[StageVideoPlayerMovie.as](actionscript/swf11_stage_video_objects/StageVideoPlayerMovie.as),
[API](../doc/AVM2_STAGE_VIDEO.md) / [RU](../doc/AVM2_STAGE_VIDEO.ru.md).

<a id="example-actionscript-swf13_gc_hint"></a>

#### swf13_gc_hint

Подсказка планировщику GC и сохранение корней / GC scheduling hint and retained roots.
[README EN](actionscript/swf13_gc_hint/README.md) / [RU](actionscript/swf13_gc_hint/README.ru.md).
[GCHintMovie.as](actionscript/swf13_gc_hint/GCHintMovie.as) · [API](../doc/AVM2_GC_HINT.md) / [RU](../doc/AVM2_GC_HINT.ru.md).

<a id="example-actionscript-swf13_net_stream_dispose"></a>

#### swf13_net_stream_dispose

Остановка и освобождение кадра с повторным play / Stop and release a frame with stream reuse.
[README EN](actionscript/swf13_net_stream_dispose/README.md) / [RU](actionscript/swf13_net_stream_dispose/README.ru.md).
[NetStreamDisposeMovie.as](actionscript/swf13_net_stream_dispose/NetStreamDisposeMovie.as) · [API](../doc/AVM2_NET_STREAM_DISPOSE.md) / [RU](../doc/AVM2_NET_STREAM_DISPOSE.ru.md).

<a id="example-actionscript-swf13_output_progress"></a>

#### swf13_output_progress

Ход записи двоичного Socket после flush / Binary Socket output progress after flush.
[README EN](actionscript/swf13_output_progress/README.md) / [RU](actionscript/swf13_output_progress/README.ru.md).
[OutputProgressMovie.as](actionscript/swf13_output_progress/OutputProgressMovie.as) · [API](../doc/AVM2_OUTPUT_PROGRESS.md) / [RU](../doc/AVM2_OUTPUT_PROGRESS.ru.md).

<a id="example-actionscript-swf13_remove_children"></a>

#### swf13_remove_children

Удаление диапазона детей с вложенными событиями / Removing a child range with reentrant events.
[README EN](actionscript/swf13_remove_children/README.md) / [RU](actionscript/swf13_remove_children/README.ru.md).
[RemoveChildrenMovie.as](actionscript/swf13_remove_children/RemoveChildrenMovie.as) · [API](../doc/AVM2_REMOVE_CHILDREN.md) / [RU](../doc/AVM2_REMOVE_CHILDREN.ru.md).

<a id="example-actionscript-swf13_stage3d"></a>

#### swf13_stage3d

Жизненный цикл программного Context3D: отложенный запрос, реальные RGBA8 кадры,
удаление и повторное создание / Software Context3D lifecycle: deferred request,
actual RGBA8 frames, disposal and recreation.

[README EN](actionscript/swf13_stage3d/README.md) / [RU](actionscript/swf13_stage3d/README.ru.md).

[Stage3DMovie.as](actionscript/swf13_stage3d/Stage3DMovie.as) · [API](../doc/AVM2_STAGE3D.md) / [RU](../doc/AVM2_STAGE3D.ru.md) · [Host info](../doc/FVM_STAGE3D_INFO.md) · [Readback](../doc/FVM_STAGE3D_READBACK.md). · [VertexBuffer3D / IndexBuffer3D](../doc/AVM2_STAGE3D_BUFFERS.md) / [RU](../doc/AVM2_STAGE3D_BUFFERS.ru.md) · [Texture / CubeTexture](../doc/AVM2_STAGE3D_TEXTURES.md) / [RU](../doc/AVM2_STAGE3D_TEXTURES.ru.md) · [Program3D / constants](../doc/AVM2_STAGE3D_PROGRAMS.md) / [RU](../doc/AVM2_STAGE3D_PROGRAMS.ru.md).

<a id="example-actionscript-swf13_stage3d_atf"></a>

#### swf13_stage3d_atf

Синхронная загрузка DXT1/ETC1/PVRTC1 ATF и проверка AGAL / Synchronous DXT1/ETC1/PVRTC1 ATF upload and AGAL encoding validation.

[README EN](actionscript/swf13_stage3d_atf/README.md) / [RU](actionscript/swf13_stage3d_atf/README.ru.md).

[Stage3DAtfMovie.as](actionscript/swf13_stage3d_atf/Stage3DAtfMovie.as) · [API](../doc/AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md) / [RU](../doc/AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.ru.md).

<a id="example-actionscript-swf13_stage3d_draw"></a>

#### swf13_stage3d_draw

Индексированные треугольники AGAL, смешивание, GC и атомарный откат / Indexed AGAL triangles, blending, GC and atomic rollback.

[README EN](actionscript/swf13_stage3d_draw/README.md) / [RU](actionscript/swf13_stage3d_draw/README.ru.md).

[Stage3DDrawMovie.as](actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as) · [API](../doc/AVM2_CONTEXT3D_DRAW_TRIANGLES.md) / [RU](../doc/AVM2_CONTEXT3D_DRAW_TRIANGLES.ru.md).

<a id="example-actionscript-swf13_stage3d_multisample"></a>

#### swf13_stage3d_multisample

2x/4x/8x CPU backbuffer и RTT, покрытие, D24S8 и откат / 2x/4x/8x CPU backbuffer and RTT, coverage, D24S8 and rollback.

[README EN](actionscript/swf13_stage3d_multisample/README.md) / [RU](actionscript/swf13_stage3d_multisample/README.ru.md).

[Stage3DMultisampleMovie.as](actionscript/swf13_stage3d_multisample/Stage3DMultisampleMovie.as) · [API](../doc/AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md) / [RU](../doc/AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.ru.md).

<a id="example-actionscript-swf13_zws"></a>

#### swf13_zws

Один ABC в FWS, CWS и ZWS; проверка отката / One ABC in FWS, CWS and ZWS; rollback.
[README EN](actionscript/swf13_zws/README.md) / [RU](actionscript/swf13_zws/README.ru.md).
[ZwsMovie.as](actionscript/swf13_zws/ZwsMovie.as) · [API](../doc/SWF13_ZWS.md) / [RU](../doc/SWF13_ZWS.ru.md).

<a id="example-actionscript-swf10_multitouch"></a>

#### swf10_multitouch

Декларируемые хостом контакты, независимые контексты и запрос режима из AS3.
Host-declared contacts, independent contexts and an AS3 mode request.

**README:** [EN](actionscript/swf10_multitouch/README.md) / [RU](actionscript/swf10_multitouch/README.ru.md).

[MultitouchMovie.as](actionscript/swf10_multitouch/MultitouchMovie.as) · [Multitouch API](../doc/AVM2_MULTITOUCH.md) / [RU](../doc/AVM2_MULTITOUCH.ru.md).

<a id="example-actionscript-swf10_projective_mesh"></a>
#### swf10_projective_mesh

**README:** [EN](actionscript/swf10_projective_mesh/README.md) / [RU](actionscript/swf10_projective_mesh/README.ru.md).

Наклонённый текстурированный квадрат, Matrix3D, UV и проверка реального SWF. / Tilted textured square, Matrix3D, UV and real SWF verification.

[GraphicsProjectiveMeshTutorial.as](actionscript/swf10_projective_mesh/GraphicsProjectiveMeshTutorial.as), [API](../doc/FVM_GRAPHICS_MESH_PROJECT_DEVICE.md) / [RU](../doc/FVM_GRAPHICS_MESH_PROJECT_DEVICE.ru.md).

---

<a id="example-actionscript-swf10_projective_paint"></a>
#### swf10_projective_paint

**README:** [EN](actionscript/swf10_projective_paint/README.md) / [RU](actionscript/swf10_projective_paint/README.ru.md).

Обычные bitmap/gradient-заливки при Matrix3D. / Ordinary bitmap/gradient fills under Matrix3D.

[GraphicsProjectivePaintTutorial.as](actionscript/swf10_projective_paint/GraphicsProjectivePaintTutorial.as), [API](../doc/FVM_PROJECTIVE_PAINT.md) / [RU](../doc/FVM_PROJECTIVE_PAINT.ru.md).

---

<a id="example-actionscript-swf10_projective_stroke"></a>
#### swf10_projective_stroke

**README:** [EN](actionscript/swf10_projective_stroke/README.md) / [RU](actionscript/swf10_projective_stroke/README.ru.md).

Перспективная толщина и форма торцов normal. / Projected normal-width strokes and caps.

[ProjectiveStrokeTutorial.as](actionscript/swf10_projective_stroke/ProjectiveStrokeTutorial.as), [API](../doc/FVM_PATH_STROKE_OUTLINE.md) / [RU](../doc/FVM_PATH_STROKE_OUTLINE.ru.md).

---

<a id="example-actionscript-swf10_spatial_input"></a>

#### swf10_spatial_input

**README:** [EN](actionscript/swf10_spatial_input/README.md) / [RU](actionscript/swf10_spatial_input/README.ru.md).

Нативные события мыши, viewport, маска и hitArea. Native pointer events, viewport, mask and hitArea.

[SpatialInputTutorial.as](actionscript/swf10_spatial_input/SpatialInputTutorial.as), [API](../doc/AVM2_SPATIAL_INPUT.md) / [RU](../doc/AVM2_SPATIAL_INPUT.ru.md).

<a id="example-actionscript-swf10_spatial_points"></a>

#### swf10_spatial_points

**README:** [EN](actionscript/swf10_spatial_points/README.md) / [RU](actionscript/swf10_spatial_points/README.ru.md).

Проекция точки потомка и обратный луч к локальной плоскости. Project a child's point and recover local plane coordinates.

[SpatialPointTutorial.as](actionscript/swf10_spatial_points/SpatialPointTutorial.as), [DisplayObject coordinate queries](../doc/AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) / [RU](../doc/AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md).

<a id="example-actionscript-swf10_spatial_render"></a>

#### swf10_spatial_render

**README:** [EN](actionscript/swf10_spatial_render/README.md) / [RU](actionscript/swf10_spatial_render/README.ru.md).

Перспектива одноцветных заливок, маска и viewport. Projective solid fills, mask and viewport.

[SpatialRenderTutorial.as](actionscript/swf10_spatial_render/SpatialRenderTutorial.as), [API](../doc/AVM2_SPATIAL_RENDER.md) / [RU](../doc/AVM2_SPATIAL_RENDER.ru.md).

<a id="example-actionscript-swf10_spatial_tree"></a>
#### swf10_spatial_tree

**Тип / Type:** AS3, SWF 10, запускаемый через ASC и FlashVM / runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_spatial_tree/README.md) / [RU](actionscript/swf10_spatial_tree/README.ru.md).

Живая Matrix3D клипа MovieClip, независимая clone(), относительная матрица потомка и возврат к 2D. Live Matrix3D, independent clone(), relative child matrix and return to 2D.
[SpatialTreeTutorial.as](actionscript/swf10_spatial_tree/SpatialTreeTutorial.as), [Spatial translation EN](../doc/AVM2_DISPLAYOBJECT_Z.md) / [RU](../doc/AVM2_DISPLAYOBJECT_Z.ru.md), [API guide](../doc/SCENE3D_CLIP.md) / [RU](../doc/SCENE3D_CLIP.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_text_options"></a>
#### swf10_text_options

**README:** [EN](actionscript/swf10_text_options/README.md) / [RU](actionscript/swf10_text_options/README.ru.md).

Проверка пакета flash.text.engine и неизменяемости параметров. Resolve the text engine package and check read-only settings.

[TextOptionsTutorial.as](actionscript/swf10_text_options/TextOptionsTutorial.as) · [FontLookup, FontWeight, TextBaseline, TextRotation and other settings](../doc/AVM2_SWF10_TEXT_OPTIONS.md) / [RU](../doc/AVM2_SWF10_TEXT_OPTIONS.ru.md).

<a id="example-actionscript-swf10_touch"></a>
#### swf10_touch

**Тип / Type:** AS3, SWF 10 (FP10.1); source-only ASC runner.
**README:** [EN](actionscript/swf10_touch/README.md) / [RU](actionscript/swf10_touch/README.ru.md).

Два контакта, масштабированный объект, локальные и сценические координаты, всплытие.
Two contacts, a scaled target, local and stage coordinates, bubbling.
[TouchMovie.as](actionscript/swf10_touch/TouchMovie.as), [API](../doc/AVM2_TOUCH_EVENT.md) / [RU](../doc/AVM2_TOUCH_EVENT.ru.md).

[К оглавлению](#оглавление).

<a id="example-actionscript-swf10_string_vectors"></a>
#### swf10_string_vectors

Точный тип Vector.<String>, вложенный вектор, строки с нулевым кодом, псевдонимы AMF3 и проверка байтов. Exact String vectors, nested vectors, counted strings, AMF3 aliases and wire bytes.

**README:** [EN](actionscript/swf10_string_vectors/README.md) / [RU](actionscript/swf10_string_vectors/README.ru.md).

[StringVectorMovie.as](actionscript/swf10_string_vectors/StringVectorMovie.as) · [Typed container API](../doc/AVM2_SWF10_CONTAINERS.md) / [RU](../doc/AVM2_SWF10_CONTAINERS.ru.md).

<a id="example-actionscript-swf10_typed_data"></a>
#### swf10_typed_data

**Тип / Type:** AS3, SWF 10, запускаемый через ASC и FlashVM / runnable with ASC and FlashVM.
**README:** [EN](actionscript/swf10_typed_data/README.md) / [RU](actionscript/swf10_typed_data/README.ru.md).

Преобразование типизированных Vector, сортировка, сериализация Dictionary с общими ссылками. Convert and sort typed Vectors, round trip a Dictionary with shared references through AMF3.
[TypedDataTutorial.as](actionscript/swf10_typed_data/TypedDataTutorial.as), [API guide](../doc/AVM2_SWF10_CONTAINERS.md) / [RU](../doc/AVM2_SWF10_CONTAINERS.ru.md).

[К оглавлению](#оглавление).

<a id="group-debugger"></a>
## debugger

<a id="group-debugger-inspection"></a>
### inspection

<a id="example-debugger-channel_inspection"></a>
#### channel_inspection

**Тип:** C/C++ — собираемый пример. **README:** [debugger/channel_inspection/README.md](debugger/channel_inspection/README.md).

Останавливает доставку FIFO, читает состояние очереди и независимый снимок сообщения без его извлечения. Затем возобновляет доставку и принимает исходное значение; все попытки получения неблокирующие.

**Файлы:** [main.c](debugger/channel_inspection/main.c).

[К оглавлению](#оглавление).

<a id="example-debugger-resource_snapshots"></a>
#### resource_snapshots

**Тип:** C/C++ — собираемый пример. **README:** [debugger/resource_snapshots/README.md](debugger/resource_snapshots/README.md).

Перечисляет объекты и реестры функций, затем снимает согласованный снимок владельцев mutex. Показывает двухшаговый запрос размера и копирование данных, не создавая искусственный deadlock.

**Файлы:** [main.c](debugger/resource_snapshots/main.c).

[К оглавлению](#оглавление).

<a id="group-debugger-stops"></a>
### stops

<a id="example-debugger-backtrace"></a>
#### backtrace

**Тип:** C/C++ — собираемый пример. **README:** [debugger/backtrace/README.md](debugger/backtrace/README.md).

Сохраняет JSON-бэктрейс после намеренного Throw и читает его после возврата из функции. Режим BACKTRACE сочетается с NATURAL; пример подходит для логирования без интерфейса отладчика.

**Файлы:** [main.c](debugger/backtrace/main.c).

[К оглавлению](#оглавление).

<a id="example-debugger-jit_dump"></a>
#### jit_dump

**Тип:** C/C++ — собираемый пример. **README:** [debugger/jit_dump/README.md](debugger/jit_dump/README.md).

Явно компилирует AVM1, связывает машинное тело с исходным байткодом и создаёт ZIP_CODE-дамп. Проверяет результат записи отдельно от исходного исключения; при отсутствии JIT демонстрирует интерпретаторный вариант.

**Файлы:** [main.c](debugger/jit_dump/main.c).

[К оглавлению](#оглавление).

<a id="example-debugger-live_variables"></a>
#### live_variables

**Тип:** C/C++ — собираемый пример. **README:** [debugger/live_variables/README.md](debugger/live_variables/README.md).

Входит в синхронный debugger callback до раскрутки кадров и читает аргумент, локальные значения и регистр. FORCE и выбор JIT независимы; callback проверяет успешность сохранения и возвращает управление обычной обработке ошибки.

**Файлы:** [main.c](debugger/live_variables/main.c).

[К оглавлению](#оглавление).

<a id="example-debugger-resource_debugger"></a>
#### resource_debugger

**Тип:** C89, исполняемый пример настоящей AVM1-остановки.
**README:** [EN](debugger/resource_debugger/README.md) / [RU](debugger/resource_debugger/README.ru.md).
Два независимых наблюдателя читают STOP/RESUME; контроллер получает claim и
продолжает точный stop через owner FIFO. Функция возвращает 42. Без сетевого
listener и 9P. [main.c](debugger/resource_debugger/main.c), [контракт](../doc/RESOURCE_DEBUGGER.ru.md).

[К оглавлению](#оглавление).

<a id="example-debugger-source_breakpoints"></a>
#### source_breakpoints

**Тип:** C/C++ — собираемый пример. **README:** [debugger/source_breakpoints/README.md](debugger/source_breakpoints/README.md).

Подключает согласованную пару SWF/SWD, ставит точку по номеру строки и показывает текущую строку Main.as. Доступ к исходнику сохраняется при политике сбоя `NONE`.

**Файлы:** [main.c](debugger/source_breakpoints/main.c).

[К оглавлению](#оглавление).

<a id="group-embedding"></a>
## embedding

<a id="example-embedding-lease_button"></a>
### lease_button

[RU — Туториал](embedding/lease_button/README.ru.md) · [EN — Tutorial](embedding/lease_button/README.md) · [AS3](embedding/lease_button/LeaseButtonMovie.as) · [C module](embedding/lease_button/module.c) · [Host](embedding/lease_button/lesson.c). Сборка SWF из исходника, реальные локальный и удалённый обработчики, доставка клика и отзыв ссылок.

<a id="example-embedding-avm2_api_profile"></a>
### avm2_api_profile

Выбор профиля до загрузки SWF, включая FP23 и FP24. Select a profile before loading a movie.

**README:** [EN](embedding/avm2_api_profile/README.md) / [RU](embedding/avm2_api_profile/README.ru.md).

[main.c](embedding/avm2_api_profile/main.c), [API](../doc/AVM2_API_PROFILE.md) / [RU](../doc/AVM2_API_PROFILE.ru.md).

<a id="example-embedding-compute_acceleration"></a>

### compute_acceleration

Стартовый выбор FFT CPU, измерение SIMD/libc и безопасные копии с перекрытием.
[README EN](embedding/compute_acceleration/README.md) / [RU](embedding/compute_acceleration/README.ru.md),
[main.c](embedding/compute_acceleration/main.c), [API](../doc/COMPUTE_ACCELERATION.ru.md).

<a id="example-embedding-cursor_image"></a>

### cursor_image

Копии кадров, revision и Unicode-имена / Copied frames, revisions and Unicode names.
[README EN](embedding/cursor_image/README.md) / [RU](embedding/cursor_image/README.ru.md).
[main.c](embedding/cursor_image/main.c),
[API](../doc/AVM2_CURSOR_IMAGE.md) / [RU](../doc/AVM2_CURSOR_IMAGE.ru.md).

<a id="example-embedding-cursor_state"></a>

### cursor_state

Два контекста без оконного SDK / Two contexts without a window SDK.
[README EN](embedding/cursor_state/README.md) / [RU](embedding/cursor_state/README.ru.md).
[main.c](embedding/cursor_state/main.c),
[API](../doc/AVM2_MOUSE_CURSOR.md) / [RU](../doc/AVM2_MOUSE_CURSOR.ru.md).

<a id="group-embedding-channels"></a>
### channels

<a id="example-embedding-channel_cpp98"></a>
#### channel_cpp98

**Тип:** C/C++ — собираемый пример. **README:** [embedding/channel_cpp98/README.md](embedding/channel_cpp98/README.md).

Оборачивает владеющий дескриптор канала в C++98 RAII-класс. Запрещает неявное копирование и освобождает ссылку при выходе из области видимости; полезен для безопасного управления каналом в C++-хосте. Явная копия удерживает дополнительную ссылку на ту же очередь; сообщения не дублируются.

**Файлы:** [main.cpp](embedding/channel_cpp98/main.cpp).

[К оглавлению](#оглавление).

<a id="example-embedding-channel_values"></a>
#### channel_values

**Тип:** C/C++ — собираемый пример. **README:** [embedding/channel_values/README.md](embedding/channel_values/README.md).

Создаёт владеющий channel handle, явно копирует ссылку на тот же канал и передаёт число между двумя handles. Объясняет, почему копия дескриптора не является копией очереди и требует отдельного release.

**Файлы:** [main.c](embedding/channel_values/main.c), [usage.as](embedding/channel_values/usage.as).

[К оглавлению](#оглавление).

<a id="example-embedding-channels"></a>
#### channels

**Тип:** C/C++ — собираемый пример. **README:** [embedding/channels/README.md](embedding/channels/README.md).

Создаёт внутрипроцессную FIFO, отправляет и получает значение, затем уничтожает канал. Это базовый транспортный пример; сопровождающий channel.as описывает отдельный синтаксический эскиз.

**Файлы:** [channel.as](embedding/channels/channel.as), [main.c](embedding/channels/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-file_channels"></a>
#### file_channels

**Тип:** C/C++ — собираемый пример. **README:** [embedding/file_channels/README.md](embedding/file_channels/README.md).

Сериализует объект в файловый канал и восстанавливает его в другом контексте. Показывает владение независимым декодированным графом и возможность читать файл позднее или из другого процесса.

**Файлы:** [main.c](embedding/file_channels/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-hybrid_heartbeat"></a>
#### hybrid_heartbeat

**Тип:** C89, исполняемая модель политики с виртуальными часами, без сети.
**README:** [EN](embedding/hybrid_heartbeat/README.md) / [RU](embedding/hybrid_heartbeat/README.ru.md).
Раздельные интервалы UDP/TCP, ранняя проверка TCP по доверенному совету, throttle
и различие send/receive. [main.c](embedding/hybrid_heartbeat/main.c),
[контракт и транспортные ограничения](../doc/HYBRID_HEARTBEAT.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-media_parts"></a>
#### media_parts

Дополнительно: native окна приёма считают проверенные уникальные части, замораживают FILE отчёт до восстановления и отдельно закрывают LIVE с неизвестным RTT. [Контракт RU](../doc/RECV_WINDOWS.ru.md) / [EN](../doc/RECV_WINDOWS.md).

**Тип:** C89, самостоятельный пример без VM/SDL, сокетов и декодеров.
**README:** [EN](embedding/media_parts/README.md) / [RU](embedding/media_parts/README.ru.md).
Три слота крупного объекта, разрушенная длина средней записи, запрос только
недостающей части файла и отсутствие повторов в live-режиме. Мелкое управление
остаётся записью переменной длины. [main.c](embedding/media_parts/main.c),
[limits.h](embedding/media_parts/limits.h), [контракт](../doc/MEDIA_SLOTS.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-resource_9p"></a>
#### resource_9p

**Тип:** C89, самостоятельный собираемый пример без VM/SDL, сети и mount.
**README:** [EN](embedding/resource_9p/README.md) / [RU](embedding/resource_9p/README.ru.md).
Передаёт стандартные version/attach/walk/open/read кадры обработчику и проверяет
содержимое файла исходного пути. Права выдаёт native host, а не клиентский uname.
[main.c](embedding/resource_9p/main.c), [контракт](../doc/RESOURCE_9P.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-resource_broker"></a>
#### resource_broker

**Тип:** C/C++ — собираемый пример. **README:** [embedding/resource_broker/README.md](embedding/resource_broker/README.md).

Экспортирует живой mutex через TCP-брокер, сохраняет ссылку в файловом канале и импортирует её в другом контексте. Восстанавливается доступ к исходному ресурсу, а не снимок его состояния; требуется OS_PORTS.

**Файлы:** [main.c](embedding/resource_broker/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-resource_events"></a>
#### resource_events

**Тип:** C89, самостоятельный собираемый пример без VM/SDL и сети.
**README:** [EN](embedding/resource_events/README.md) / [RU](embedding/resource_events/README.ru.md).
Две сессии независимо читают одну публикацию; показаны выдача прав, снимок
ресурсов и явное отключение. [main.c](embedding/resource_events/main.c),
[контракт очередей](../doc/RESOURCE_EVENTS.ru.md). Это не сетевой или 9P-сервер.

[К оглавлению](#оглавление).

<a id="example-embedding-resource_files"></a>
#### resource_files

**Тип:** C89, самостоятельный пример без VM/SDL, сети и mount.
**README:** [EN](embedding/resource_files/README.md) / [RU](embedding/resource_files/README.ru.md).
Записывает параметры операции в синтетический файл, явно исполняет очередь на
owner и читает ответ по одному байту с проверкой S-record declaration и CRC.
[main.c](embedding/resource_files/main.c), [контракт](../doc/RESOURCE_FILES.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-shared_mutex"></a>
#### shared_mutex

**Тип:** C/C++ — собираемый пример. **README:** [embedding/shared_mutex/README.md](embedding/shared_mutex/README.md).

Использует установленные расширения mutex/channel в нескольких worker-контекстах. Демонстрирует разделяемую блокировку и обмен сериализованными значениями при раздельном владении обычными объектами.

**Файлы:** [main.c](embedding/shared_mutex/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-srecords"></a>
#### srecords

**Тип:** C89 — самостоятельный собираемый пример, без VM/SDL. **README:**
[EN](embedding/srecords/README.md) / [RU](embedding/srecords/README.ru.md).

Тег 3 означает float64 в одном направлении и boolean в другом. Двоичные
декларации, приём по одному байту, проверенная view и обычные fwrite/fread.
[main.c](embedding/srecords/main.c), [формат](../doc/SRECORD.ru.md),
[принятый план ФС](../doc/RESOURCE_NAMESPACE.ru.md). Это пока не mount/9P server.

[К оглавлению](#оглавление).

<a id="group-embedding-functions"></a>
### functions

<a id="example-embedding-cpp98_stack"></a>
#### cpp98_stack

**Тип:** C/C++ — собираемый пример. **README:** [embedding/cpp98_stack/README.md](embedding/cpp98_stack/README.md).

Создаёт flashvm::Stack в области видимости C++98, помещает число, читает его по отрицательному индексу и удаляет. Показывает RAII поверх C ABI и необходимость завершить жизнь стека до уничтожения контекста.

**Файлы:** [main.cpp](embedding/cpp98_stack/main.cpp).

[К оглавлению](#оглавление).

<a id="example-embedding-function_parameters"></a>
#### function_parameters

**Тип:** ActionScript — исходник/эскиз для внешнего компилятора. **README:** [embedding/function_parameters/README.md](embedding/function_parameters/README.md).

Исходник echo(n) и ссылка на байткодный тест показывают передачу параметра и запись результата в глобальную переменную. Отдельного main нет; исходный AS компилируется внешним инструментом.

**Файлы:** [example.as](embedding/function_parameters/example.as).

[К оглавлению](#оглавление).

<a id="example-embedding-function_rpc"></a>
#### function_rpc

**Тип:** C/C++ — собираемый пример. **README:** [embedding/function_rpc/README.md](embedding/function_rpc/README.md).

Одна native-функция используется через интерфейсы между процессами, независимыми VM-потоками и узлами LAN. Показывает брокер, маршрутизацию вызовов, обслуживание исходного контекста, ошибки и время жизни экспортированной функции.

**Файлы:** [main.c](embedding/function_rpc/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-get_timer"></a>
#### get_timer

**Тип:** исполняемый C89 без устройств. **README:** [EN](embedding/get_timer/README.md) / [RU](embedding/get_timer/README.ru.md).

Создаёт контекст, устанавливает стандартную библиотеку и синхронно читает
глобальную getTimer без ожидания и планирования callback. Печатает целые
миллисекунды от начала контекста; часы и ограничения описаны в
[EN](../doc/GET_TIMER.md) / [RU](../doc/GET_TIMER.ru.md).

**Файлы:** [main.c](embedding/get_timer/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-object_methods"></a>
#### object_methods

**Тип:** C/C++ — собираемый пример. **README:** [embedding/object_methods/README.md](embedding/object_methods/README.md).

Регистрирует native-функцию, связывает её с объектом и вызывает как метод. Позволяет увидеть, как receiver/self и аргументы отличаются от обычного глобального вызова.

**Файлы:** [example.as](embedding/object_methods/example.as), [main.c](embedding/object_methods/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-script_functions"></a>
#### script_functions

**Тип:** ActionScript — исходник/эскиз для внешнего компилятора. **README:** [embedding/script_functions/README.md](embedding/script_functions/README.md).

Исходник иллюстрирует объявление и вызов AVM1-функции и получение результата через глобальную переменную. README направляет к отдельному байткодному тесту; текстовый AS-парсер в этот пример не входит.

**Файлы:** [example.as](embedding/script_functions/example.as).

[К оглавлению](#оглавление).

<a id="example-embedding-script_methods"></a>
#### script_methods

**Тип:** ActionScript — исходник/эскиз для внешнего компилятора. **README:** [embedding/script_methods/README.md](embedding/script_methods/README.md).

Показывает присваивание функции свойству объекта и вызов через объект. Помогает разобраться с this и методом; это AS-исходник и описание соответствующего регрессионного сценария, а не отдельная C-программа.

**Файлы:** [example.as](embedding/script_methods/example.as).

[К оглавлению](#оглавление).

<a id="example-embedding-timers"></a>
#### timers

**Тип:** исполняемый C89 с необязательным интерактивным ожиданием. **README:** [EN](embedding/timers/README.md) / [RU](embedding/timers/README.ru.md).

Регистрирует native Function через setInterval, явно опрашивает реальные часы и
отменяет запись. Запрашивает время до ближайшего callback без доставки; после
отмены проверяет пустую очередь. Callback использует updateAfterEvent; host читает/
снимает redraw-флаг и проверяет объединение явных запросов. По умолчанию не ждёт; `--wait` позволяет нажать Enter после
секунды для наблюдения callback. Host-счётчики живут дольше pending-вызовов.
[Контракт EN](../doc/TIMERS.md) / [RU](../doc/TIMERS.ru.md).

**Файлы:** [main.c](embedding/timers/main.c), [tutorial_limits.h](embedding/timers/tutorial_limits.h).

[К оглавлению](#оглавление).

<a id="group-embedding-gc"></a>
### gc

<a id="example-embedding-cycle_collection"></a>
#### cycle_collection

**Тип:** Заметка — без отдельного main. **README:** [embedding/cycle_collection/README.md](embedding/cycle_collection/README.md).

Концептуальная заметка о сборке взаимно ссылающихся объектов после исчезновения всех корней. Подходит для объяснения отличия трассирующего GC от подсчёта ссылок; самостоятельного исходника здесь нет.

**Файлы:** отдельного исходника нет; руководство и связанные API перечислены в README.

[К оглавлению](#оглавление).

<a id="example-embedding-gc"></a>
#### gc

**Тип:** C/C++ — собираемый пример. **README:** [embedding/gc/README.md](embedding/gc/README.md).

Создаёт объект, закрепляет его C-корнем, запускает сборку, снимает закрепление и собирает снова. Показывает, когда borrowed [FVM_Object](../src/core/runtime.hpp#L233) перестаёт быть допустимым для доступа.

**Файлы:** [main.c](embedding/gc/main.c), [usage.as](embedding/gc/usage.as).

[К оглавлению](#оглавление).

<a id="example-embedding-manual_collection"></a>
#### manual_collection

**Тип:** Заметка — без отдельного main. **README:** [embedding/manual_collection/README.md](embedding/manual_collection/README.md).

Краткая заметка о ручном запуске GC в безопасной точке и закреплении объектов, которые удерживает хост. Это последовательность действий для интеграции, а не отдельная исполняемая программа.

**Файлы:** отдельного исходника нет; руководство и связанные API перечислены в README.

[К оглавлению](#оглавление).

<a id="example-embedding-mode_tuning"></a>
#### mode_tuning

**Тип:** Заметка — без отдельного main. **README:** [embedding/mode_tuning/README.md](embedding/mode_tuning/README.md).

Объясняет выбор режима GC в диапазоне -100..100 и чтение соответствующего порога. Полезна при настройке компромисса между частотой проверок и объёмом удерживаемой памяти; исходника main нет.

**Файлы:** отдельного исходника нет; руководство и связанные API перечислены в README.

[К оглавлению](#оглавление).

<a id="example-embedding-resurrection"></a>
#### resurrection

**Тип:** Заметка — без отдельного main. **README:** [embedding/resurrection/README.md](embedding/resurrection/README.md).

Описывает возвращение объекта в достижимый граф из __gc и повторную маркировку после финализации. Это концептуальная заметка о контракте финализатора, а не пример с отдельным main.

**Файлы:** отдельного исходника нет; руководство и связанные API перечислены в README.

[К оглавлению](#оглавление).

<a id="group-embedding-graphics"></a>
### graphics

<a id="example-embedding-binary_text"></a>

#### binary_text

Бинарный payload через Base64 и hex / Binary payload through Base64 and hex.

[README EN](embedding/binary_text/README.md) / [RU](embedding/binary_text/README.ru.md).
[main.c](embedding/binary_text/main.c) · [API EN](../doc/BINARY_TEXT.md) / [RU](../doc/BINARY_TEXT.ru.md).

<a id="example-embedding-bitmap_fill"></a>
#### bitmap_fill

**Тип:** C/C++ — собираемый пример. **README:** [embedding/bitmap_fill/README.md](embedding/bitmap_fill/README.md).

Создаёт BitmapData из двух пикселей, использует живой bitmap как заливку MovieClip и рендерит результат. Показывает сохранение GC-корней для удерживаемых объектов и порядок освобождения ресурсов.

**Файлы:** [main.c](embedding/bitmap_fill/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-clip_actions"></a>
#### clip_actions

**Тип:** исполняемый C89 host. **README:** [EN](embedding/clip_actions/README.md) / [RU](embedding/clip_actions/README.ru.md).

Загружает встроенный SWF8 sprite с placement handlers: обычный tick исполняет EnterFrame, затем host выбирает actor и явно доставляет Load. Затем публикует pointer state, рассылает MouseMove по дереву и снимает redraw request. Сравнивает retained-only доставку с общим маршрутом record → native method, проверяя отдельные marker и объединение redraw. Затем публикует held Left, переводит virtual code 37 в SWF selector 1 и доставляет KeyPress с отдельным marker 168. Показывает удержание root/library/code, явную lifecycle policy и проверку marker без окна, input adapter, компилятора или внешнего файла.

**Файлы:** [main.c](embedding/clip_actions/main.c), [clip_action_movie.h](embedding/clip_actions/clip_action_movie.h).

[К оглавлению](#оглавление).

<a id="example-embedding-color_matrix_filter"></a>
#### color_matrix_filter

**Тип:** C/C++ — собираемый пример. **README:** [embedding/color_matrix_filter/README.md](embedding/color_matrix_filter/README.md).

Заполняет двадцать коэффициентов ColorMatrixFilter и меняет красный и синий каналы одного RGBA-пикселя. Демонстрирует копирование матрицы и работу фильтра без большого изображения.

**Файлы:** [main.c](embedding/color_matrix_filter/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-cubic_extrema"></a>
#### cubic_extrema

**Тип:** C89 — собираемый пример. **README:** [EN](embedding/cubic_extrema/README.md) / [RU](embedding/cubic_extrema/README.ru.md).

Native cubic 0,12,-12,0: аналитические экстремумы ±2√3 до и после масштабирования 2^-600. Пять public path API, явный native owner и обычная очистка без VM/GC/графики. Каждая строка исходника объяснена. Не проверяет pixels или managed cubic.

**Файлы:** [main.c](embedding/cubic_extrema/main.c), [example_constants.h](embedding/cubic_extrema/example_constants.h).

<a id="example-embedding-drawing"></a>
#### drawing

**Тип:** ActionScript — исходник/эскиз для внешнего компилятора. **README:** [embedding/drawing/README.md](embedding/drawing/README.md).

AS2-эскиз рисования и заметка об интеграции drawing API. В папке нет самостоятельного C main; её историческое описание не следует читать как перечень всего современного renderer API.

**Файлы:** [example_as2.as](embedding/drawing/example_as2.as).

[К оглавлению](#оглавление).

<a id="example-embedding-geometry"></a>
#### geometry

**Тип:** ActionScript — исходник/эскиз для внешнего компилятора. **README:** [embedding/geometry/README.md](embedding/geometry/README.md).

AS2-исходник использует Point, Matrix и Rectangle: перенос координат, полуоткрытые границы и расширение прямоугольника. Рассчитан на внешний AVM1-компилятор; связан с байткодными тестами геометрии.

**Файлы:** [example_as2.as](embedding/geometry/example_as2.as).

[К оглавлению](#оглавление).

<a id="example-embedding-gradients"></a>
#### gradients

**Тип:** C/C++ — собираемый пример. **README:** [embedding/gradients/README.md](embedding/gradients/README.md).

Создаёт редактируемый прямоугольный путь и линейную красно-синюю заливку, затем печатает центральный RGBA. Показывает матрицу градиента, диапазон stop ratios и владение массивом остановок; графический backend выбирается в DEFS.

**Файлы:** [example_as2.as](embedding/gradients/example_as2.as), [main.c](embedding/gradients/main.c), [stroke.inc](embedding/gradients/stroke.inc), [linear_rgb.inc](embedding/gradients/linear_rgb.inc), [focal.inc](embedding/gradients/focal.inc).

C89 helpers сравнивают spread-обводки, RGB/linearRGB midpoint и signed interior focal по реальным пикселям; путь и буфер сохраняют владение main.

[К оглавлению](#оглавление).

<a id="example-embedding-graphics_atf"></a>

#### graphics_atf

C90: независимое декодирование и атомарная загрузка raw DXT1/ETC1/PVRTC1/ETC2 ATF на CPU /
Decode independent immutable images and atomically upload legacy/versioned raw DXT1/ETC1/PVRTC1/ETC2 ATF textures without scratch for full chains.

**README:** [EN](embedding/graphics_atf/README.md) / [RU](embedding/graphics_atf/README.ru.md).

[main.c](embedding/graphics_atf/main.c) · [API](../doc/GRAPHICS_ATF.md) / [RU](../doc/GRAPHICS_ATF.ru.md).

<a id="example-embedding-graphics_atf_queue"></a>

#### graphics_atf_queue

C90: фоновая очередь с копией входа, лимитом, передачей изображения и публикацией владельцем /
Background CPU queue, input snapshot, admission caps, transferred image and owner publication.

**README:** [EN](embedding/graphics_atf_queue/README.md) / [RU](embedding/graphics_atf_queue/README.ru.md).

[main.c](embedding/graphics_atf_queue/main.c) · [API](../doc/FVM_GRAPHICS_ATF_QUEUE_CREATE.md) / [RU](../doc/FVM_GRAPHICS_ATF_QUEUE_CREATE.ru.md).

<a id="example-embedding-graphics_depth"></a>

#### graphics_depth

C90: D24S8, затенение дальних треугольников, независимая очистка и операции stencil /
D24S8, occlusion of far triangles, independent stencil clear and actions on depth fail.

**README:** [EN](embedding/graphics_depth/README.md) / [RU](embedding/graphics_depth/README.ru.md).

[main.c](embedding/graphics_depth/main.c) · [API](../doc/GRAPHICS_DEPTH.md) / [RU](../doc/GRAPHICS_DEPTH.ru.md).

<a id="example-embedding-graphics_draw"></a>

#### graphics_draw

Эталонное рисование индексированного треугольника AGAL, выборка из текстуры и два прохода RTT с проверкой пикселей /
Indexed AGAL triangle, texture sampling and two-pass RTT with exact reference pixels.

**README:** [EN](embedding/graphics_draw/README.md) / [RU](embedding/graphics_draw/README.ru.md).

[main.c](embedding/graphics_draw/main.c) · [API](../doc/GRAPHICS_DRAW.md) / [RU](../doc/GRAPHICS_DRAW.ru.md) · [RTT](../doc/GRAPHICS_RENDER_TEXTURE.md) / [RU](../doc/GRAPHICS_RENDER_TEXTURE.ru.md).

<a id="example-embedding-graphics_multisample"></a>

#### graphics_multisample

C90: настроить 4x пробы и проверить D24S8 и resolve / configure 4x samples and inspect D24S8 and resolve.

**README:** [EN](embedding/graphics_multisample/README.md) / [RU](embedding/graphics_multisample/README.ru.md).

[main.c](embedding/graphics_multisample/main.c) · [API](../doc/GRAPHICS_MULTISAMPLE.md) / [RU](../doc/GRAPHICS_MULTISAMPLE.ru.md).

<a id="example-embedding-graphics_program"></a>

#### graphics_program

C90: создать пару AGAL1, вычислить цвет без GPU и освободить ресурс /
Create an AGAL1 pair, evaluate color without GPU and release the resource.

**README:** [EN](embedding/graphics_program/README.md) / [RU](embedding/graphics_program/README.ru.md).

[main.c](embedding/graphics_program/main.c) · [API](../doc/GRAPHICS_PROGRAM.md) / [RU](../doc/GRAPHICS_PROGRAM.ru.md).

<a id="example-embedding-graphics_buffers"></a>

#### graphics_buffers

Типизированные буферы собственного треугольника, разметка и загрузка без рисования /
Typed buffers for an original triangle, layout and uploads without drawing.

**README:** [EN](embedding/graphics_buffers/README.md) / [RU](embedding/graphics_buffers/README.ru.md).

[main.c](embedding/graphics_buffers/main.c) · [Create](../doc/FVM_GRAPHICS_BUFFER_CREATE_TYPED.md) · [Info](../doc/FVM_GRAPHICS_BUFFER_INFO.md) · [Upload](../doc/FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md) · [Vertex attributes](../doc/GRAPHICS_VERTEX.md) / [RU](../doc/GRAPHICS_VERTEX.ru.md).

<a id="example-embedding-graphics_mesh"></a>
#### graphics_mesh

**Тип / Type:** исполняемый C89 / runnable C89.
**README:** [EN](embedding/graphics_mesh/README.md) / [RU](embedding/graphics_mesh/README.ru.md).

Четырёхугольник из двух треугольников, culling, текстурная координата UVT, объединение контуров. Two-triangle quad, culling, UVT sample and outline union.

[main.c](embedding/graphics_mesh/main.c), [Mesh API](../doc/FVM_GRAPHICS_MESH_BUILD.md) / [RU](../doc/FVM_GRAPHICS_MESH_BUILD.ru.md), [Sample API](../doc/FVM_GRAPHICS_MESH_SAMPLE.md) / [RU](../doc/FVM_GRAPHICS_MESH_SAMPLE.ru.md), [Outline API](../doc/FVM_GRAPHICS_MESH_OUTLINE.md) / [RU](../doc/FVM_GRAPHICS_MESH_OUTLINE.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-graphics_mesh_draw"></a>
#### graphics_mesh_draw

**Тип / Type:** исполняемый C89 / runnable C89.
**README:** [EN](embedding/graphics_mesh_draw/README.md) / [RU](embedding/graphics_mesh_draw/README.ru.md).

RGBA-текстура на двух треугольниках, общая диагональ, проверка четырёх квадрантов и транзакционного лимита. RGBA texture on two triangles, shared diagonal, four quadrant checks and a transactional work cap.

[main.c](embedding/graphics_mesh_draw/main.c), [Mesh API](../doc/FVM_GRAPHICS_MESH_BUILD.md) / [RU](../doc/FVM_GRAPHICS_MESH_BUILD.ru.md), [Draw API](../doc/FVM_GRAPHICS_MESH_DRAW.md) / [RU](../doc/FVM_GRAPHICS_MESH_DRAW.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-graphics_mesh_project"></a>
#### graphics_mesh_project

**README:** [EN](embedding/graphics_mesh_project/README.md) / [RU](embedding/graphics_mesh_project/README.ru.md).

Проекция и отсечение mesh без VM; численная выборка UVT. / Projection and clipping without a VM; numeric UVT sampling.

[main.c](embedding/graphics_mesh_project/main.c), [API](../doc/FVM_GRAPHICS_MESH_PROJECT_DEVICE.md) / [RU](../doc/FVM_GRAPHICS_MESH_PROJECT_DEVICE.ru.md).

---

<a id="example-embedding-graphics_mesh_record"></a>
#### graphics_mesh_record

**Тип / Type:** исполняемый C++98 / runnable C++98.
**README:** [EN](embedding/graphics_mesh_record/README.md) / [RU](embedding/graphics_mesh_record/README.ru.md).

Независимая запись текстуры и геометрии, повторный вывод после освобождения исходных данных. Detached geometry and texture recording, replay after source release.

[main.cpp](embedding/graphics_mesh_record/main.cpp), [Record API](../doc/FVM_MOVIE_RASTER_MESH.md) / [RU](../doc/FVM_MOVIE_RASTER_MESH.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-graphics_mesh_transform"></a>
#### graphics_mesh_transform

**Тип / Type:** исполняемый C89 / runnable C89.
**README:** [EN](embedding/graphics_mesh_transform/README.md) / [RU](embedding/graphics_mesh_transform/README.ru.md).

Affine-копия, отражение и сохранение UV. Affine copy, reflection and UV preservation.

[main.c](embedding/graphics_mesh_transform/main.c), [Copy API](../doc/FVM_GRAPHICS_MESH_COPY_AFFINE.md) / [RU](../doc/FVM_GRAPHICS_MESH_COPY_AFFINE.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-graphics_path"></a>
#### graphics_path

**Тип / Type:** C89, исполняемый / runnable.
**README:** [EN](embedding/graphics_path/README.md) / [RU](embedding/graphics_path/README.ru.md).

Декодирование двух контуров, публикация в клипах, GC, winding, ошибки и кубика. Decode two contours, publish to clips, collect garbage, winding, errors and cubic paths.

[main.c](embedding/graphics_path/main.c), [Numeric API](../doc/FVM_GRAPHICS_PATH_BUILD.md) / [RU](../doc/FVM_GRAPHICS_PATH_BUILD.ru.md), [Clip API](../doc/FVM_GRAPHICS_CLIP_DRAW_PATH.md) / [RU](../doc/FVM_GRAPHICS_CLIP_DRAW_PATH.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-graphics_textures"></a>
#### graphics_textures

**Тип / Type:** исполняемый C89 / runnable C89.
**README:** [EN](embedding/graphics_textures/README.md) / [RU](embedding/graphics_textures/README.ru.md).

Плотное хранилище mip/cube RGBA8, проверка смещений и выборка направления куба / Packed RGBA8 mip/cube storage, checked offsets and cube direction sampling.

[main.c](embedding/graphics_textures/main.c) · [API](../doc/GRAPHICS_TEXTURE.md) / [RU](../doc/GRAPHICS_TEXTURE.ru.md).

<a id="example-embedding-graphics_path_vector"></a>
#### graphics_path_vector

**Тип / Type:** C++98, внутренний исполняемый / internal runnable.
**README:** [EN](embedding/graphics_path_vector/README.md) / [RU](embedding/graphics_path_vector/README.ru.md).

Транзакционное добавление в живые векторы, копирование координат, ошибки и декодирование после GC. Transactional append to live vectors, coordinate copy, errors and decoding after GC.

[main.cpp](embedding/graphics_path_vector/main.cpp), [C ABI](../doc/FVM_GRAPHICS_PATH_VECTOR_APPEND.md) / [RU](../doc/FVM_GRAPHICS_PATH_VECTOR_APPEND.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-graphics_triangles"></a>
#### graphics_triangles

**Тип / Type:** C89, исполняемый / runnable.
**README:** [EN](embedding/graphics_triangles/README.md) / [RU](embedding/graphics_triangles/README.ru.md).

Публикация mesh в клип, culling, GC, проверка чужого контекста и индексов. Publish a mesh to a clip, culling, GC, foreign context and index validation.

[main.c](embedding/graphics_triangles/main.c), [C API](../doc/FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.md) / [RU](../doc/FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-image_codecs"></a>
#### image_codecs

**Тип:** C/C++ — собираемый пример. **README:** [embedding/image_codecs/README.md](embedding/image_codecs/README.md).

Разбирает и растеризует SVG и использует подключённую PNG-библиотеку. Демонстрирует обмен буферами изображения и освобождение SVG; доступность зависит от выбранных библиотек и профиля.

**Файлы:** [main.c](embedding/image_codecs/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-image_codecs_loading"></a>
#### image_codecs_loading

Исполняемый C89 без SDL/сети: immutable PNG, image/resource API, pin/GC, RGBA pixel
check, unload и сохранение own data. [README EN](embedding/image_codecs_loading/README.md) /
[RU](embedding/image_codecs_loading/README.ru.md), [C](embedding/image_codecs_loading/main.c),
[PNG payload](embedding/image_codecs_loading/picture.inc), [генератор](embedding/image_codecs_loading/make_picture.py).

<a id="example-embedding-media"></a>
#### media

**Тип:** ActionScript — исходник/эскиз для внешнего компилятора. **README:** [embedding/media/README.md](embedding/media/README.md).

AS2-эскиз Sound/Video и заметка о подключении медиа backend. В этой папке нет запускаемого C-примера; поддержка конкретных операций проверяется отдельно по документации подсистемы.

**Файлы:** [example_as2.as](embedding/media/example_as2.as).

[К оглавлению](#оглавление).

<a id="example-embedding-microphone_reference"></a>
#### microphone_reference

**Тип / Type:** C90, публичный API владельца / Public owner API.

Запрос подавления эха и необязательная опора PCM, без открытия устройства.
Echo preference and optional played PCM reference without opening a device.

[README EN](embedding/microphone_reference/README.md) / [RU](embedding/microphone_reference/README.ru.md).
[main.c](embedding/microphone_reference/main.c) · [API EN](../doc/FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.md) / [RU](../doc/FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.ru.md).

<a id="example-embedding-movie_raster_poll"></a>
#### movie_raster_poll

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/movie_raster_poll/README.md) / [RU](embedding/movie_raster_poll/README.ru.md).

Захват сцены из AS3, вывод после уничтожения VM, отказ подготовки и последнего отсчёта, учёт команд и атомарный повтор. AS3 scene capture, replay after VM destruction, preparation and last-sample refusal, operation accounting and atomic retry.

[main.c](embedding/movie_raster_poll/main.c) · [RasterShaderPollMovie.as](embedding/movie_raster_poll/RasterShaderPollMovie.as) · [API EN](../doc/FVM_MOVIE_RASTER_DRAW_SHADER_POLL.md) / [RU](../doc/FVM_MOVIE_RASTER_DRAW_SHADER_POLL.ru.md) · [Work API EN](../doc/FVM_MOVIE_RASTER_DRAW_SHADER_WORK_POLL.md) / [RU](../doc/FVM_MOVIE_RASTER_DRAW_SHADER_WORK_POLL.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-movieclip"></a>
#### movieclip

**Тип:** исполняемый C89 и отдельный AS2-эскиз. **README:** [EN](embedding/movieclip/README.md) / [RU](embedding/movieclip/README.ru.md).

C89 host останавливает однокадровый MovieClip, регистрирует onEnterFrame и запрашивает три ticks с общим бюджетом пяти единиц. Два callback сохраняются после [FVM_ERROR](../include/flashvm/flashvm.h#L45); следующий внешний вызов получает свежий бюджет. Отдельный runtime затем создаёт high/low/middle не по глубине и проверяет low/middle/high с конечным бюджетом. Затем рисует пустую сцену в память host и проверяет отсутствие новых timeline callbacks. Третий независимый runtime исполняет действия кадра два дважды с отдельными бюджетами по пять единиц, сохраняя playhead один и ноль tick callbacks. Связанный [контракт снимков сцены](../doc/SCENE_CONTROLS.ru.md) объясняет private mutation fixtures, не выполняемые этим примером. Четвёртый загружает End-only DoInitAction: первый tick требует пять единиц, следующие два вместе укладываются в четыре. Пятый проверяет [атомарную очистку содержимого](../doc/MOVIE_UNLOAD.ru.md): экземпляр и его собственное свойство сохраняются; физическая принадлежность проверяется без скриптовых getters. Это пример частичного выполнения и сортировки без автоматического replay, без графического устройства. Отдельный AS2-файл остаётся эскизом для внешнего компилятора.

**Файлы:** [main.c](embedding/movieclip/main.c), [tutorial_limits.h](embedding/movieclip/tutorial_limits.h), [example_as2.as](embedding/movieclip/example_as2.as).

[К оглавлению](#оглавление).

<a id="example-embedding-parallel_render"></a>
#### parallel_render

**Тип:** C/C++ — собираемый пример. **README:** [embedding/parallel_render/README.md](embedding/parallel_render/README.md).

Показывает пакет с ожиданием и постоянную фоновую очередь, передачу владения снимком и получение готовых пикселей. [Подробно по-русски](embedding/parallel_render/README.ru.md).

**Файлы:** [example.as](embedding/parallel_render/example.as), [main.c](embedding/parallel_render/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_affine_grid"></a>
#### pbj_affine_grid

C90: аффинная и отображаемая сетка / Affine and mapped PBJ grid.

**README:** [EN](embedding/pbj_affine_grid/README.md) / [RU](embedding/pbj_affine_grid/README.ru.md).

[main.c](embedding/pbj_affine_grid/main.c) · [API](../doc/FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.md) / [RU](../doc/FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.ru.md).

<a id="example-embedding-pbj_filter"></a>
#### pbj_filter

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_filter/README.md) / [RU](embedding/pbj_filter/README.ru.md).

Вычисляет расширенный прямоугольник и сетку фильтра с отсечением без растра. Computes extended filter bounds and clipped sample grid without a bitmap.

[main.c](embedding/pbj_filter/main.c) · [API EN](../doc/PBJ_FILTER_BOUNDS.md) / [RU](../doc/PBJ_FILTER_BOUNDS.ru.md) · [Grid EN](../doc/FVM_PBJ_FILTER_EXTENDED_GRID.md) / [RU](../doc/FVM_PBJ_FILTER_EXTENDED_GRID.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_filter_render"></a>
#### pbj_filter_render

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_filter_render/README.md) / [RU](embedding/pbj_filter_render/README.ru.md).

Исполняет PBJ над растровым слоем без VM с частными буферами. Runs PBJ over a native raster layer without VM using private buffers.

[main.c](embedding/pbj_filter_render/main.c) · [C API EN](../doc/FVM_PBJ_FILTER_RENDER_RGBA8.md) / [RU](../doc/FVM_PBJ_FILTER_RENDER_RGBA8.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_filter_textures"></a>
#### pbj_filter_textures

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_filter_textures/README.md) / [RU](embedding/pbj_filter_textures/README.ru.md).

Дополнительные текстуры по индексам PBJ, нулевая рамка и атомарный RGBA8-результат. Bind additional textures by PBJ wire indices, zero border and atomic RGBA8 output.

**API:** [`fvm_pbj_filter_texture_set_init`](../include/flashvm/pbj_filter_textures.h#L42), [`fvm_pbj_filter_texture_set_sample`](../include/flashvm/pbj_filter_textures.h#L59), [`fvm_pbj_filter_render_rgba8`](../include/flashvm/pbj_filter_render.h#L60).

[main.c](embedding/pbj_filter_textures/main.c) · [Binding EN](../doc/FVM_PBJ_FILTER_TEXTURE_SET_INIT.md) / [RU](../doc/FVM_PBJ_FILTER_TEXTURE_SET_INIT.ru.md) · [Callback EN](../doc/FVM_PBJ_FILTER_TEXTURE_SET_SAMPLE.md) / [RU](../doc/FVM_PBJ_FILTER_TEXTURE_SET_SAMPLE.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_float"></a>
#### pbj_float

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_float/README.md) / [RU](embedding/pbj_float/README.ru.md).

Формирует PBJ с константой 2.0, компилирует собственный float-план и вычисляет сырой отсчёт. Builds PBJ with constant 2.0, compiles an independent float plan and evaluates a raw sample.

[main.c](embedding/pbj_float/main.c), [Plan API](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_flow"></a>
#### pbj_flow

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_flow/README.md) / [RU](embedding/pbj_flow/README.ru.md).

IF/ELSE и проверка инициализации PBJ. PBJ IF/ELSE and definite assignment.

[main.c](embedding/pbj_flow/main.c) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_grid"></a>
#### pbj_grid

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_grid/README.md) / [RU](embedding/pbj_grid/README.ru.md).

Собирает константный PBJ и вычисляет сетку 2 × 2. Builds constant PBJ and evaluates a 2 × 2 grid.

[main.c](embedding/pbj_grid/main.c) · [C API EN](../doc/FVM_PBJ_FLOAT_GRID_RUN.md) / [RU](../doc/FVM_PBJ_FLOAT_GRID_RUN.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_info"></a>
#### pbj_info

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_info/README.md) / [RU](embedding/pbj_info/README.ru.md).

Формирует PBJ с параметром gain и метаданными defaultValue, читает тип и значение через C API. Builds PBJ with gain and defaultValue metadata, reads type and value through C API.

[main.c](embedding/pbj_info/main.c), [Metadata API](../doc/PBJ_INFO.md) / [RU](../doc/PBJ_INFO.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_integer"></a>
#### pbj_integer

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_integer/README.md) / [RU](embedding/pbj_integer/README.ru.md).

Проверенная арифметика signed32 и историческое NOT. Checked signed32 arithmetic and historical NOT.

[main.c](embedding/pbj_integer/main.c) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_math"></a>
#### pbj_math

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_math/README.md) / [RU](embedding/pbj_math/README.ru.md).

Вычисляет корень программой PBJ и проверяет откат. Evaluates square root with PBJ and checks rollback.

[main.c](embedding/pbj_math/main.c) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_matrix"></a>
#### pbj_matrix

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_matrix/README.md) / [RU](embedding/pbj_matrix/README.ru.md).

Вычисляет произведение матрицы на вектор PBJ. Evaluates a PBJ matrix-vector product.

[main.c](embedding/pbj_matrix/main.c) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_number"></a>
#### pbj_number

**Тип / Type:** исполняемый / runnable C90.
**README:** [EN](embedding/pbj_number/README.md) / [RU](embedding/pbj_number/README.ru.md).

C90: точные входы signed32 / Exact signed32 inputs. Смешанный числовой план с независимыми банками / Mixed numeric plan with independent banks.

[main.c](embedding/pbj_number/main.c) · [API EN](../doc/PBJ_NUMBER_PLAN.md) / [RU](../doc/PBJ_NUMBER_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_player10"></a>
#### pbj_player10

**Тип / Type:** исполняемый / runnable C90.
**README:** [EN](embedding/pbj_player10/README.md) / [RU](embedding/pbj_player10/README.ru.md).

C90: явный исторический профиль PBJ / Explicit historical PBJ profile.

[main.c](embedding/pbj_player10/main.c) · [API EN](../doc/FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.md) / [RU](../doc/FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_prepare"></a>
#### pbj_prepare

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_prepare/README.md) / [RU](embedding/pbj_prepare/README.ru.md).

Прерывает компиляцию PBJ до публикации плана, повторяет подготовку и проверяет результат. Interrupts PBJ compilation before publishing a plan, retries preparation and checks the result.

[main.c](embedding/pbj_prepare/main.c) · [API EN](../doc/PBJ_PREPARE_POLL.md) / [RU](../doc/PBJ_PREPARE_POLL.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_records"></a>
#### pbj_records

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_records/README.md) / [RU](embedding/pbj_records/README.ru.md).

Формирует две записи PBJ в памяти, читает неизменяемый каталог и освобождает владеющий объект. Builds two PBJ records in memory, reads their immutable directory and releases the owner. Без исполнения шейдера / no shader execution.

[main.c](embedding/pbj_records/main.c), [PBJ API](../doc/PBJ_RECORDS.md) / [RU](../doc/PBJ_RECORDS.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_rgba"></a>
#### pbj_rgba

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_rgba/README.md) / [RU](embedding/pbj_rgba/README.ru.md).

Преобразует RGB-отсчёты и копирует отсечённый RGBA со строковым шагом. Converts RGB samples and copies clipped pitched RGBA.

[main.c](embedding/pbj_rgba/main.c) · [C API EN](../doc/FVM_PBJ_FLOAT_RGBA8.md) / [RU](../doc/FVM_PBJ_FLOAT_RGBA8.ru.md) · [Texture EN](../doc/FVM_PBJ_RGBA8_TEXTURE.md) / [RU](../doc/FVM_PBJ_RGBA8_TEXTURE.ru.md) · [Region EN](../doc/FVM_PBJ_FLOAT_RGBA8_REGION.md) / [RU](../doc/FVM_PBJ_FLOAT_RGBA8_REGION.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_sample_plan"></a>
#### pbj_sample_plan

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_sample_plan/README.md) / [RU](embedding/pbj_sample_plan/README.ru.md).

Формирует PBJ с текстурой, выполняет сетку через функцию выборки. Builds a textured PBJ and runs a grid using a sampling callback.

[main.c](embedding/pbj_sample_plan/main.c) · [API EN](../doc/PBJ_SAMPLE_PLAN.md) / [RU](../doc/PBJ_SAMPLE_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_shader_layer"></a>
#### pbj_shader_layer

**Тип / Type:** исполняемый C++98 / runnable C++98.
**README:** [EN](embedding/pbj_shader_layer/README.md) / [RU](embedding/pbj_shader_layer/README.ru.md).

Записывает и воспроизводит независимый слой PBJ за пределами окна. Records and replays a detached offscreen PBJ layer.

[main.cpp](embedding/pbj_shader_layer/main.cpp) · [Guide EN](../doc/PBJ_SHADER_LAYER.md) / [RU](../doc/PBJ_SHADER_LAYER.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_typed"></a>
#### pbj_typed

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_typed/README.md) / [RU](embedding/pbj_typed/README.ru.md).

Преобразование float в int и сравнение PBJ. PBJ float-to-int conversion and comparison.

[main.c](embedding/pbj_typed/main.c) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-pbj_vector"></a>
#### pbj_vector

**Тип / Type:** исполняемый C90 / runnable C90.
**README:** [EN](embedding/pbj_vector/README.md) / [RU](embedding/pbj_vector/README.ru.md).

Вычисляет длину вектора с разными арностями программы PBJ. Computes vector length with different PBJ program arities.

[main.c](embedding/pbj_vector/main.c) · [API EN](../doc/PBJ_FLOAT_PLAN.md) / [RU](../doc/PBJ_FLOAT_PLAN.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-projective_paint"></a>
#### projective_paint

**README:** [EN](embedding/projective_paint/README.md) / [RU](embedding/projective_paint/README.ru.md).

Подготовка обратной карты и выборка без VM. / Prepare and sample the inverse map without a VM.

[main.c](embedding/projective_paint/main.c), [API](../doc/FVM_PROJECTIVE_PAINT.md) / [RU](../doc/FVM_PROJECTIVE_PAINT.ru.md).

---

<a id="example-embedding-scene3d_bounds"></a>

#### scene3d_bounds

**README:** [EN](embedding/scene3d_bounds/README.md) / [RU](embedding/scene3d_bounds/README.ru.md).

Границы проекции нативного клипа и возврат к 2D. Projected native clip bounds and restoration of 2D.

[main.c](embedding/scene3d_bounds/main.c), [API](../doc/FVM_SCENE3D_CLIP_STAGE_BOUNDS.md) / [RU](../doc/FVM_SCENE3D_CLIP_STAGE_BOUNDS.ru.md).

<a id="example-embedding-scene3d_clip"></a>
#### scene3d_clip

**Тип / Type:** исполняемый C89 / runnable C89.
**README:** [EN](embedding/scene3d_clip/README.md) / [RU](embedding/scene3d_clip/README.ru.md).

Пространственная поза родителя, проекция точки реального потомка и возврат к affine. Parent pose, projection of a live child and return to affine.
[main.c](embedding/scene3d_clip/main.c), [get translation](../doc/FVM_SCENE3D_CLIP_GET_TRANSLATION.md) / [RU](../doc/FVM_SCENE3D_CLIP_GET_TRANSLATION.ru.md), [set translation](../doc/FVM_SCENE3D_CLIP_SET_TRANSLATION.md) / [RU](../doc/FVM_SCENE3D_CLIP_SET_TRANSLATION.ru.md), [API guide](../doc/SCENE3D_CLIP.md) / [RU](../doc/SCENE3D_CLIP.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-scene3d_clip_rect"></a>

#### scene3d_clip_rect

**README:** [EN](embedding/scene3d_clip_rect/README.md) / [RU](embedding/scene3d_clip_rect/README.ru.md).

Отсечение по глубине и viewport до деления. Clip against depth and viewport before division.

[main.c](embedding/scene3d_clip_rect/main.c), [fvm_scene3d_clip_rect](../doc/FVM_SCENE3D_CLIP_RECT.md) / [RU](../doc/FVM_SCENE3D_CLIP_RECT.ru.md).

<a id="example-embedding-scene3d_copy"></a>

#### scene3d_copy

**README:** [EN](embedding/scene3d_copy/README.md) / [RU](embedding/scene3d_copy/README.ru.md).

C89: независимые матрицы, цвет и сохранение камеры назначения. C89: independent matrices, color and preserved destination camera.

[main.c](embedding/scene3d_copy/main.c), [copy_transform](../doc/FVM_SCENE3D_CLIP_COPY_TRANSFORM.md) / [RU](../doc/FVM_SCENE3D_CLIP_COPY_TRANSFORM.ru.md).

<a id="example-embedding-scene3d_hit"></a>
#### scene3d_hit
**README:** [EN](embedding/scene3d_hit/README.md) / [RU](embedding/scene3d_hit/README.ru.md).

[main.c](embedding/scene3d_hit/main.c), [fvm_scene3d_clip_hit_shape](../doc/FVM_SCENE3D_CLIP_HIT_SHAPE.md) / [RU](../doc/FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md).

<a id="example-embedding-scene3d_input"></a>

#### scene3d_input

**README:** [EN](embedding/scene3d_input/README.md) / [RU](embedding/scene3d_input/README.ru.md).

Собственные контуры и обратный луч. Own paths and inverse ray.

[main.c](embedding/scene3d_input/main.c), [API](../doc/FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md) / [RU](../doc/FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.ru.md).

<a id="example-embedding-scene3d_path"></a>

#### scene3d_path

**README:** [EN](embedding/scene3d_path/README.md) / [RU](embedding/scene3d_path/README.ru.md).

Перспективная проекция контуров к сцене и отсечение / Project and clip filled vector contours.

[main.c](embedding/scene3d_path/main.c), [fvm_scene3d_project_fill_path](../doc/FVM_SCENE3D_PROJECT_FILL_PATH.md) / [RU](../doc/FVM_SCENE3D_PROJECT_FILL_PATH.ru.md).

<a id="example-embedding-scene3d_path_device"></a>

#### scene3d_path_device

**README:** [EN](embedding/scene3d_path_device/README.md) / [RU](embedding/scene3d_path_device/README.ru.md).

Проекция пути с affine хоста. Project a path with the host affine.

[main.c](embedding/scene3d_path_device/main.c), [fvm_scene3d_project_fill_path_device](../doc/FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md) / [RU](../doc/FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md).

<a id="example-embedding-scene3d_pick"></a>
#### scene3d_pick

**Тип / Type:** исполняемый C89 / runnable C89.
**README:** [EN](embedding/scene3d_pick/README.md) / [RU](embedding/scene3d_pick/README.ru.md).

Вложенные матрицы, камера и обратный выбор наклонной локальной плоскости. Nested matrices, camera and inverse picking of a tilted local plane.
[main.c](embedding/scene3d_pick/main.c), [API guide](../doc/SCENE3D_MATH.md) / [RU](../doc/SCENE3D_MATH.ru.md).

[К оглавлению](#оглавление).

<a id="example-embedding-scene3d_plane"></a>
#### scene3d_plane
**README:** [EN](embedding/scene3d_plane/README.md) / [RU](embedding/scene3d_plane/README.ru.md).

[main.c](embedding/scene3d_plane/main.c), [prepare](../doc/FVM_SCENE3D_PLANE_PREPARE.md) / [RU](../doc/FVM_SCENE3D_PLANE_PREPARE.ru.md), [bounds](../doc/FVM_SCENE3D_PLANE_BOUNDS.md) / [RU](../doc/FVM_SCENE3D_PLANE_BOUNDS.ru.md), [project](../doc/FVM_SCENE3D_PLANE_PROJECT.md) / [RU](../doc/FVM_SCENE3D_PLANE_PROJECT.ru.md), [unproject](../doc/FVM_SCENE3D_PLANE_UNPROJECT.md) / [RU](../doc/FVM_SCENE3D_PLANE_UNPROJECT.ru.md).

<a id="example-embedding-scene3d_points"></a>

#### scene3d_points

**README:** [EN](embedding/scene3d_points/README.md) / [RU](embedding/scene3d_points/README.ru.md).

Снимок мировой матрицы и камеры, проекция, обратное пересечение, переход к affine. World/camera snapshot, projection, inverse plane, return to affine.

[main.c](embedding/scene3d_points/main.c), [projection_state](../doc/FVM_SCENE3D_CLIP_PROJECTION_STATE.md) / [RU](../doc/FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md).

<a id="example-embedding-scene3d_projection"></a>

#### scene3d_projection

**README:** [EN](embedding/scene3d_projection/README.md) / [RU](embedding/scene3d_projection/README.ru.md).

C89: числовая камера родителя и переопределение у потомка. C89: parent's numeric camera and child's override.

[main.c](embedding/scene3d_projection/main.c), [get](../doc/FVM_SCENE3D_CLIP_GET_PROJECTION.md) / [RU](../doc/FVM_SCENE3D_CLIP_GET_PROJECTION.ru.md), [set](../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.md) / [RU](../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md), [resolve](../doc/FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.md) / [RU](../doc/FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.ru.md).

<a id="example-embedding-sound_pcm_extract"></a>
#### sound_pcm_extract

**README:** [EN](embedding/sound_pcm_extract/README.md) / [RU](embedding/sound_pcm_extract/README.ru.md).

C89: преобразовать mono S16 в stereo float32 44,1 кГц без VM. / Convert mono S16 to stereo float32 44.1 kHz without a VM.

[main.c](embedding/sound_pcm_extract/main.c), [API](../doc/FVM_SOUND_PCM_EXTRACT.md) / [RU](../doc/FVM_SOUND_PCM_EXTRACT.ru.md).

<a id="example-embedding-sound_sample_data"></a>
#### sound_sample_data

**README:** [EN](embedding/sound_sample_data/README.md) / [RU](embedding/sound_sample_data/README.ru.md).

C89: декодировать стереоблок float32 в S16 без VM. / Decode a stereo float32 block to S16 without a VM.

[main.c](embedding/sound_sample_data/main.c), [API](../doc/FVM_SOUND_SAMPLE_DATA_PCM.md) / [RU](../doc/FVM_SOUND_SAMPLE_DATA_PCM.ru.md).

<a id="example-embedding-stage_quality"></a>

#### stage_quality

**Тип:** C89 — собираемый пример. **README:** [embedding/stage_quality/README.md](embedding/stage_quality/README.md).

Рисует непрозрачный треугольник с дробными координатами в HIGH, выполняет реальный
AVM1 ToggleQuality и повторяет отрисовку в LOW. Печатает количество пикселей с
промежуточной альфой, демонстрируя отличие сглаживания от прозрачности краски.
Использует контекстную политику, без глобального состояния; требует AGG/Cairo,
а NO_GRAPHICS явно сообщает об отключённом renderer.
Именованные `_quality`/`_highquality` демонстрируют запись строкового качества и чтение его числового представления через обычный object API.


**Файлы:** [main.c](embedding/stage_quality/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-enhanced_microphone"></a>

#### enhanced_microphone

Обмен с адаптером захвата / Owner capture negotiation.
[README EN](embedding/enhanced_microphone/README.md) / [RU](embedding/enhanced_microphone/README.ru.md).
[main.c](embedding/enhanced_microphone/main.c), [API](../doc/AVM2_MICROPHONE_ENHANCED.md).

<a id="example-embedding-stage_video"></a>

#### stage_video

C90: объявляет независимые плоскости, задаёт геометрию и проверяет пустой
кадр и очистку. / Configure independent video planes, placement, empty
snapshot and cleanup. No MEDIA or native window dependency.

[README EN](embedding/stage_video/README.md) / [RU](embedding/stage_video/README.ru.md).
[main.c](embedding/stage_video/main.c), [API](../doc/STAGE_VIDEO_PLANES.md) / [RU](../doc/STAGE_VIDEO_PLANES.ru.md), [CPU-композиция](../doc/FVM_STAGE_VIDEO_COMPOSITE.ru.md).

<a id="example-embedding-stroke_outline"></a>
#### stroke_outline

**README:** [EN](embedding/stroke_outline/README.md) / [RU](embedding/stroke_outline/README.ru.md).

Локальное покрытие, проекция, точечная проверка без VM. / Local stroke union, projection and point query without VM.

[main.c](embedding/stroke_outline/main.c), [API](../doc/FVM_PATH_STROKE_OUTLINE.md) / [RU](../doc/FVM_PATH_STROKE_OUTLINE.ru.md).

---

<a id="example-embedding-stroke_styles"></a>
#### stroke_styles

**Тип:** C89 — собираемый пример. **README:** [EN](embedding/stroke_styles/README.md) / [RU](embedding/stroke_styles/README.ru.md).

Вызывает расширенный script lineStyle, рисует square/bevel линию и проверяет getBounds,
точечный shape hitTest и непрозрачный угол торца. Явно удерживает clip и временный
bounds через GC-корни. Затем проверяет аналитические round-границы quadratic-кривой
с одиночным moveTo вне штриха и заменой корня результата, затем точные
butt/bevel-границы осевой, диагональной и компактной дробной quadratic-команды. В NO_GRAPHICS сохраняет геометрические проверки без устройства.

**Файлы:** [main.c](embedding/stroke_styles/main.c).

[К оглавлению](#оглавление).

<a id="group-embedding-input"></a>
### input

<a id="example-embedding-event_work_budget"></a>
#### event_work_budget

**Тип:** исполняемый C89 без устройств. **README:** [EN](embedding/event_work_budget/README.md) / [RU](embedding/event_work_budget/README.ru.md).

Общий бюджет Mouse-события: три слушателя, один завершённый callback, ошибка
перед вторым и сохранённая опубликованная позиция. Показывает pin при построении,
сильную регистрацию и cleanup без автоматического повторения события.
[Контракт EN](../doc/INPUT_EVENT_BUDGET.md) / [RU](../doc/INPUT_EVENT_BUDGET.ru.md).

**Файлы:** [main.c](embedding/event_work_budget/main.c), [tutorial_limits.h](embedding/event_work_budget/tutorial_limits.h) — локальные пределы примера.

[К оглавлению](#оглавление).

<a id="example-embedding-gesture_dispatch"></a>
#### gesture_dispatch

**Тип:** C/C++ — собираемый пример. **README:** [embedding/gesture_dispatch/README.md](embedding/gesture_dispatch/README.md).

Сопоставляет распознанный двухпальцевый tap с правой кнопкой мыши и синхронно передаёт событие C callback. Показывает именно host dispatch; сопровождающий AS-файл является отдельным эскизом.

**Файлы:** [example_as2.as](embedding/gesture_dispatch/example_as2.as), [main.c](embedding/gesture_dispatch/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-host_gestures"></a>
#### host_gestures

Хост C90 явно доставляет распознанные жесты, проверяет декларации и общий буфер FIFO. C90 host explicitly injects recognized gestures, declaration and shared FIFO.

**README:** [EN](embedding/host_gestures/README.md) / [RU](embedding/host_gestures/README.ru.md).

[main.c](embedding/host_gestures/main.c) · [API EN](../doc/AVM2_GESTURE_EVENTS.md) / [RU](../doc/AVM2_GESTURE_EVENTS.ru.md).

<a id="example-embedding-gesture_recognizer"></a>
#### gesture_recognizer

**Тип:** C/C++ — собираемый пример. **README:** [embedding/gesture_recognizer/README.md](embedding/gesture_recognizer/README.md).

Подаёт BEGIN/MOVE/END/CANCEL в host-распознаватель и преобразует двухпальцевый tap в кнопку мыши. Объясняет монотонное время, координаты сцены и отличия распознавания от непосредственного AS-события.

**Файлы:** [gesture.as](embedding/gesture_recognizer/gesture.as), [main.c](embedding/gesture_recognizer/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-input"></a>
#### input

**Тип:** C/C++ — собираемый пример. **README:** [embedding/input/README.md](embedding/input/README.md).

Настраивает правила tap/swipe и сопоставляет уже распознанные жесты с мышью и колесом. Подходит для первого знакомства с mapper; сам пример не создаёт оконную систему и не распознаёт сырые касания.

**Файлы:** [example_as2.as](embedding/input/example_as2.as), [main.c](embedding/input/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-input_queue"></a>
#### input_queue

**Тип:** C/C++ — собираемый пример. **README:** [embedding/input_queue/README.md](embedding/input_queue/README.md).

Помещает распознанные события в отложенную очередь и передаёт их callback при pump на VM-потоке. Позволяет отделить получение ввода от его обработки без графического backend.

**Файлы:** [example.as](embedding/input_queue/example.as), [main.c](embedding/input_queue/main.c).

[К оглавлению](#оглавление).

<a id="group-embedding-input-keyboard"></a>
#### keyboard

<a id="example-embedding-keyboard_listeners"></a>
##### keyboard_listeners

**Тип:** C89 — собираемый пример. **README:** [embedding/keyboard_listeners/README.md](embedding/keyboard_listeners/README.md).

Регистрирует один объект с native onKeyDown/onKeyUp, публикует полное нажатие и
отпускание без промежуточного кадра, читает callback-visible состояние и снимает
подписку. Показывает сильное владение контекстом, временный GC pin и время жизни
borrowed userdata. Не требует окна или устройства. [Контракт](../doc/KEYBOARD_LISTENERS.ru.md).

Вторая часть выбирает нативный MovieClip через C API, доставляет ещё одно
нажатие/отпускание и сбрасывает выбор. См. [контракт выбора](../doc/KEYBOARD_FOCUS.ru.md).

**Файлы:** [main.c](embedding/keyboard_listeners/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-keyboard_polling"></a>
##### keyboard_polling

**Тип:** C89 — собираемый пример. **README:** [embedding/keyboard_polling/README.md](embedding/keyboard_polling/README.md).

Публикует независимые удержания Left/Right в контексте, вызывает настоящие методы
Key и очищает состояние как при потере фокуса. Не требует устройства или окна;
показывает владение снимком, явную установку объекта и обычную обработку ошибок.
[API и ограничения](../doc/KEYBOARD.ru.md).

**Файлы:** [main.c](embedding/keyboard_polling/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-selection"></a>
##### selection

**Тип:** C89 — собираемый пример. **README:** [embedding/selection/README.md](embedding/selection/README.md).

Сравнивает штатный отказ выбора обычного клипа с успешным выбором после
focusEnabled=true. Показывает явную установку Selection, counted-путь от
getFocus, уведомления onSetFocus/onKillFocus, регистрацию/удаление наблюдателя,
снятие через undefined, construction pin и освобождение
ресурсов при ошибках. Не открывает окна и устройства.
[Контракт EN](../doc/SELECTION.md) / [RU](../doc/SELECTION.ru.md).

**Файлы:** [main.c](embedding/selection/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-mixed_input"></a>
#### mixed_input

**Тип:** исполняемый C89. **README:** [embedding/mixed_input/README.md](embedding/mixed_input/README.md).

Сохраняет контакт и полный клавиатурный снимок с позицией указателя в едином FIFO. Ограничивает пакет доставки, проверяет независимость копии и явно отменяет остаток; сброс polling-состояния выполняется отдельно. Без SDK и графики, не display frontend.

**Файлы:** [main.c](embedding/mixed_input/main.c).

[К оглавлению](#оглавление).

<a id="group-embedding-input-mouse"></a>
#### mouse

<a id="example-embedding-mouse_cursor"></a>
### mouse_cursor

**Тип:** исполняемый C89. **README:** [embedding/mouse_cursor/README.md](embedding/mouse_cursor/README.md).

**Назначение:** запрос видимости в независимом контексте, прежнее значение и повторный hide; без устройства, скрипта и оконного SDK.

**Файл:** [main.c](embedding/mouse_cursor/main.c).

<a id="example-embedding-mouse_listeners"></a>
##### mouse_listeners

**Тип:** C89 — собираемый пример. **README:** [embedding/mouse_listeners/README.md](embedding/mouse_listeners/README.md).

Регистрирует объект с onMouseDown/onMouseMove/onMouseUp и передаёт три перехода
первичного контакта без промежуточного кадра. Показывает опубликованные координаты,
сильное владение подпиской, временный pin и очистку после ошибки. Подходит для
касания, пера или мыши; не требует устройства или окна.
[Контракт EN](../doc/MOUSE.md) / [RU](../doc/MOUSE.ru.md).

**Файлы:** [main.c](embedding/mouse_listeners/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-mouse_wheel"></a>
### mouse_wheel

**Тип:** исполняемый C89. **README:** [embedding/mouse_wheel/README.md](embedding/mouse_wheel/README.md).

**Назначение:** явные дробные знаковые строки колеса, координаты до обработчика,
сильная регистрация и снятие корней; без ОС/окна, scrollTarget и автоматической прокрутки.

**Файл:** [main.c](embedding/mouse_wheel/main.c).

<a id="example-embedding-touch_input"></a>
### touch_input

**Тип / Type:** C90, собираемый пример / runnable embedding example.
**README:** [EN](embedding/touch_input/README.md) / [RU](embedding/touch_input/README.ru.md).

Выбор FP10.1 и доставка явных фаз контакта через C API напрямую или через общую FIFO без изменения мыши.
Select FP10.1 and submit explicit touch phases directly or through the common FIFO without changing mouse state.
[main.c](embedding/touch_input/main.c), [API](../doc/AVM2_TOUCH_EVENT.md) / [RU](../doc/AVM2_TOUCH_EVENT.ru.md).

<a id="group-embedding-jit"></a>
### jit

<a id="example-embedding-execution_modes"></a>
#### execution_modes

**Тип:** C/C++ — собираемый пример. **README:** [embedding/execution_modes/README.md](embedding/execution_modes/README.md).

Задаёт режимы исполнения на входе и во время работы, затем демонстрирует opt-in replay ошибки в интерпретаторе. Показывает счётчики и диагностические callback; повторное исполнение требует учёта побочных эффектов.

**Файлы:** [main.c](embedding/execution_modes/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-jit"></a>
#### jit

**Тип:** C/C++ — собираемый пример. **README:** [embedding/jit/README.md](embedding/jit/README.md).
Показывает ABI сборки; MANUAL и счётчик native entries подтверждают интерпретацию до привязки и реальный JIT после неё.
Darwin ARM64 encoder и включаемый MAP_JIT callback-пул описаны в [JIT_MACOS_ARM64.md](../doc/JIT_MACOS_ARM64.md); opt-in и entitlement требуют отдельной нативной Apple-приёмки.
Руководство также описывает macOS Intel backend, RW→RX, цепочку RBP и необязательную подготовку подписи через entitlement plist.
Руководство описывает Windows x64 backend, W^X/unwind и Linux ms_abi evidence, отдельно отмечая ещё не выполненную нативную Windows приёмку.

Явно компилирует тело x*2+2 и подключает его к обычной AVM1-функции. Сравнивает результат вызова и размер кода, показывает отдельное владение [FVM_JitCode](../src/jit/internal.hpp#L84) и interpreter fallback.

**Файлы:** [main.c](embedding/jit/main.c), [ARM64 entitlements](embedding/jit/macos-arm64.entitlements), [Intel entitlements](embedding/jit/macos-intel.entitlements).

[К оглавлению](#оглавление).

<a id="example-embedding-jit_debug"></a>
#### jit_debug

**Тип:** C/C++ — собираемый пример. **README:** [embedding/jit_debug/README.md](embedding/jit_debug/README.md).

Добавляет ручную source map и breakpoint, затем читает статистику исполнения. Демонстрирует исключение выбранного тела из JIT на следующем входе и синхронную остановку интерпретатора.

**Файлы:** [main.c](embedding/jit_debug/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-jit_instances"></a>
#### jit_instances

**Тип:** C/C++ — собираемый пример. **README:** [embedding/jit_instances/README.md](embedding/jit_instances/README.md).

Создаёт две VM с одинаковым исходным телом, но независимыми режимами и кэшами. Вызовы чередуются на одном потоке; пример показывает изоляцию политик и статистики, а не совместный доступ к объектам.

Опция `--both-jit` требует нативных entries обеих VM; после уничтожения первой пример повторно вызывает вторую и проверяет её счётчики.

**Файлы:** [main.c](embedding/jit_instances/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-jit_workers"></a>
#### jit_workers

**Тип:** C/C++ — собираемый пример. **README:** [embedding/jit_workers/README.md](embedding/jit_workers/README.md).

Запускает два native worker-потока, каждый со своей VM и автоматическим JIT-кэшем. Главный поток получает результаты после join; управляемые объекты и изменяемое script-состояние между VM не разделяются.

**Файлы:** [main.c](embedding/jit_workers/main.c).

[К оглавлению](#оглавление).

<a id="group-embedding-objects"></a>
### objects

<a id="example-embedding-broadcaster"></a>
#### broadcaster

**Тип:** исполняемый C89 и скриптовый AS-спутник. **README:** [EN](embedding/broadcaster/README.md) / [RU](embedding/broadcaster/README.ru.md).

Пользовательский объект событий независимо от frontend: явная установка,
инициализация, сильная регистрация слушателя, onValue(42), FIFO-копия во второй контекст с onValue(84), снятие подписки и
очистка после ошибки. Показывает живой Array и рассылку по снимку; не плеер.
[Контракт EN](../doc/AS_BROADCASTER.md) / [RU](../doc/AS_BROADCASTER.ru.md).

Регистрация учитывает общий бюджет AVM1; прерванная операция сохраняет список. Контракт и ограничения: [EN](../doc/AS_BROADCASTER.md#registration-work-limits-v0617) / [RU](../doc/AS_BROADCASTER.ru.md#ограничение-работы-регистрации-v0617).

**Файлы:** [main.c](embedding/broadcaster/main.c), [events.as](embedding/broadcaster/events.as).

[К оглавлению](#оглавление).

<a id="example-embedding-main"></a>
#### main

**Тип:** C/C++ — собираемый пример. **README:** [embedding/README.md](embedding/README.md).

Базовая интеграция C89: создание runtime/context, объекта и свойства, публикация глобального значения, регистрация и вызов nativeSum. Показывает исходный жизненный цикл хоста и освобождение контекста раньше runtime.

**Файлы:** [main.c](embedding/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-objects"></a>
#### objects

**Тип:** C/C++ — собираемый пример. **README:** [embedding/objects/README.md](embedding/objects/README.md).

Создаёт объект, записывает и считывает свойства и публикует ссылку глобально. Полезен для изучения [FVM_Value](../include/flashvm/value.h#L26) и контекстного владения; сопровождающий AS2-файл показывает использование объекта со стороны скрипта.

**Файлы:** [example_as2.as](embedding/objects/example_as2.as), [main.c](embedding/objects/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-property_resolve"></a>
#### property_resolve

**Тип:** C/C++ — собираемый пример. **README:** [embedding/property_resolve/README.md](embedding/property_resolve/README.md).

Подключает ленивое разрешение отсутствующих свойств через __resolve и вызывает его через API/AVM1. Показывает receiver, повторное использование функции, GC-корни и отличие отсутствующего свойства от собственного поля.

**Файлы:** [main.c](embedding/property_resolve/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-prototypes"></a>
#### prototypes

**Тип:** C/C++ — собираемый пример. **README:** [embedding/prototypes/README.md](embedding/prototypes/README.md).

Создаёт объект и прототип, связывает их и читает унаследованное свойство. Показывает доступ через цепочку прототипов и раздельное владение объектами внутри одного контекста.

**Файлы:** [example.as](embedding/prototypes/example.as), [main.c](embedding/prototypes/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-standard_boolean"></a>
#### standard_boolean

**Тип:** C/C++ — собираемый пример. **README:** [embedding/standard_boolean/README.md](embedding/standard_boolean/README.md).

Устанавливает стандартные объекты и сравнивает вызов Boolean как функции и конструктора. Демонстрирует преобразование примитива, boxed-объект, методы и защиту удерживаемых объектов от GC.

**Файлы:** [example.as](embedding/standard_boolean/example.as), [main.c](embedding/standard_boolean/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-tables_debug"></a>
#### tables_debug

**Тип:** C/C++ — собираемый пример. **README:** [embedding/tables_debug/README.md](embedding/tables_debug/README.md).

Записывает именованное и индексное поле, читает число имён и количество объектов VM. Минимальный пример сочетания table API с диагностической инспекцией без пользовательских getter.

**Файлы:** [main.c](embedding/tables_debug/main.c).

[К оглавлению](#оглавление).

<a id="group-embedding-platform"></a>
### platform

<a id="example-embedding-network"></a>
#### network

**Тип:** ActionScript — исходник/эскиз для внешнего компилятора. **README:** [embedding/network/README.md](embedding/network/README.md).

AS2-эскиз сетевой интеграции и host bridge. Отдельного native main в папке нет; позволяет обсудить прикладную схему, но не заменяет примеры реально подключённых TCP-портов.

**Файлы:** [example_as2.as](embedding/network/example_as2.as).

[К оглавлению](#оглавление).

<a id="example-embedding-os_ports"></a>
#### os_ports

**Тип:** C/C++ — собираемый пример. **README:** [embedding/os_ports/README.md](embedding/os_ports/README.md).

Использует native mouse polling и TCP connect/send/close. Показывает платформенный слой и ресурсное закрытие; наличие успешного TCP-соединения зависит от внешнего адреса и окружения.

**Файлы:** [example.as](embedding/os_ports/example.as), [main.c](embedding/os_ports/main.c).

[К оглавлению](#оглавление).

<a id="group-embedding-text"></a>
### text

<a id="example-embedding-font_libraries"></a>
#### font_libraries

**Тип:** C/C++ — собираемый пример. **README:** [embedding/font_libraries/README.md](embedding/font_libraries/README.md).

Читает OpenType fixture, формирует text run, извлекает редактируемые векторные контуры и преобразует их. Показывает границы, правку точек, заливку и маску; fixture позволяет не зависеть от установленных шрифтов.

**Файлы:** [main.c](embedding/font_libraries/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-standard_text"></a>
#### standard_text

**Тип:** C/C++ — собираемый пример. **README:** [embedding/standard_text/README.md](embedding/standard_text/README.md).

Регистрирует шрифт, создаёт TextField и обращается к его свойствам и методам через обычные объекты VM. Режим `--auto-size` показывает рост размеров и переносы, `--anchors` — опоры left/center/right и координаты, `--font-variants` — реальные bold/italic лица; извлекает независимый векторный путь. AS-файл отдельно показывает редактирование и левый авторазмер.

**Файлы:** [editing.as](embedding/standard_text/editing.as), [main.c](embedding/standard_text/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-text"></a>
#### text

**Тип:** C/C++ — собираемый пример. **README:** [embedding/text/README.md](embedding/text/README.md).

Проверяет UTF-8 и выполняет поиск регулярным выражением через C API. Позволяет проверить обработку строки до передачи в VM; AS2-исходник рядом относится к отдельному script-сценарию.

**Файлы:** [example.as](embedding/text/example.as), [main.c](embedding/text/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-text_layout"></a>
#### text_layout

**Тип:** C/C++ — собираемый пример. **README:** [embedding/text_layout/README.md](embedding/text_layout/README.md).

Создаёт горизонтальную раскладку текста, запрашивает метрики и строки и извлекает контуры отдельных glyph и всего layout. Показывает `--no-kerning`, `--tracking`, `--condensed`, `--underline`, `--no-ligatures`, `--ligature-tracking` и `--justify` для согласованных переносов и знаковых интервалов, преобразование и отрисовку owned-путей и порядок освобождения font/layout/path.

**Файлы:** [main.c](embedding/text_layout/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-url_encoding"></a>
#### url_encoding

**Тип:** исполняемый C89 без сети/экрана. **README:** [EN](embedding/url_encoding/README.md) / [RU](embedding/url_encoding/README.ru.md).

Кодирует UTF-16 через escape, декодирует unescape и проверяет восемь исходных
единиц, включая NUL и следующий за ним символ. Показывает счётные строки,
синхронный глобальный вызов и cleanup контекста перед runtime.
[Контракт EN](../doc/URL_FUNCTIONS.md) / [RU](../doc/URL_FUNCTIONS.ru.md).

**Файлы:** [main.c](embedding/url_encoding/main.c).

[К оглавлению](#оглавление).

<a id="group-embedding-workers"></a>
### workers

<a id="example-embedding-worker_channels"></a>
#### worker_channels

**Тип:** C/C++ — собираемый пример. **README:** [embedding/worker_channels/README.md](embedding/worker_channels/README.md).

Создаёт два FIFO для обмена host↔worker и передаёт строку с ответом о её длине. Показывает неблокирующий probe, закрытие каналов и обязательный join до их уничтожения.

**Файлы:** [main.c](embedding/worker_channels/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-worker_lifecycle"></a>
#### worker_lifecycle

**Тип:** C/C++ — собираемый пример. **README:** [embedding/worker_lifecycle/README.md](embedding/worker_lifecycle/README.md).

Создаёт worker в приостановленном состоянии, читает его state, запускает и получает 42 через join. Позволяет отделить создание потока от разрешения начать работу.

**Файлы:** [main.c](embedding/worker_lifecycle/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-worker_stop"></a>
#### worker_stop

**Тип:** C/C++ — собираемый пример. **README:** [embedding/worker_stop/README.md](embedding/worker_stop/README.md).

Запрашивает кооперативную остановку приостановленного worker и ожидает завершения через join_all. Показывает проверку stop_requested в callback и безопасное завершение без принудительного убийства потока.

**Файлы:** [main.c](embedding/worker_stop/main.c).

[К оглавлению](#оглавление).

<a id="example-embedding-workers"></a>
#### workers

**Тип:** C/C++ — собираемый пример. **README:** [embedding/workers/README.md](embedding/workers/README.md).

Запускает native callback в отдельном OS-потоке с новым runtime/context и копией входного значения. После join читает результат до destroy; userdata и управляемые объекты не становятся автоматически общими.

**Файлы:** [main.c](embedding/workers/main.c), [proposed.as](embedding/workers/proposed.as).

[К оглавлению](#оглавление).

<a id="group-extending"></a>
## extending

<a id="group-extending-callbacks"></a>
### callbacks

<a id="example-extending-callable_objects"></a>
#### callable_objects

**Тип:** C/C++ — собираемый пример. **README:** [extending/callable_objects/README.md](extending/callable_objects/README.md).

Создаёт native callable, сохраняет его в свойстве объекта и вызывает с двумя числами. Callback работает со стеком аргументов и формирует результат; userdata остаётся ответственностью хоста.

**Файлы:** [main.c](extending/callable_objects/main.c).

[К оглавлению](#оглавление).

<a id="example-extending-lua_style"></a>
#### lua_style

**Тип:** C/C++ — собираемый пример. **README:** [extending/lua_style/README.md](extending/lua_style/README.md).

Регистрирует add через Lua-подобный стековый API, читает числовые аргументы и помещает сумму. Показывает компактный способ писать native-функции без совместимости с Lua ABI.

**Файлы:** [main.c](extending/lua_style/main.c).

[К оглавлению](#оглавление).

<a id="example-extending-main"></a>
#### main

**Тип:** C/C++ — собираемый пример. **README:** [extending/README.md](extending/README.md).

Регистрирует makePoint, проверяет два числовых аргумента, создаёт объект x/y и возвращает его C-хосту. Это статическая регистрация native callback, а не загрузчик динамической библиотеки.

**Файлы:** [main.c](extending/main.c).

[К оглавлению](#оглавление).

<a id="example-extending-meta_call"></a>
#### meta_call

**Тип:** Заметка — без отдельного main. **README:** [extending/meta_call/README.md](extending/meta_call/README.md).

README ссылается на tests/meta_call.c: объекты связываются метатаблицей и __call, принимающим таблицу аргументов. Показывает соглашение meta-call; отдельного main в examples нет.

**Файлы:** отдельного исходника нет; руководство и связанные API перечислены в README.

[К оглавлению](#оглавление).

<a id="example-extending-native_api"></a>

#### native_api

Согласование локальной C-таблицы и регистрация callback /
Local C table negotiation and callback registration.

[README EN](extending/native_api/README.md) / [RU](extending/native_api/README.ru.md).
[main.c](extending/native_api/main.c) · [API EN](../doc/NATIVE_API.md) / [RU](../doc/NATIVE_API.ru.md).

<a id="example-extending-native_functions"></a>
#### native_functions

**Тип:** ActionScript — исходник/эскиз для внешнего компилятора. **README:** [extending/native_functions/README.md](extending/native_functions/README.md).

AS2-эскиз обращения к host-функции и заметка о проектируемой интеграции. Запускаемый пример статической регистрации находится в extending/main.c.

**Файлы:** [example_as2.as](extending/native_functions/example_as2.as).

[К оглавлению](#оглавление).

<a id="example-extending-stack_c"></a>
#### stack_c

**Тип:** C/C++ — собираемый пример. **README:** [extending/stack_c/README.md](extending/stack_c/README.md).

Регистрирует callback со стеком [FVM_Stack](../src/capi/stack_c.cpp#L18), читает аргументы, очищает стек и возвращает сумму. Показывает индексацию, размер стека и правило единственного результата.

**Файлы:** [main.c](extending/stack_c/main.c).

[К оглавлению](#оглавление).

<a id="group-extending-integration"></a>
### integration

<a id="example-extending-channel_worker"></a>
#### channel_worker

**Тип:** C/C++ — собираемый пример. **README:** [extending/channel_worker/README.md](extending/channel_worker/README.md).

Передаёт worker через userdata удерживаемый channel handle, ожидает число и возвращает число плюс один. Показывает явное копирование/release дескриптора и join перед освобождением канала.

**Файлы:** [main.c](extending/channel_worker/main.c).

[К оглавлению](#оглавление).

<a id="example-extending-drawing"></a>
#### drawing

**Тип:** ActionScript — исходник/эскиз для внешнего компилятора. **README:** [extending/drawing/README.md](extending/drawing/README.md).

AS2-эскиз drawing bridge для расширения. В этой папке нет самостоятельной C-программы; конкретный host renderer демонстрируют примеры embedding/graphics в каталоге.

**Файлы:** [example_as2.as](extending/drawing/example_as2.as).

[К оглавлению](#оглавление).

<a id="example-extending-media"></a>
#### media

**Тип:** ActionScript — исходник/эскиз для внешнего компилятора. **README:** [extending/media/README.md](extending/media/README.md).

AS2-эскиз интеграции медиа через расширение. Это исходник и историческая проектная заметка, а не готовый динамический media plugin.

**Файлы:** [example_as2.as](extending/media/example_as2.as).

[К оглавлению](#оглавление).

<a id="example-extending-movieclip"></a>
#### movieclip

**Тип:** ActionScript — исходник/эскиз для внешнего компилятора. **README:** [extending/movieclip/README.md](extending/movieclip/README.md).

AS2-эскиз работы расширения с MovieClip. Показывает ожидаемую прикладную идею; исполняемый native module и отдельный main здесь отсутствуют.

**Файлы:** [example_as2.as](extending/movieclip/example_as2.as).

[К оглавлению](#оглавление).

<a id="example-extending-network"></a>
#### network

**Тип:** ActionScript — исходник/эскиз для внешнего компилятора. **README:** [extending/network/README.md](extending/network/README.md).

AS2-эскиз сетевого host bridge для расширений. Не выполняет реального сетевого подключения сам по себе; для native TCP следует смотреть embedding/os_ports.

**Файлы:** [example_as2.as](extending/network/example_as2.as).

[К оглавлению](#оглавление).

<a id="example-extending-prototypes"></a>
#### prototypes

**Тип:** Заметка — без отдельного main. **README:** [extending/prototypes/README.md](extending/prototypes/README.md).

Заметка о построении native-объектов на прототипах и ссылка на embedding/prototypes. Это описание повторного использования C ABI, без отдельной реализации загружаемого плагина.

**Файлы:** отдельного исходника нет; руководство и связанные API перечислены в README.

[К оглавлению](#оглавление).

<a id="example-extending-sqlite"></a>
#### sqlite

**Тип:** C/C++ — собираемый пример. **README:** [extending/sqlite/README.md](extending/sqlite/README.md).

Открывает SQLite в памяти, выполняет SQL и получает целочисленный результат. Показывает владение adapter handle; доступность определяется поддержкой SQLite, а AS-файл описывает отдельный host bridge.

**Файлы:** [example_as2.as](extending/sqlite/example_as2.as), [main.c](extending/sqlite/main.c).

[К оглавлению](#оглавление).

<a id="group-frontends"></a>
## frontends

[Общее руководство и FlashVM API](frontends/README.md). Самостоятельные хосты вывода/ввода; общая часть common/demo.h — не отдельный frontend. Headless перенесён из embedding/host_backend; его CMake-target теперь flashvm_examples_frontends_headless_main. Других самостоятельных фронтендов в примерах не найдено.

<a id="group-frontends-devices"></a>
### devices

<a id="example-frontends-linux_fb"></a>
### linux_fb

**Тип:** исполняемый учебный frontend. **README:** [frontends/linux_fb/README.md](frontends/linux_fb/README.md).

**Назначение:** Реальные fbdev, evdev/mousedev и MMAP V4L2; проверенные границы и явные пути устройств. Публичный ABI FlashVM, поток владельца и подробные комментарии каждой строки. Не полная приёмка платформы/SWF.

**Файлы:** [main.c](frontends/linux_fb/main.c), [общая часть](frontends/common/demo.h).

**Колесо v0.607:** явный перевод нативной вертикальной прокрутки в строки; параметры и ограничения — в README.


v0.612–0.614: восстановление evdev через ioctl после потери пакетов и согласование
BTN_LEFT/BTN_TOUCH; [контракты и тесты](frontends/linux_fb/README.md).

<a id="group-frontends-memory"></a>
### memory

<a id="example-frontends-headless"></a>
#### headless

**Тип:** исполняемый C89. **README:** [frontends/headless/README.md](frontends/headless/README.md).

Проверяет [масштаб 125%](../doc/FVM_HOST_STAGE_TRANSFORM.ru.md), рисует квадрат, передаёт RGBA-кадр синхронному consumer и проверяет мировые координаты down/up в VM. Не требует оконного SDK; при NO_GRAPHICS явно пропускается.

**Файлы:** [main.c](frontends/headless/main.c).

[К оглавлению](#оглавление).

<a id="group-frontends-windows"></a>
### windows

<a id="example-frontends-clutter3d"></a>
#### clutter3d

**Тип:** C89 с явным SDK выбранного Clutter/Cogl Git. **README:** [frontends/clutter3d/README.md](frontends/clutter3d/README.md).

Загружает RGBA в texture actor, переводит stage→actor→world, выбирает первый touch sequence и отменяет контакт при деактивации. Исходники SDK берутся из bhgv/Inferno-OS_Android-Clutter3d без inferno-os; отдельно описана интеграция с Android-ready/surface lifecycle. Не готовый APK.

**Файлы:** [main.c](frontends/clutter3d/main.c), [общий demo.h](frontends/common/demo.h).

[К оглавлению](#оглавление).


v0.613: вертикальное дискретное/плавное колесо в координатах актора и отдельная
видимость курсора stage; [параметры API и ограничения](frontends/clutter3d/README.md#v0613-wheel-and-cursor--колесо-и-курсор).

<a id="example-frontends-gtk3"></a>
### gtk3

**Тип:** исполняемый учебный frontend. **README:** [frontends/gtk3/README.md](frontends/gtk3/README.md).

**Назначение:** GtkDrawingArea, GdkPixbuf/Cairo, координаты окна и снятие нажатия при потере фокуса. Публичный ABI FlashVM, поток владельца и подробные комментарии каждой строки. Не полная приёмка платформы/SWF.

**Файлы:** [main.c](frontends/gtk3/main.c), [общая часть](frontends/common/demo.h).

**Колесо v0.607:** явный перевод нативной вертикальной прокрутки в строки; параметры и ограничения — в README.

**Курсор v0.610:** применение запроса видимости VM к нативному курсору; --hide-cursor, владение и ограничения описаны в README.

<a id="example-frontends-qt5"></a>
### qt5

**Тип:** исполняемый учебный frontend. **README:** [frontends/qt5/README.md](frontends/qt5/README.md).

**Назначение:** QWidget/QImage, дробные координаты, масштабирование и деактивация окна. Публичный ABI FlashVM, поток владельца и подробные комментарии каждой строки. Не полная приёмка платформы/SWF.

**Файлы:** [main.cpp](frontends/qt5/main.cpp), [общая часть](frontends/common/demo.h).

**Колесо v0.607:** явный перевод нативной вертикальной прокрутки в строки; параметры и ограничения — в README.

**Курсор v0.610:** применение запроса видимости VM к нативному курсору; --hide-cursor, владение и ограничения описаны в README.

<a id="example-frontends-sdl"></a>
#### sdl

**Тип:** исполняемый C89 с явным SDL2 SDK. **README:** [frontends/sdl/README.md](frontends/sdl/README.md).

Показывает marker из VM через настоящую streaming-текстуру SDL. Обрабатывает мышь и первое касание с подавлением синтетических дублей, сбросом фокуса и логическими координатами. Есть интерактивный и конечный smoke-режимы.

**Файлы:** [main.c](frontends/sdl/main.c), [общий demo.h](frontends/common/demo.h).

[К оглавлению](#оглавление).

**Колесо v0.607:** явный перевод нативной вертикальной прокрутки в строки; параметры и ограничения — в README.

**Курсор v0.610:** применение запроса видимости VM к нативному курсору; --hide-cursor, владение и ограничения описаны в README.

<a id="group-multimedia"></a>
## multimedia

<a id="group-multimedia-bridges"></a>
### bridges

<a id="example-multimedia-alsa_output"></a>
#### alsa_output

Linux ALSA: явное устройство, короткий тон и StopSounds. Исполняемый C89 учебник:
[README](multimedia/alsa_output/README.md), [main.c](multimedia/alsa_output/main.c).
Provider использует статическую ALSA, channel копирует реальные callbacks;
Enter в host-программе вызывает остановку очереди через Action 0x09.
Показывает S16/rate/channels/latency, nonblocking write/drop/reprepare и порядок
context → provider cleanup. Требует явного endpoint и предварительной подготовки
SDK/прав/плагинов. Null PCM проверяет библиотеку, но не слышимый звук.

<a id="example-multimedia-audio_channels"></a>
#### audio_channels

Регистрация PCM-выхода и StopSounds. Исполняемый C89 учебник:
[README](multimedia/audio_channels/README.md), [main.c](multimedia/audio_channels/main.c).
Два silent mono S16 sample frames записываются через настоящий fwrite в явно
заданный raw PCM файл; Action 0x09 вызывает stop callback, закрывающий FILE.
Показывает inactive/active состояние, копирование таблицы, borrowed буфер и
host userdata, живущий до конца context cleanup. Ошибки обрабатываются обычно,
без assert. Это файловый sink, не звуковая карта; NO_MEDIA поддерживается.

<a id="example-multimedia-custom_audio_bridge"></a>
#### custom_audio_bridge

Свой источник PCM через stdio. Исполняемый C89 учебник: [README](multimedia/custom_audio_bridge/README.md), [main.c](multimedia/custom_audio_bridge/main.c).

Реальный custom backend читает явно заданный raw PCM файл через fopen/fread.
Это пример замены FFmpeg на собственную библиотеку/системный источник, а не
воспроизведение на звуковую карту. Формат: mono, 8000 Hz, native-endian signed
16-bit; заголовка нет. Неполный последний sample считается ошибкой. Backend
реализует open/read/close, оставляет seek null. У каждого session собственный FILE
и буфер. Ошибка open освобождает частичное состояние сама; успешный close закрывает
FILE и освобождает malloc. В session копируется таблица, не userdata.

<a id="example-multimedia-custom_video_output"></a>
#### custom_video_output

Свой вывод RGBA в реальный PPM файл. Исполняемый C89 учебник: [README](multimedia/custom_video_output/README.md), [main.c](multimedia/custom_video_output/main.c).

Показывает написание [FVM_MediaOutput](../include/flashvm/multimedia.h#L80).write поверх реальных fprintf/fwrite.
Стековый RGBA8 кадр 2×1 содержит красный и зелёный пиксели. [fvm_video_present](../include/flashvm/multimedia.h#L189)
проверяет размер/stride; callback пишет PPM P6 и отбрасывает alpha. Файл создаётся
только по явному аргументу; существующий файл по этому пути заменяется. Временный
буфер не сохраняется после возврата callback. FILE принадлежит main и закрывается
даже при неуспешной записи; проверяется также ошибка flush/close.

<a id="example-multimedia-microphone_spectral"></a>
#### microphone_spectral

Экспериментальное FFT-разделение частотных полос голоса. Исполняемый C++98 пример:
[README (EN)](multimedia/microphone_spectral/README.md), [README (RU)](multimedia/microphone_spectral/README.ru.md), [main.cpp](multimedia/microphone_spectral/main.cpp).
Автономное преобразование raw mono S16 с компенсацией начальной задержки;
используется тот же фильтр, что и при захвате микрофона владельцем.
[Алгоритм](../doc/MICROPHONE_SPECTRAL.ru.md),
[fvm_avm1_microphone_set_spectral_mode](../doc/FVM_AVM1_MICROPHONE_SET_SPECTRAL_MODE.ru.md),
[fvm_avm1_microphone_get_spectral_mode](../doc/FVM_AVM1_MICROPHONE_GET_SPECTRAL_MODE.ru.md).
Не открывает устройство и не является адаптивным AEC.

<a id="example-multimedia-stop_binding"></a>
#### stop_binding

Привязка собственного подготовленного native-аудио к stopAllSounds контекста.
Исполняемый C89 пример без устройства: [README](multimedia/stop_binding/README.md),
[main.c](multimedia/stop_binding/main.c). `--demo` показывает `pending=0 stops=1`.
Объясняет borrowed userdata, detach до освобождения и очистку без первой записи PCM.
Функции API с индивидуальными описаниями перечислены в README;
[контракт](../doc/AUDIO_STOP_BINDINGS.ru.md). Каждая строка подписана, assertions нет.

<a id="group-multimedia-decoding"></a>
### decoding

<a id="example-multimedia-ffmpeg_decode"></a>
#### ffmpeg_decode

FFmpeg: декодирование файлов и явная камера. Исполняемый C89 учебник: [README](multimedia/ffmpeg_decode/README.md), [main.c](multimedia/ffmpeg_decode/main.c).

Исполняемый пример вызывает настоящий backend из статических библиотек FFmpeg.
Режим audio выбирает один аудиопоток и возвращает S16 PCM; video — один видеопоток
и RGBA. Другие потоки пропускаются, временная шкала/синхронизация A/V не реализованы.
При первом буфере печатаются реальные формат/размер; в конце число буферов.
Воспроизведение/окно не создаются. Без MEDIA явный запуск сообщает UNSUPPORTED и
показывает настройку SDK; без аргументов выводится usage с успешным smoke exit.

<a id="example-multimedia-swf_audio"></a>
#### swf_audio

DefineSound: обзор корневых ресурсов и явный экспорт PCM. Исполняемый C89 учебник:
[README](multimedia/swf_audio/README.md), [main.c](multimedia/swf_audio/main.c).
Загружает явно названный FWS/CWS, перечисляет звуковые ID/метаданные, StartSound
с SOUNDINFO/огибающими (без исполнения), затем отправляет
выбранный 8/16-bit PCM или ADPCM с преобразованием в S16 в настоящий stdio sink кусками по 256 sample frames.
Показывает canonical ownership, borrowed views, bounded copy до host callback,
ошибки кодеков/размеров и StopSounds, закрывающий FILE. Нужен явный вход/ID/выход;
NO_MEDIA работает без SDK. Режим `--event` применяет диапазон/повторы/огибающую
одного StartSound одним буфером; обычный режим сохраняет source chunks.
Режим `--stream-event` хранит источник/огибающую один раз и читает повторы
порциями без новых аллокаций: [constants](multimedia/swf_audio/example_constants.h).
Это экспорт raw PCM, не автоматический SWF-плеер.

<a id="example-multimedia-swf_mp3"></a>
#### swf_mp3

Исполняемый strict-C89 пример: [README](multimedia/swf_mp3/README.md),
[main.c](multimedia/swf_mp3/main.c), [bounds](multimedia/swf_mp3/example_constants.h).
Экспортирует первый MP3 StartSound либо первый root MP3 stream в caller-selected
native-S16 FILE. Input и preparation ограничены; VM уничтожается до output loop.
Проверены шесть MPEG geometries, CBR/VBR, FWS/CWS, golden positions, exact lengths,
replacement, CLI и terminal errors; при наличии FFmpeg сравнивается каждый отсчёт.
Нет SDL/device, hidden worker, resampling или movie clock. [EN](../doc/MP3_AUDIO.md) /
[RU](../doc/MP3_AUDIO.ru.md).

<a id="example-multimedia-swf_stream"></a>
#### swf_stream

`--timeline` разрешает native PCM по настоящему MovieClip _currentframe, проверяя stop/play и GC safe points; [EN](../doc/STREAM_PCM_OUTPUT.md) / [RU](../doc/STREAM_PCM_OUTPUT.ru.md). Нет автоматического desktop stream playback.

`--queue` пропускает converted PCM через собственную FIFO и отдельный настоящий file consumer; [C include](multimedia/swf_stream/queue.inc), [EN](../doc/STREAM_PCM_OUTPUT.md) / [RU](../doc/STREAM_PCM_OUTPUT.ru.md). Producer retries не повторяют частичные file writes.

`--convert` явно готовит 48000 Hz stereo PCM с переносом рациональной фазы между блоками; [EN](../doc/STREAM_PCM_CONVERSION.md) / [RU](../doc/STREAM_PCM_CONVERSION.ru.md). Это native экспорт, без clock/device scheduling.

Режим `--cursor` экспортирует PCM прямыми C callbacks после уничтожения source VM/runtime; [EN контракт](../doc/STREAM_PCM_READER.md) / [RU](../doc/STREAM_PCM_READER.ru.md). Сравниваются все значения с live и prepared путями.

Исполняемый C89 учебник: [README](multimedia/swf_stream/README.md), включая `--prepared`: независимый индекс PCM после уничтожения исходной VM.
[main.c](multimedia/swf_stream/main.c), [constants](multimedia/swf_stream/example_constants.h).
Читает встроенный SoundStreamHead2 и блоки с фактическими номерами кадров,
variable-length stereo PCM, пропуском и явным empty block. Показывает отличие
source geometry от advisory playback и среднего числа samples. Порционные
копии caller buffer уходят в настоящий fopen/fwrite/fclose bridge; stop-all
закрывает output. Файл задаётся явно, без аргументов только usage. NO_MEDIA
работает без SDK; пример не вставляет тишину, не синхронизирует clock, не
декодирует compressed streams и не исполняет MovieClip timeline. Контракты:
[SWF_STREAM_SOUND.md](../doc/SWF_STREAM_SOUND.md).

<a id="example-multimedia-swf_stream_adpcm"></a>
#### swf_stream_adpcm

Исполняемый C89 пример: [README](multimedia/swf_stream_adpcm/README.md),
[main.c](multimedia/swf_stream_adpcm/main.c), [fixture/constants](multimedia/swf_stream_adpcm/example_movie.h).
Настоящий FWS8 содержит ADPCM-блоки с пятью, нулём и тремя source frames; точные
длины известны из fixture, не выводятся из average. После VM teardown пример
экспортирует восемь отсчётов через подготовленный PCM reader либо `--ranges`
из encoded snapshot без дальнейшего выделения памяти. Оба режима ограничивают
snapshot 64 KiB и проверены независимыми ручными значениями, replacement, CLI
и файловыми ошибками. Нет SDL/device, hidden worker или автоматического movie
clock. [Контракт EN](../doc/STREAM_ADPCM_COUNTED.md) /
[RU](../doc/STREAM_ADPCM_COUNTED.ru.md).

<a id="example-multimedia-swf_stream_mix"></a>
#### swf_stream_mix

Исполняемый C89 пример: [README](multimedia/swf_stream_mix/README.md),
[main.c](multimedia/swf_stream_mix/main.c), [constants](multimedia/swf_stream_mix/example_constants.h).
Один настоящий SWF содержит PCM stream и два StartSound. После подготовки VM
уничтожается; native converter/mixer экспортируют 16 stereo кадров 48000 Hz,
с одним насыщением и хвостом более длинного голоса. Python oracle проверяет все
отсчёты, replacement и native errors. Режим `--queue` через настоящий memory FIFO
проверяет пять отказов и повтор без второго смешивания; file consumer отдельный.
Режим `--identities` рассчитывает полный бюджет адаптера через tracked predictor
и после software-drain отменяет все событийные ID через stop_all без изменения PCM.
Режим `--gated` экспортирует 17 кадров с удержанием base и TAIL retry перед открывшимся gate.
Режим `--headroom` экспортирует 14 event-only кадров с однокадровым остатком FIFO и неделимым retry.
Девятый режим `--finite` даёт те же 14 кадров четырьмя блоками 4,4,4,2 без завершающего padding.
Десятый `--origins` сохраняет 17 gated кадров и раздельно наблюдает BASE9/TAIL8 до и после dequeue.
Ограниченная desktop root-интеграция: [контракт и оставшиеся ограничения](../doc/DESKTOP_MIX.ru.md). [Адаптер EN](../doc/MIX_QUEUE.md) /
[RU](../doc/MIX_QUEUE.ru.md).
[EN](../doc/STREAM_EVENT_MIX.md) / [RU](../doc/STREAM_EVENT_MIX.ru.md).

<a id="example-multimedia-swf_stream_mp3"></a>
#### swf_stream_mp3

Исполняемый C89 пример: [README](multimedia/swf_stream_mp3/README.md),
[main.c](multimedia/swf_stream_mp3/main.c). Проверяет live MP3-префикс,
копирует закодированный сегмент и читает два блока после уничтожения VM.
Показывает различие объявленного SampleCount, signed SeekSamples и header latency,
а также полный префикс с пустым MPEG-телом. Каждая строка подписана, assertions нет.
Синтетические MPEG-байты не являются воспроизводимым аудио; NO_MEDIA достаточен.
Режим `--decode INPUT.swf OUTPUT.pcm` в [decode.inc](multimedia/swf_stream_mp3/decode.inc)
нормализует первый реальный сегмент в ограниченный S16 после уничтожения VM;
`--verify INPUT.swf` проверяет этот сегмент без создания выходного файла;
выход открывается только после полной подготовки.
Контракты и ограничения: [SWF_STREAM_MP3.md](../doc/SWF_STREAM_MP3.md).

<a id="group-multimedia-devices"></a>
### devices

<a id="example-multimedia-system_devices"></a>
#### system_devices

Свой опрос устройств через Linux evdev. Исполняемый C89 учебник: [README](multimedia/system_devices/README.md), [main.c](multimedia/system_devices/main.c).

Показывает адаптер реальной системной очереди к [FVM_DeviceBridge](../include/flashvm/multimedia.h#L132).poll. Main явно
открывает указанный /dev/input/eventN с O_RDONLY|O_NONBLOCK, хранит fd и передаёт
его адрес через userdata. Callback не владеет fd и делегирует read нативному
переходнику. После максимум 64 polling calls main закрывает fd и проверяет close.
Нет ожидания, фонового потока, изменения прав или поиска устройств.

<a id="group-multimedia-mixing"></a>
### mixing

<a id="example-multimedia-swf_audio_queue"></a>
#### swf_audio_queue

v0.587: явная настройка необязательного хвоста и release stop на модели тишины; [контракт](../doc/PLAYER_AUDIO_RELEASE.ru.md).

Исполняемый C89 учебник: [README](multimedia/swf_audio_queue/README.md),
[main.c](multimedia/swf_audio_queue/main.c). Режим `--finite` различает пустые голоса, retained retry и фактический software drain. Собственная модель FIFO показывает
отклонение/повтор одного PCM-блока, pause/clear, копируемые часы потребления и
отдельное владение producer/mixer/device. Явный `--sdl` использует настоящий SDL2
bridge при включённом SDK; модель работает без устройства. Тишина и dummy-driver
проверяют протокол, не слышимый вывод. README описывает подготовку Linux/Windows/
macOS, ограничения Android и индивидуальные контракты функций. См.
[EN](../doc/SWF_SOUND_OUTPUT.md) / [RU](../doc/SWF_SOUND_OUTPUT.ru.md).

<a id="example-multimedia-swf_event_mixer"></a>
#### swf_event_mixer

Исполняемый C89 учебник: [README](multimedia/swf_event_mixer/README.md),
[main.c](multimedia/swf_event_mixer/main.c),
[constants](multimedia/swf_event_mixer/example_constants.h).
Создаёт три независимых голоса из встроенного SWF, подавляет повторный
SyncNoMultiple, суммирует с единственным насыщением, останавливает оба голоса
одного ID и продолжает читать другой после уничтожения исходной VM.
Без выходного пути работает в памяти; с явным путём пишет настоящий native S16
PCM через fopen/fwrite/fclose. Каждая строка кода подписана; assert нет.
--timeline-demo доставляет четыре StartSound из реального входа в кадр через
host callback и pin-ит root; оба режима проверяются по точному PCM файлу.
--convert-demo явно преобразует source в 48000 Hz stereo с линейной интерполяцией;
проверяются точные stereo PCM байты и владение после уничтожения VM.
Автоматического device clock нет.
Подробные контракты: [SWF_SOUND_MIXER.md](../doc/SWF_SOUND_MIXER.md).

<a id="example-multimedia-swf_mix"></a>
Связанный [контракт звукового снимка](../doc/SOUND_SNAPSHOT.ru.md) описывает private robustness fixtures; tutorial не изменяет metadata.

#### swf_mix

Два подготовленных голоса из встроенного SWF читаются малыми синхронными
порциями и суммируются в один настоящий PCM файл через stdio bridge.
Исполняемый C89 учебник: [README](multimedia/swf_mix/README.md),
[main.c](multimedia/swf_mix/main.c), [constants](multimedia/swf_mix/example_constants.h).
После EOF короткого голоса его tail — тишина; второй голос продолжает повтор.
Останавливает настоящий FILE через AVM1 StopSounds в interpreter либо automatic
JIT; native path проверяет фактический вход в машинный код.
Показывает native ownership, одинаковую geometry, caller buffers, точную сумму
и final-only saturation. NO_MEDIA без SDK; явный output path может быть перезаписан.
Это ручной block pipeline, без автоматического clock, resampling или audible output.

<a id="example-multimedia-swf_polyphony"></a>
#### swf_polyphony

Несколько голосов одного DefineSound: независимые реальные FILE sinks,
context-wide no-multiple и остановка всех голосов по sound ID при сохранении
другого ресурса. Исполняемый C89 учебник: [README](multimedia/swf_polyphony/README.md),
[main.c](multimedia/swf_polyphony/main.c), [constants](multimedia/swf_polyphony/example_constants.h).
Явно выбираются три output path, каждый может быть перезаписан. No-multiple не
открывает и не закрепляет пропущенный канал; затем тот принимает другой ID.
Stop-by-ID закрывает два совпадения, stop_all закрывает оставшееся. NO_MEDIA
достаточен; это stdio/синхронизация, не слышимое смешивание/автоматический clock.

<a id="example-multimedia-swf_queued_identity"></a>
#### swf_queued_identity

Исполняемый strict-C89 пример: [README](multimedia/swf_queued_identity/README.md),
[main.c](multimedia/swf_queued_identity/main.c), [политика](multimedia/swf_queued_identity/example_constants.h),
[исходный SWF](multimedia/swf_queued_identity/sample_movie.h).
После уничтожения VM короткий голос уже retired в микшере, но сохраняет NoMultiple
до точного конца FIFO. Явные dequeue, повторный старт, один failed write/exact retry,
stop-ID и общий clear; отдельные владельцы/бюджеты, необязательный файл из ровно
32 принятых стереокадров. Каждая строка подписана, assertions нет. NO_MEDIA достаточен;
FIFO моделируется вызывающим и не выдаётся за аудиоустройство.
[EN](../doc/QUEUED_SOUND_IDS.md) / [RU](../doc/QUEUED_SOUND_IDS.ru.md).

<a id="example-multimedia-swf_voice_reuse"></a>
#### swf_voice_reuse

Исполняемый strict-C89 пример: [README](multimedia/swf_voice_reuse/README.md),
[main.c](multimedia/swf_voice_reuse/main.c), [границы](multimedia/swf_voice_reuse/example_constants.h).
Декодирует первый StartSound один раз, уничтожает VM и хранит шаблон на EOF.
Две глубокие копии независимо перезапускаются и передаются микшеру; выводятся
ровно два одинаковых конечных PCM-повтора. Общий бюджет шаблона/микшера/копии,
явные ошибки, владение после передачи и построчные комментарии. NO_MEDIA достаточен;
устройство и таймлайн не открываются. [Контракт EN](../doc/NATIVE_VOICES.md) /
[RU](../doc/NATIVE_VOICES.ru.md).

<a id="group-multimedia-speech"></a>
### speech

<a id="example-multimedia-speech_android"></a>
#### speech_android

Android: Context, permissions, JNI и речевые службы. Native app integration source; не standalone executable: [README](multimedia/speech_android/README.md).
[SocketNames.java](multimedia/speech_android/SocketNames.java) показывает реальные Android ABSTRACT/FILESYSTEM соединения.

Исходники интеграции **в реальное Android приложение**, не desktop executable
и не готовый APK. bridge.cpp содержит JNI host с двумя независимыми sessions,
SpeechHost.java — разрешения и Java entrypoints. Настоящие system helpers находятся
в src/multimedia/speech/tts/FlashVMTts.java и stt/FlashVMStt.java.

<a id="example-multimedia-speech_macos"></a>
#### speech_macos

macOS: реальные speech и microphone permissions. Native app integration source; не standalone executable: [README](multimedia/speech_macos/README.md).

Исходник prepare.mm для **настоящего macOS app host** (10.15+), а не переносимый
standalone executable. Он показывает то, что библиотека не должна делать скрыто:
реальные SFSpeechRecognizer/AVCaptureDevice permission prompts после явного
пользовательского действия, ожидание результата, затем open на main queue.

<a id="example-multimedia-speech_stt"></a>
#### speech_stt

Системный STT: разрешения и захват настоящей речи. Исполняемый C89 пример: [README](multimedia/speech_stt/README.md).

Исполняемый C89 host: явно открывает настоящий микрофон/recognizer, до примерно
30 секунд опрашивает actual partial/final текст, закрывается после final либо
ошибки/timeout. Ни одна заранее заданная строка не выдаётся за распознавание.
Без аргументов только usage, без capture/permission dialogs. [GC:] Микрофон,
модель и host transcript allocations не принадлежат VM collector.

<a id="example-multimedia-speech_tts"></a>
#### speech_tts

Системный TTS: подготовка голоса и реальная речь. Исполняемый C89 пример: [README](multimedia/speech_tts/README.md).

Исполняемый C89 пример: заводит настоящий голос/SSIP session, отправляет явный
UTF-8 текст, ждёт Enter, затем останавливает и закрывает session. Это ожидание
нужно: немедленный close отменил бы только что поставленную речь. Без аргументов
пример выводит usage и ничего не произносит/не подключает. Обычные ошибки вместо
assertions; [GC:] native sessions не входят в VM heap и освобождаются явно.

<a id="group-player"></a>
## player

<a id="example-player-animation_audio"></a>
### animation_audio

v0.590: ролик 02 содержит одноразовую регистрацию Key observer, считает оба перехода и показывает их зелёным маркером; [слушатели и очередь](../doc/KEYBOARD_LISTENERS.ru.md).

v0.588: исправлены границы блоков тестового ADPCM-тона; [измерения и проверка](../doc/PLAYER_AUDIO_DIAGNOSTICS.ru.md#v0588-границы-блоков-тестового-adpcm-тона).

v0.587: пяти-миллисекундное затухание явных остановок; [границы и ограничения](../doc/PLAYER_AUDIO_RELEASE.ru.md).

v0.586: [размер системного аудиоблока и темп PCM](../doc/PLAYER_AUDIO_DIAGNOSTICS.ru.md#v0586-публикация-согласованного-блока-устройства) — повторная проверка 01/03 в обоих режимах.

v0.584: [native PCM/WAV и Android ZIP-отчёт](../doc/PLAYER_AUDIO_DIAGNOSTICS.ru.md) для сравнения interpreter/JIT.

Три готовых исполняемых SWF8: [README](player/animation_audio/README.md),
[генератор Python3](player/animation_audio/make_movies.py),
[animation](player/animation_audio/01-animation-audio.swf),
[input](player/animation_audio/02-input-audio.swf),
[StopSounds](player/animation_audio/03-stop-sounds.swf). Третий отменяет часть звуков через AVM1 StopSounds. Первый проверяет timeline
движение; второй — AVM1 управление MovieClip через HostInput, стрелки/Space,
указатель и сохранённые счётчики. Оба содержат тихие U8 PCM/S16 stereo/ADPCM тоны,
loops/no-multiple/stop по ID. Пакеты Linux/Windows и Android menu/SDLActivity
запускают те же файлы в interpreter/JIT. Это не полная совместимость Key/Mouse
или аппаратная приёмка всех ОС; [контракты и сборка](../doc/PLAYER_TEST_BUILDS.md).

С v0.597 --mute выполняет все три звуковых ролика без аудиоустройства; реальный
CLI проверяет 120 кадров каждого в interpreter/JIT.
[Контракт](../doc/PLAYER_POINTER.ru.md#ролики-без-звука).

<a id="example-player-async_loading"></a>
### async_loading

Самодостаточный C89/AS/AVM1 пример неблокирующих network child/form запросов:
frames/timers продолжаются, готовые байты применяются на owner safe points.
[README EN](player/async_loading/README.md) / [RU](player/async_loading/README.ru.md),
[C](player/async_loading/main.c), [root AS](player/async_loading/start.as),
[child AS](player/async_loading/nested/child.as), [генератор](player/async_loading/make_movies.py).
Root/startup lifecycle, strict loading errors и отсутствие полного MovieClipLoader остаются явными.

<a id="example-player-background_loading"></a>
### background_loading

C89-хост с явным worker-safe провайдером: байты загружаются на joined worker,
основной поток обрабатывает native окно; VM остаётся на безопасной границе.
[README EN](player/background_loading/README.md) / [RU](player/background_loading/README.ru.md),
[исходник](player/background_loading/main.c), [контракт](../doc/BACKGROUND_TRANSFER.ru.md).
Timeline при fetch ждёт; это не полная async Flash loading semantics.

<a id="example-player-configured_host"></a>
### configured_host

Исполняемый построчно пояснённый C89-хост: структура параметров, два muted tick,
общая статическая цель и синхронное владение VM/SDL-ресурсами.
[README EN](player/configured_host/README.md) / [RU](player/configured_host/README.ru.md),
[исходник](player/configured_host/main.c),
[контракт C/C++98 API](../doc/PLAYER_CONFIGURATION.ru.md),
[объявления](../frontend/common/player.h). Не требует разбора CLI; это не widget API.

<a id="example-player-embedded_movie"></a>
### embedded_movie

Построчно пояснённый C89-хост играет слинкованный массив SWF без файла/аргументов.
[README EN](player/embedded_movie/README.md) / [RU](player/embedded_movie/README.ru.md),
[main.c](player/embedded_movie/main.c), [байты](player/embedded_movie/movie.h),
[модуль](player/embedded_movie/module.c), [C ABI](player/embedded_movie/module.h),
[обычный хост](player/embedded_movie/module_host.c),
[контракт](../doc/PLAYER_SOURCES.ru.md), [API](../frontend/common/player.h).

<a id="example-player-frame_capture"></a>
### frame_capture

Опция v0.736 `--resource-frames` публикует копии кадров с явным лимитом памяти; [контракт](../doc/PLAYER_RESOURCE_FRAMES.ru.md), [лимит](player/frame_capture/resource_limits.h).

С v0.734 resource-control режим также показывает независимые копии состояния таймлайна; [контракт](../doc/PLAYER_RESOURCE_STATE.ru.md).

Самостоятельный C89-хост получает logical-stage RGBA через callback, копирует
нужный host tick в свою память, завершает плеер и только после SDK cleanup пишет PPM.
FILE/linked-memory/HTTP, отдельный C API от CLI, checked stride/capacity и обычные
ошибки без asserts. [README EN](player/frame_capture/README.md) /
[RU](player/frame_capture/README.ru.md), [C](player/frame_capture/main.c),
[SWF8](player/frame_capture/start.swf), [AS-пояснение](player/frame_capture/start.as),
[генератор](player/frame_capture/make_movie.py). Это logical raster, не screenshot
window chrome/letterbox. Флаг --offscreen отключает собственное окно; SDL timer остаётся.
Флаг --resource-control доставляет STOP через native очередь с явным CONTROL grant.
Это не готовый GUI widget/input adapter.

<a id="example-player-frame_parts"></a>
### frame_parts

Тест строит native feedback по реальным UDP поступлениям и TCP echo RTT, затем управляет повторным запуском настоящего плеера. [RU](../doc/RECV_WINDOWS.ru.md) / [EN](../doc/RECV_WINDOWS.md).

Опциональный `--feedback` связывает отчёты хоста, политику выбора размеров и ACK на следующем кадре; [контракт RU](../doc/CHANNEL_ADAPTATION.ru.md) / [EN](../doc/CHANNEL_ADAPTATION.md). Это воспроизведение измерений, не сетевой сборщик.

**Тип:** C89, реальный offscreen-плеер и native cache, без видеоустройства/аудио.
**README:** [EN](player/frame_parts/README.md) / [RU](player/frame_parts/README.ru.md).
Запускает встроенный SWF, экспортирует RGBA через lease и согласованные
1024/512/4096-байтовые слоты. Раздельные tag-zero службы привязывают типы и
согласуют размеры; FILE/LIVE выбирает политику повторов. Финальный кадр
остаётся читаемым после SDK teardown. [C](player/frame_parts/main.c),
[limits.h](player/frame_parts/limits.h), [общий SWF fixture](player/frame_capture/movie.inc),
[контракт](../doc/PLAYER_FRAME_PARTS.ru.md).

[К оглавлению](#оглавление).

<a id="example-player-image_loading"></a>
### image_loading

C89/AS/SWF пример загрузки PNG/GIF/JPEG в тот же экземпляр клипа, затем unload и
SWF reload. URL/linked-memory startup, bounded async ожидание и самостоятельные assets.
[README EN](player/image_loading/README.md) / [RU](player/image_loading/README.ru.md),
[C](player/image_loading/main.c), [AS](player/image_loading/png-start.as),
[генератор](player/image_loading/make_movies.py). Ограничения GIF/root/events указаны явно.

Именованные `_width`/`_height` меняют геометрию; readonly `_url` сохраняет источник.
Методы getBytesLoaded/getBytesTotal/getSWFVersion сверяют сведения картинки и SWF.

<a id="example-player-loading"></a>
### loading

Встроенный C89 старт, два отложенных запроса за кадр, дочерний SWF и loadVariables
относительно собственного source base. Самопроверяющиеся фильмы и автономный генератор.
[README EN](player/loading/README.md) / [RU](player/loading/README.ru.md),
[C89](player/loading/main.c), [linked bytes](player/loading/startup.h),
[генератор](player/loading/make_movies.py), [AS root](player/loading/start.as),
[AS child](player/loading/nested/child.as), [API](../include/flashvm/movieclip.h).

<a id="example-player-muted_stream"></a>
### muted_stream

Готовый SWF8 с корневым PCM stream, автономный генератор и исполняемый C89-хост.
[README EN](player/muted_stream/README.md) / [RU](player/muted_stream/README.ru.md),
[C89](player/muted_stream/main.c), [границы](player/muted_stream/bounds.h),
[генератор](player/muted_stream/make_movie.py), [фильм](player/muted_stream/muted-stream.swf).
Пример показывает точное совпадение источника при явном отключении root stream,
владение входом, pin/GC/advance и cleanup. SDL player играет сцену только с --mute;
без него сообщает о неподдержанном потоковом звуке. Нативного аудиовыхода, MP3 decode
и A/V sync пример не добавляет.

<a id="example-player-monitored_loading"></a>
### monitored_loading

C89-хост: owner-thread BEGIN/WAIT/result, per-job deadline и stop до startup I/O.
Использует самостоятельные ресурсы async_loading, все C строки пояснены.
[README EN](player/monitored_loading/README.md) / [RU](player/monitored_loading/README.ru.md),
[C](player/monitored_loading/main.c), [контракт](../doc/LOAD_MONITOR.ru.md).

<a id="example-player-pcm_stream"></a>
### pcm_stream

Двухсекундный SWF8: mono PCM stream 44100→48000 stereo, синий/оранжевый фон,
441/882 Гц. Исполняемый пример для player CLI и тех же байтов через C host,
не sketch и не проверка физического устройства. [README EN](player/pcm_stream/README.md) /
[RU](player/pcm_stream/README.ru.md), [генератор](player/pcm_stream/make_movie.py),
[фильм](player/pcm_stream/pcm-stream.swf),
[смена формата](player/pcm_stream/pcm-segments.swf),
[ADPCM](player/pcm_stream/adpcm-stream.swf), [ADPCM-генератор](player/pcm_stream/make_adpcm.py),
[бюджет подготовки](../doc/PLAYER_STREAM_BUDGETS.ru.md), [контракт](../doc/PLAYER_PCM_STREAMS.ru.md).

<a id="example-player-playback_control"></a>
### playback_control

Самостоятельный C89-хост с командами на безопасных границах владельца: пауза,
одиночные шаги, продолжение и остановка всего запуска. Тонкий CLI переводит
аргументы в C API; IDE может использовать тот же callback без консоли.
[README EN](player/playback_control/README.md) / [RU](player/playback_control/README.ru.md),
[C](player/playback_control/main.c), [SWF8](player/playback_control/start.swf),
[AS-пояснение](player/playback_control/start.as), [генератор](player/playback_control/make_movie.py).
Локальный/linked-buffer запуск не требует сети или image codecs; HTTP включается
явным provider. Пауза шкалы не замораживает скриптовые таймеры и не является
пошаговым отладчиком AVM1.

<a id="example-player-playback_mailbox"></a>
### playback_mailbox

Самостоятельный C89-хост с отдельным OS-потоком контроллера: последнее намерение,
подтверждённые одиночные шаги, STOP и копии скаляров/источника без VM-указателей.
Старт из файла, immutable linked-буфера и HTTP; общий stop latch действует также
при начальной загрузке. Каждый выход будит/дожидается контроллера до release SDK.
[README EN](player/playback_mailbox/README.md) / [RU](player/playback_mailbox/README.ru.md),
[C](player/playback_mailbox/main.c), [SWF](player/playback_mailbox/start.swf),
[AS-пояснение](player/playback_mailbox/start.as), [генератор](player/playback_mailbox/make_movie.py).
Это интерфейс для C/IDE, не готовое GUI и не очередь инструкций отладчика.

<a id="example-player-redirect_loading"></a>
### redirect_loading

Пояснённый C89-хост и самостоятельный Python server: moved root/child/form,
восемь HTTP запросов, четыре логических ресурса, frame/timer assertions.
[README EN](player/redirect_loading/README.md) / [RU](player/redirect_loading/README.ru.md),
[C](player/redirect_loading/main.c), [server](player/redirect_loading/serve.py),
[контракт](../doc/HTTP_REDIRECTS.ru.md).

<a id="example-player-socket_loading"></a>
### socket_loading

Исполняемый C89-хост с явным транспортом POSIX/Winsock: сетевой старт,
дочерние SWF, loadVariables и настройки deadline без libcurl.
[README EN](player/socket_loading/README.md) / [RU](player/socket_loading/README.ru.md),
[исходник](player/socket_loading/main.c), [контракт](../doc/SOCKET_TRANSPORT.ru.md).
Сборка требует FVM_PLAYER_SOCKET_HTTP; DNS синхронный, foreign runtime не подтверждён.

<a id="example-player-unload_loading"></a>
### unload_loading

Самодостаточный C89/AS/SWF8 пример очистки дочернего клипа: медленный активный
запрос отменяется, ожидающий запрос потомка не начинается, peer сохраняется,
новая загрузка доставляется в тот же экземпляр. Старт может идти из URL или
из массива SWF, слинкованного с C-программой, с явной сетевой базой. Подробности и владение:
[README EN](player/unload_loading/README.md) / [RU](player/unload_loading/README.ru.md).
[C](player/unload_loading/main.c), [AS-эскиз](player/unload_loading/start.as),
[генератор](player/unload_loading/make_movies.py), [SWF](player/unload_loading/start.swf),
[сервер](player/unload_loading/serve.py). С v0.697 добавлен корневой вариант с looping PCM: [AS](player/unload_loading/root_start.as),
[SWF](player/unload_loading/root_start.swf). Синтетические unload events не реализованы.

<a id="example-player-wheel_cursor"></a>
### wheel_cursor

Готовый SWF8 с остановленным timeline продолжает принимать wheel и primary button.
Колесо печатает нормализованные строки, нажатие/отпускание скрывает/показывает
нативный курсор. [README EN](player/wheel_cursor/README.md) /
[RU](player/wheel_cursor/README.ru.md), [фильм](player/wheel_cursor/wheel-cursor.swf),
[комментированный AS](player/wheel_cursor/wheel_cursor.as),
[автономный Python-генератор](player/wheel_cursor/make_movie.py).
Фикстура не является новым AS backend: числовой FIR-профиль пока не поддерживает
такой объектный скрипт. Есть реальные SDL dummy/VM тесты, а физический ввод и
чужие ОС требуют отдельного нативного запуска.

The `embedding/standard_text` example also runs `--insets`: bounded paragraph
margins, block indentation, wrapped height and unwrapped fitting on the owner
context. [Contract](../doc/TEXT_INSETS.md). / Режим `--insets` демонстрирует поля
абзаца и авторазмер в том же контексте.

The native `embedding/text_layout` tutorial adds `--indent` and `--hanging-indent`: first-line offsets, unchanged continuation origins and independent paths. [Contract](../doc/TEXT_INDENT.md). / Отступ первой строки и неизменное начало продолжений.

The `embedding/standard_text --indent` mode combines first-line indentation with paragraph margins and checked wrapped/unwrapped fitting. [Contract](../doc/TEXT_INDENT.md). / Первая строка абзаца, поля и проверенный авторазмер.

The native `embedding/text_layout --tabs` mode observes copied 40/80px word anchors after source table mutation and font teardown. [Contract](../doc/TEXT_TABS.md). / Пользовательские tabStops, независимая геометрия и контуры.

The `embedding/standard_text --tabs` mode roots a managed Array, copies current/future tab positions and checks fitted/wrapped geometry. [Contract](../doc/TEXT_TABS.md). / Массив tabStops и проверенный авторазмер поля.

Both `embedding/text_layout` and `embedding/standard_text` now accept `--default-tabs`: font-derived repeating stops, explicit ownership and checked metrics/wrapping. [Contract](../doc/TEXT_DEFAULT_TABS.md). / Повторяющаяся табуляция из метрик шрифта.

The `multimedia/swf_stream_mix --tails` mode demonstrates actual stream EOF handoff, explicit event-only tail pumping, exact retry and exhaustion. [Contract](../doc/AUDIO_MIX_TAILS.md). / Подача хвостов после EOF, точный повтор и исчерпание.

The `multimedia/swf_stream_mix --clock` mode demonstrates a single base/tail submitted-minus-queued epoch, software drain and explicit end. [Contract](../doc/MIX_QUEUE_CLOCK.md). / Общий отсчёт base/tail, подтверждённый software drain и завершение.

The `multimedia/swf_stream_mix --identities` mode demonstrates budgeted tracked adoption, queued ID expiry and safe drain/disable. [Contract](../doc/MIX_QUEUE_IDENTITIES.md). / Ограниченные queued-ID, истечение после drain и безопасное отключение.

The swf_stream_mix --origins mode demonstrates a coherent single-poll stream/category snapshot (software FIFO evidence). / Режим демонстрирует единый опрос stream и категорий программной очереди.

swf_stream_adpcm also demonstrates --inferred bounded partial lengths without a count table, preserving its exact eight-sample oracle. / Пример показывает подготовку по единственной геометрии без таблицы длин.


The [swf_stream_mp3](multimedia/swf_stream_mp3/README.md) tutorial also provides
`--seek INPUT FRAME OUTPUT`: validate signed authored timing, destroy the VM and
export the complete normalized PCM suffix. Position errors preserve output;
exact EOF creates an empty file. See [frame seek contract](../doc/MP3_FRAME_SEEK.md).


The [standard_text](embedding/standard_text/README.md) tutorial also provides
`--scroll`: analytic line/pixel limits, effective viewport geometry and measured
translation of independent glyph contours. See [scroll contract](../doc/TEXT_SCROLL.md).


The [standard_text](embedding/standard_text/README.md) `--scroll-events` mode
records field-first callbacks, unchanged suppression, listener removal and dimension
range notifications plus text/replacement/current-format and bottom-visible-line changes using
host userdata alive until VM teardown. [Contract](../doc/TEXT_SCROLL_EVENTS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_get_spectral_mode` | function | [include/flashvm/microphone_spectral.h:38](../include/flashvm/microphone_spectral.h#L38) |
| `fvm_avm1_microphone_set_spectral_mode` | function | [include/flashvm/microphone_spectral.h:29](../include/flashvm/microphone_spectral.h#L29) |
| `FVM_DeviceBridge` | struct | [include/flashvm/multimedia.h:132](../include/flashvm/multimedia.h#L132) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_extensions_install` | function | [include/flashvm/extensions.h:19](../include/flashvm/extensions.h#L19) |
| `FVM_JitCode` | struct | [src/jit/internal.hpp:84](../src/jit/internal.hpp#L84) |
| `FVM_MediaOutput` | struct | [include/flashvm/multimedia.h:80](../include/flashvm/multimedia.h#L80) |
| `FVM_Object` | struct | [src/core/runtime.hpp:233](../src/core/runtime.hpp#L233) |
| `fvm_pbj_filter_render_rgba8` | function | [include/flashvm/pbj_filter_render.h:60](../include/flashvm/pbj_filter_render.h#L60) |
| `fvm_pbj_filter_texture_set_init` | function | [include/flashvm/pbj_filter_textures.h:42](../include/flashvm/pbj_filter_textures.h#L42) |
| `fvm_pbj_filter_texture_set_sample` | function | [include/flashvm/pbj_filter_textures.h:59](../include/flashvm/pbj_filter_textures.h#L59) |
| `fvm_scene3d_clip_hit_shape` | function | [include/flashvm/scene3d.h:445](../include/flashvm/scene3d.h#L445) |
| `fvm_scene3d_clip_rect` | function | [include/flashvm/scene3d.h:511](../include/flashvm/scene3d.h#L511) |
| `fvm_scene3d_project_fill_path` | function | [include/flashvm/scene3d.h:565](../include/flashvm/scene3d.h#L565) |
| `fvm_scene3d_project_fill_path_device` | function | [include/flashvm/scene3d.h:580](../include/flashvm/scene3d.h#L580) |
| `FVM_Stack` | struct | [src/capi/stack_c.cpp:18](../src/capi/stack_c.cpp#L18) |
| `fvm_swf_font4_open` | function | [include/flashvm/swf_font4.h:34](../include/flashvm/swf_font4.h#L34) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
| `fvm_video_present` | function | [include/flashvm/multimedia.h:189](../include/flashvm/multimedia.h#L189) |
<!-- source-links:end -->

<a id="glossary"></a>
## Глоссарий — алфавитный список всех примеров

Один список без тематических подгрупп. Сортировка по имени примера; одинаковые
имена различаются путём. Это указатель примеров, а не словарь терминов.

- [alsa_output — multimedia/alsa_output](#example-multimedia-alsa_output)
- [animation_audio — player/animation_audio](#example-player-animation_audio)
- [async_loading — player/async_loading](#example-player-async_loading)
- [audio_channels — multimedia/audio_channels](#example-multimedia-audio_channels)
- [background_loading — player/background_loading](#example-player-background_loading)
- [backtrace — debugger/backtrace](#example-debugger-backtrace)
- [binary_text — embedding/binary_text](#example-embedding-binary_text)
- [bitmap_fill — embedding/bitmap_fill](#example-embedding-bitmap_fill)
- [broadcaster — embedding/broadcaster](#example-embedding-broadcaster)
- [callable_objects — extending/callable_objects](#example-extending-callable_objects)
- [channel_cpp98 — embedding/channel_cpp98](#example-embedding-channel_cpp98)
- [channel_inspection — debugger/channel_inspection](#example-debugger-channel_inspection)
- [channel_values — embedding/channel_values](#example-embedding-channel_values)
- [channel_worker — extending/channel_worker](#example-extending-channel_worker)
- [channels — embedding/channels](#example-embedding-channels)
- [clip_actions — embedding/clip_actions](#example-embedding-clip_actions)
- [clutter3d — frontends/clutter3d](#example-frontends-clutter3d)
- [color_matrix_filter — embedding/color_matrix_filter](#example-embedding-color_matrix_filter)
- [configured_host — player/configured_host](#example-player-configured_host)
- [compute_acceleration — embedding/compute_acceleration](#example-embedding-compute_acceleration)
- [cpp98_stack — embedding/cpp98_stack](#example-embedding-cpp98_stack)
- [cubic_extrema — embedding/cubic_extrema](#example-embedding-cubic_extrema)
- [custom_audio_bridge — multimedia/custom_audio_bridge](#example-multimedia-custom_audio_bridge)
- [custom_video_output — multimedia/custom_video_output](#example-multimedia-custom_video_output)
- [cycle_collection — embedding/cycle_collection](#example-embedding-cycle_collection)
- [drawing — embedding/drawing](#example-embedding-drawing)
- [drawing — extending/drawing](#example-extending-drawing)
- [embedded_movie — player/embedded_movie](#example-player-embedded_movie)
- [error.as — actionscript/error.as](#example-actionscript-error-as)
- [event_work_budget — embedding/event_work_budget](#example-embedding-event_work_budget)
- [execution_modes — embedding/execution_modes](#example-embedding-execution_modes)
- [ffmpeg_decode — multimedia/ffmpeg_decode](#example-multimedia-ffmpeg_decode)
- [file_channels — embedding/file_channels](#example-embedding-file_channels)
- [file_channels.as — actionscript/file_channels.as](#example-actionscript-file_channels-as)
- [font_libraries — embedding/font_libraries](#example-embedding-font_libraries)
- [frame_capture — player/frame_capture](#example-player-frame_capture)
- [frame_parts — player/frame_parts](#example-player-frame_parts)
- [function_parameters — embedding/function_parameters](#example-embedding-function_parameters)
- [function_rpc — embedding/function_rpc](#example-embedding-function_rpc)
- [gc — embedding/gc](#example-embedding-gc)
- [gc_workers_channels.as — actionscript/gc_workers_channels.as](#example-actionscript-gc_workers_channels-as)
- [geometry — embedding/geometry](#example-embedding-geometry)
- [gesture_dispatch — embedding/gesture_dispatch](#example-embedding-gesture_dispatch)
- [gesture_recognizer — embedding/gesture_recognizer](#example-embedding-gesture_recognizer)
- [get_timer — embedding/get_timer](#example-embedding-get_timer)
- [gradients — embedding/gradients](#example-embedding-gradients)
- [gtk3 — frontends/gtk3](#example-frontends-gtk3)
- [graphics_atf — embedding/graphics_atf](#example-embedding-graphics_atf)
- [graphics_atf_queue — embedding/graphics_atf_queue](#example-embedding-graphics_atf_queue)
- [graphics_mesh — embedding/graphics_mesh](#example-embedding-graphics_mesh)
- [graphics_mesh_draw — embedding/graphics_mesh_draw](#example-embedding-graphics_mesh_draw)
- [graphics_mesh_project — embedding/graphics_mesh_project](#example-embedding-graphics_mesh_project)
- [graphics_mesh_record — embedding/graphics_mesh_record](#example-embedding-graphics_mesh_record)
- [graphics_mesh_transform — embedding/graphics_mesh_transform](#example-embedding-graphics_mesh_transform)
- [graphics_path — embedding/graphics_path](#example-embedding-graphics_path)
- [graphics_path_vector — embedding/graphics_path_vector](#example-embedding-graphics_path_vector)
- [headless — frontends/headless](#example-frontends-headless)
- [hybrid_heartbeat — embedding/hybrid_heartbeat](#example-embedding-hybrid_heartbeat)
- [image_codecs — embedding/image_codecs](#example-embedding-image_codecs)
- [image_codecs_loading — embedding/image_codecs_loading](#example-embedding-image_codecs_loading)
- [image_loading — player/image_loading](#example-player-image_loading)
- [input — embedding/input](#example-embedding-input)
- [input_queue — embedding/input_queue](#example-embedding-input_queue)
- [jit — embedding/jit](#example-embedding-jit)
- [jit_debug — embedding/jit_debug](#example-embedding-jit_debug)
- [jit_dump — debugger/jit_dump](#example-debugger-jit_dump)
- [jit_instances — embedding/jit_instances](#example-embedding-jit_instances)
- [jit_workers — embedding/jit_workers](#example-embedding-jit_workers)
- [keyboard_listeners — embedding/keyboard_listeners](#example-embedding-keyboard_listeners)
- [keyboard_polling — embedding/keyboard_polling](#example-embedding-keyboard_polling)
- [linux_fb — frontends/linux_fb](#example-frontends-linux_fb)
- [live_variables — debugger/live_variables](#example-debugger-live_variables)
- [loading — player/loading](#example-player-loading)
- [lua_style — extending/lua_style](#example-extending-lua_style)
- [main — embedding/main](#example-embedding-main)
- [main — extending/main](#example-extending-main)
- [manual_collection — embedding/manual_collection](#example-embedding-manual_collection)
- [media — embedding/media](#example-embedding-media)
- [microphone_reference — embedding/microphone_reference](#example-embedding-microphone_reference)
- [media — extending/media](#example-extending-media)
- [media_parts — embedding/media_parts](#example-embedding-media_parts)
- [meta_call — extending/meta_call](#example-extending-meta_call)
- [mixed_input — embedding/mixed_input](#example-embedding-mixed_input)
- [mode_tuning — embedding/mode_tuning](#example-embedding-mode_tuning)
- [monitored_loading — player/monitored_loading](#example-player-monitored_loading)
- [mouse_cursor — embedding/mouse_cursor](#example-embedding-mouse_cursor)
- [mouse_listeners — embedding/mouse_listeners](#example-embedding-mouse_listeners)
- [mouse_wheel — embedding/mouse_wheel](#example-embedding-mouse_wheel)
- [movie_raster_poll — embedding/movie_raster_poll](#example-embedding-movie_raster_poll)
- [movieclip — embedding/movieclip](#example-embedding-movieclip)
- [movieclip — extending/movieclip](#example-extending-movieclip)
- [muted_stream — player/muted_stream](#example-player-muted_stream)
- [native_api — extending/native_api](#example-extending-native_api)
- [native_functions — extending/native_functions](#example-extending-native_functions)
- [network — embedding/network](#example-embedding-network)
- [microphone_spectral — multimedia/microphone_spectral](#example-multimedia-microphone_spectral)
- [network — extending/network](#example-extending-network)
- [object_methods — embedding/object_methods](#example-embedding-object_methods)
- [objects — embedding/objects](#example-embedding-objects)
- [os_ports — embedding/os_ports](#example-embedding-os_ports)
- [parallel_render — embedding/parallel_render](#example-embedding-parallel_render)
- [parsing.as — actionscript/parsing.as](#example-actionscript-parsing-as)
- [pcm_stream — player/pcm_stream](#example-player-pcm_stream)
- [playback_control — player/playback_control](#example-player-playback_control)
- [playback_mailbox — player/playback_mailbox](#example-player-playback_mailbox)
- [property_resolve — embedding/property_resolve](#example-embedding-property_resolve)
- [prototypes — embedding/prototypes](#example-embedding-prototypes)
- [prototypes — extending/prototypes](#example-extending-prototypes)
- [qt5 — frontends/qt5](#example-frontends-qt5)
- [redirect_loading — player/redirect_loading](#example-player-redirect_loading)
- [resource_9p — embedding/resource_9p](#example-embedding-resource_9p)
- [resource_broker — embedding/resource_broker](#example-embedding-resource_broker)
- [resource_debugger — debugger/resource_debugger](#example-debugger-resource_debugger)
- [resource_events — embedding/resource_events](#example-embedding-resource_events)
- [resource_exceptions.as — actionscript/resource_exceptions.as](#example-actionscript-resource_exceptions-as)
- [resource_snapshots — debugger/resource_snapshots](#example-debugger-resource_snapshots)
- [resurrection — embedding/resurrection](#example-embedding-resurrection)
- [pbj_affine_grid — embedding/pbj_affine_grid](#example-embedding-pbj_affine_grid)
- [pbj_filter — embedding/pbj_filter](#example-embedding-pbj_filter)
- [pbj_filter_render — embedding/pbj_filter_render](#example-embedding-pbj_filter_render)
- [pbj_filter_textures — embedding/pbj_filter_textures](#example-embedding-pbj_filter_textures)
- [pbj_float — embedding/pbj_float](#example-embedding-pbj_float)
- [pbj_flow — embedding/pbj_flow](#example-embedding-pbj_flow)
- [pbj_grid — embedding/pbj_grid](#example-embedding-pbj_grid)
- [pbj_info — embedding/pbj_info](#example-embedding-pbj_info)
- [pbj_integer — embedding/pbj_integer](#example-embedding-pbj_integer)
- [pbj_math — embedding/pbj_math](#example-embedding-pbj_math)
- [pbj_matrix — embedding/pbj_matrix](#example-embedding-pbj_matrix)
- [pbj_number — embedding/pbj_number](#example-embedding-pbj_number)
- [pbj_player10 — embedding/pbj_player10](#example-embedding-pbj_player10)
- [pbj_prepare — embedding/pbj_prepare](#example-embedding-pbj_prepare)
- [pbj_records — embedding/pbj_records](#example-embedding-pbj_records)
- [pbj_rgba — embedding/pbj_rgba](#example-embedding-pbj_rgba)
- [pbj_sample_plan — embedding/pbj_sample_plan](#example-embedding-pbj_sample_plan)
- [pbj_shader_layer — embedding/pbj_shader_layer](#example-embedding-pbj_shader_layer)
- [pbj_typed — embedding/pbj_typed](#example-embedding-pbj_typed)
- [pbj_vector — embedding/pbj_vector](#example-embedding-pbj_vector)
- [projective_paint — embedding/projective_paint](#example-embedding-projective_paint)
- [scene3d_bounds — embedding/scene3d_bounds](#example-embedding-scene3d_bounds)
- [scene3d_clip — embedding/scene3d_clip](#example-embedding-scene3d_clip)
- [scene3d_clip_rect — embedding/scene3d_clip_rect](#example-embedding-scene3d_clip_rect)
- [scene3d_copy — embedding/scene3d_copy](#example-embedding-scene3d_copy)
- [scene3d_hit — embedding/scene3d_hit](#example-embedding-scene3d_hit)
- [scene3d_input — embedding/scene3d_input](#example-embedding-scene3d_input)
- [scene3d_path — embedding/scene3d_path](#example-embedding-scene3d_path)
- [scene3d_path_device — embedding/scene3d_path_device](#example-embedding-scene3d_path_device)
- [scene3d_pick — embedding/scene3d_pick](#example-embedding-scene3d_pick)
- [scene3d_plane — embedding/scene3d_plane](#example-embedding-scene3d_plane)
- [scene3d_points — embedding/scene3d_points](#example-embedding-scene3d_points)
- [scene3d_projection — embedding/scene3d_projection](#example-embedding-scene3d_projection)
- [script_functions — embedding/script_functions](#example-embedding-script_functions)
- [script_methods — embedding/script_methods](#example-embedding-script_methods)
- [sdl — frontends/sdl](#example-frontends-sdl)
- [selection — embedding/selection](#example-embedding-selection)
- [shared_mutex — embedding/shared_mutex](#example-embedding-shared_mutex)
- [shared_mutex.as — actionscript/shared_mutex.as](#example-actionscript-shared_mutex-as)
- [socket_loading — player/socket_loading](#example-player-socket_loading)
- [source_breakpoints — debugger/source_breakpoints](#example-debugger-source_breakpoints)
- [speech_android — multimedia/speech_android](#example-multimedia-speech_android)
- [speech_macos — multimedia/speech_macos](#example-multimedia-speech_macos)
- [speech_stt — multimedia/speech_stt](#example-multimedia-speech_stt)
- [speech_tts — multimedia/speech_tts](#example-multimedia-speech_tts)
- [sprite_resources.as — actionscript/sprite_resources.as](#example-actionscript-sprite_resources-as)
- [sqlite — extending/sqlite](#example-extending-sqlite)
- [srecords — embedding/srecords](#example-embedding-srecords)
- [stack_c — extending/stack_c](#example-extending-stack_c)
- [sound_pcm_extract — embedding/sound_pcm_extract](#example-embedding-sound_pcm_extract)
- [sound_sample_data — embedding/sound_sample_data](#example-embedding-sound_sample_data)
- [stage_quality — embedding/stage_quality](#example-embedding-stage_quality)
- [enhanced_microphone — embedding/enhanced_microphone](#example-embedding-enhanced_microphone)
- [stage_video — embedding/stage_video](#example-embedding-stage_video)
- [standard_boolean — embedding/standard_boolean](#example-embedding-standard_boolean)
- [standard_text — embedding/standard_text](#example-embedding-standard_text)
- [stop_binding — multimedia/stop_binding](#example-multimedia-stop_binding)
- [string.as — actionscript/string.as](#example-actionscript-string-as)
- [stroke_outline — embedding/stroke_outline](#example-embedding-stroke_outline)
- [stroke_styles — embedding/stroke_styles](#example-embedding-stroke_styles)
- [swf10_attached_projection — actionscript/swf10_attached_projection](#example-actionscript-swf10_attached_projection)
- [swf10_avc_playback — actionscript/swf10_avc_playback](#example-actionscript-swf10_avc_playback)
- [swf10_content_element — actionscript/swf10_content_element](#example-actionscript-swf10_content_element)
- [swf10_draw_graphics_data — actionscript/swf10_draw_graphics_data](#example-actionscript-swf10_draw_graphics_data)
- [swf10_element_format — actionscript/swf10_element_format](#example-actionscript-swf10_element_format)
- [swf10_font4 — actionscript/swf10_font4](#example-actionscript-swf10_font4)
- [swf10_font_description — actionscript/swf10_font_description](#example-actionscript-swf10_font_description)
- [swf10_font_metrics — actionscript/swf10_font_metrics](#example-actionscript-swf10_font_metrics)
- [swf10_geometry — actionscript/swf10_geometry](#example-actionscript-swf10_geometry)
- [swf10_graphics_bitmap_fill — actionscript/swf10_graphics_bitmap_fill](#example-actionscript-swf10_graphics_bitmap_fill)
- [swf10_graphics_data — actionscript/swf10_graphics_data](#example-actionscript-swf10_graphics_data)
- [swf10_graphics_gradient_fill — actionscript/swf10_graphics_gradient_fill](#example-actionscript-swf10_graphics_gradient_fill)
- [swf10_graphics_options — actionscript/swf10_graphics_options](#example-actionscript-swf10_graphics_options)
- [swf10_graphics_path — actionscript/swf10_graphics_path](#example-actionscript-swf10_graphics_path)
- [swf10_graphics_path_object — actionscript/swf10_graphics_path_object](#example-actionscript-swf10_graphics_path_object)
- [swf10_graphics_shader_fill — actionscript/swf10_graphics_shader_fill](#example-actionscript-swf10_graphics_shader_fill)
- [swf10_graphics_stroke — actionscript/swf10_graphics_stroke](#example-actionscript-swf10_graphics_stroke)
- [swf10_graphics_triangles — actionscript/swf10_graphics_triangles](#example-actionscript-swf10_graphics_triangles)
- [swf10_group_element — actionscript/swf10_group_element](#example-actionscript-swf10_group_element)
- [swf10_shader_async — actionscript/swf10_shader_async](#example-actionscript-swf10_shader_async)
- [swf10_shader_bitmap — actionscript/swf10_shader_bitmap](#example-actionscript-swf10_shader_bitmap)
- [swf10_shader_control — actionscript/swf10_shader_control](#example-actionscript-swf10_shader_control)
- [swf10_shader_data — actionscript/swf10_shader_data](#example-actionscript-swf10_shader_data)
- [swf10_shader_declarations — actionscript/swf10_shader_declarations](#example-actionscript-swf10_shader_declarations)
- [swf10_shader_event — actionscript/swf10_shader_event](#example-actionscript-swf10_shader_event)
- [swf10_shader_filter — actionscript/swf10_shader_filter](#example-actionscript-swf10_shader_filter)
- [swf10_shader_filter_apply — actionscript/swf10_shader_filter_apply](#example-actionscript-swf10_shader_filter_apply)
- [swf10_shader_filter_layer — actionscript/swf10_shader_filter_layer](#example-actionscript-swf10_shader_filter_layer)
- [swf10_shader_filter_layer_textures — actionscript/swf10_shader_filter_layer_textures](#example-actionscript-swf10_shader_filter_layer_textures)
- [swf10_shader_filter_snapshot — actionscript/swf10_shader_filter_snapshot](#example-actionscript-swf10_shader_filter_snapshot)
- [swf10_shader_flow — actionscript/swf10_shader_flow](#example-actionscript-swf10_shader_flow)
- [swf10_shader_integer — actionscript/swf10_shader_integer](#example-actionscript-swf10_shader_integer)
- [swf10_shader_job — actionscript/swf10_shader_job](#example-actionscript-swf10_shader_job)
- [swf10_shader_math — actionscript/swf10_shader_math](#example-actionscript-swf10_shader_math)
- [swf10_shader_matrix — actionscript/swf10_shader_matrix](#example-actionscript-swf10_shader_matrix)
- [swf10_shader_number — actionscript/swf10_shader_number](#example-actionscript-swf10_shader_number)
- [swf10_shader_projective — actionscript/swf10_shader_projective](#example-actionscript-swf10_shader_projective)
- [swf10_shader_texture — actionscript/swf10_shader_texture](#example-actionscript-swf10_shader_texture)
- [swf10_shader_typed — actionscript/swf10_shader_typed](#example-actionscript-swf10_shader_typed)
- [swf10_shader_vector_math — actionscript/swf10_shader_vector_math](#example-actionscript-swf10_shader_vector_math)
- [swf10_space_justifier — actionscript/swf10_space_justifier](#example-actionscript-swf10_space_justifier)
- [swf10_text_block — actionscript/swf10_text_block](#example-actionscript-swf10_text_block)
- [swf10_file_load — actionscript/swf10_file_load](#example-actionscript-swf10_file_load)
- [swf10_native_file_load — actionscript/swf10_native_file_load](#example-actionscript-swf10_native_file_load)
- [swf10_sample_data_event — actionscript/swf10_sample_data_event](#example-actionscript-swf10_sample_data_event)
- [swf10_dynamic_sound — actionscript/swf10_dynamic_sound](#example-actionscript-swf10_dynamic_sound)
- [swf10_sound_extract — actionscript/swf10_sound_extract](#example-actionscript-swf10_sound_extract)
- [swf10_spatial_basis — actionscript/swf10_spatial_basis](#example-actionscript-swf10_spatial_basis)
- [swf10_spatial_bitmap_draw — actionscript/swf10_spatial_bitmap_draw](#example-actionscript-swf10_spatial_bitmap_draw)
- [swf10_spatial_bitmap_mask — actionscript/swf10_spatial_bitmap_mask](#example-actionscript-swf10_spatial_bitmap_mask)
- [swf10_spatial_bounds — actionscript/swf10_spatial_bounds](#example-actionscript-swf10_spatial_bounds)
- [swf10_spatial_copy — actionscript/swf10_spatial_copy](#example-actionscript-swf10_spatial_copy)
- [swf10_spatial_hit — actionscript/swf10_spatial_hit](#example-actionscript-swf10_spatial_hit)
- [swf10_projective_mesh — actionscript/swf10_projective_mesh](#example-actionscript-swf10_projective_mesh)
- [swf10_projective_paint — actionscript/swf10_projective_paint](#example-actionscript-swf10_projective_paint)
- [swf10_projective_stroke — actionscript/swf10_projective_stroke](#example-actionscript-swf10_projective_stroke)
- [swf10_spatial_input — actionscript/swf10_spatial_input](#example-actionscript-swf10_spatial_input)
- [swf10_spatial_points — actionscript/swf10_spatial_points](#example-actionscript-swf10_spatial_points)
- [swf10_spatial_render — actionscript/swf10_spatial_render](#example-actionscript-swf10_spatial_render)
- [swf10_spatial_tree — actionscript/swf10_spatial_tree](#example-actionscript-swf10_spatial_tree)
- [swf10_text_options — actionscript/swf10_text_options](#example-actionscript-swf10_text_options)
- [swf10_typed_data — actionscript/swf10_typed_data](#example-actionscript-swf10_typed_data)
- [swf11_mouse_cursor_data — actionscript/swf11_mouse_cursor_data](#example-actionscript-swf11_mouse_cursor_data)
- [swf11_stage_video_events — actionscript/swf11_stage_video_events](#example-actionscript-swf11_stage_video_events)
- [swf12_enhanced_microphone — actionscript/swf12_enhanced_microphone](#example-actionscript-swf12_enhanced_microphone)
- [swf11_stage_video_objects — actionscript/swf11_stage_video_objects](#example-actionscript-swf11_stage_video_objects)
- [swf13_gc_hint — actionscript/swf13_gc_hint](#example-actionscript-swf13_gc_hint)
- [swf13_net_stream_dispose — actionscript/swf13_net_stream_dispose](#example-actionscript-swf13_net_stream_dispose)
- [swf13_output_progress — actionscript/swf13_output_progress](#example-actionscript-swf13_output_progress)
- [swf13_remove_children — actionscript/swf13_remove_children](#example-actionscript-swf13_remove_children)
- [swf13_zws — actionscript/swf13_zws](#example-actionscript-swf13_zws)
- [swf_audio — multimedia/swf_audio](#example-multimedia-swf_audio)
- [swf_audio_queue — multimedia/swf_audio_queue](#example-multimedia-swf_audio_queue)
- [swf_event_mixer — multimedia/swf_event_mixer](#example-multimedia-swf_event_mixer)
- [swf_mix — multimedia/swf_mix](#example-multimedia-swf_mix)
- [swf_mp3 — multimedia/swf_mp3](#example-multimedia-swf_mp3)
- [swf_polyphony — multimedia/swf_polyphony](#example-multimedia-swf_polyphony)
- [swf_queued_identity — multimedia/swf_queued_identity](#example-multimedia-swf_queued_identity)
- [swf_stream — multimedia/swf_stream](#example-multimedia-swf_stream)
- [swf_stream_adpcm — multimedia/swf_stream_adpcm](#example-multimedia-swf_stream_adpcm)
- [swf_stream_mix — multimedia/swf_stream_mix](#example-multimedia-swf_stream_mix)
- [swf_stream_mp3 — multimedia/swf_stream_mp3](#example-multimedia-swf_stream_mp3)
- [swf_voice_reuse — multimedia/swf_voice_reuse](#example-multimedia-swf_voice_reuse)
- [system_devices — multimedia/system_devices](#example-multimedia-system_devices)
- [tables_debug — embedding/tables_debug](#example-embedding-tables_debug)
- [text — embedding/text](#example-embedding-text)
- [text_layout — embedding/text_layout](#example-embedding-text_layout)
- [timers — embedding/timers](#example-embedding-timers)
- [unload_loading — player/unload_loading](#example-player-unload_loading)
- [url_encoding — embedding/url_encoding](#example-embedding-url_encoding)
- [wheel_cursor — player/wheel_cursor](#example-player-wheel_cursor)
- [worker_channels — embedding/worker_channels](#example-embedding-worker_channels)
- [worker_lifecycle — embedding/worker_lifecycle](#example-embedding-worker_lifecycle)
- [worker_stop — embedding/worker_stop](#example-embedding-worker_stop)
- [workers — embedding/workers](#example-embedding-workers)

Execution budgets and worker-stop behavior for Key/Mouse/Selection tutorials:
[EN](../doc/INPUT_EVENT_BUDGET.md) / [RU](../doc/INPUT_EVENT_BUDGET.ru.md).

Prepared streaming PCM normalization is covered by the existing [swf_stream tutorial](multimedia/swf_stream/README.md#prepared-pcm-normalization-v0763--нормализация-подготовленного-pcm).

The existing [swf_stream tutorial](multimedia/swf_stream/README.md#explicit-storage-budget-v0766--явный-бюджет-памяти) also demonstrates explicit preparation ceilings and native storage observations after VM teardown.

## Stream recovery v0.769 / Восстановление очереди

Observed empty native stream queues with authorized work are paused, primed and
resumed by the worker. Initial/gated/finished streams are excluded. Existing
audio_underruns and optional bounded traces report observations, not DAC behavior.
Пустая очередь при разрешённых данных вызывает повторное наполнение; начало,
будущие кадры и EOF не считаются underrun. Ошибки backend передаются владельцу.
[EN](../doc/PLAYER_STREAM_RECOVERY.md) / [RU](../doc/PLAYER_STREAM_RECOVERY.ru.md).

### FP11.0: timeline flag and cubic path / Флаг таймлайна и кубический контур

[TimelinePathMovie.as](actionscript/swf13_timeline_paths/TimelinePathMovie.as) · [EN](actionscript/swf13_timeline_paths/README.md) / [RU](actionscript/swf13_timeline_paths/README.ru.md) · [API](../doc/AVM2_TIMELINE_PATHS.md).

### Native graphics device / Нативное графическое устройство

[main.c](embedding/graphics_device/main.c) · [EN](embedding/graphics_device/README.md) / [RU](embedding/graphics_device/README.ru.md) · [API](../doc/GRAPHICS_DEVICE.md).
