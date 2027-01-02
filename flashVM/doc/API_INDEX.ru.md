# Указатель C API FlashVM

**0.3189 · R55.** [Установить нативный сигнал FRE](FVM_FRE_EXTENSION_STATUS_NOTIFY.ru.md) · [Число ожидающих статусов](FVM_FRE_EXTENSION_STATUS_PENDING.ru.md).

**0.3113 · AIR 50/51.** [ExtensionContext.getExtensionInfo и ExtensionInfo.load](AIR_EXTENSION_INFO.ru.md) позволяют проверить регистрацию, прочитать метаданные и запустить расширение. Для переводов выбирается первая непустая запись XML в порядке документа.

**0.3111 · AIR 50/51.** Для активации через `ExtensionContext.loadExtension(id, null)` хост может заранее зарегистрировать [проверенный ANE](FVM_FRE_EXTENSION_DEFER_ANE.ru.md) или [обработчики FRE](FVM_FRE_EXTENSION_DEFER.ru.md). До активации createExtensionContext возвращает null, а [fvm_fre_context_create](../include/flashvm/fre.h#L101) возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).

[fvm_fre_extension_publish](FVM_FRE_EXTENSION_PUBLISH.ru.md) открывает доступ к доверенной фабрике коду AIR одной VM.

[fvm_fre_context_object](FVM_FRE_CONTEXT_OBJECT.ru.md) · [fvm_fre_context_dispatcher](FVM_FRE_CONTEXT_DISPATCHER.ru.md)

[fvm_fre_extension_open_ane](FVM_FRE_EXTENSION_OPEN_ANE.ru.md) связывает проверенную пару библиотек ANE с обработчиками хоста.

[StyxTerminal.previewModelGLB](STYX_TERMINAL_PREVIEW_MODEL_GLB.ru.md) открывает и статические сцены, и сетки с костями.

[GLB в IDE через StyxTerminal.previewGLB](STYX_TERMINAL_PREVIEW_GLB.ru.md)

[BitmapData.drawModelWire3D](AVM2_BITMAPDATA_DRAW_MODEL_WIRE_3D.ru.md)

[Прямой вывод 3D в общую текстуру GLES3](MODEL_TEXTURE.ru.md)

[FRECallObjectMethod: встроенные операции ByteArray](FRECALLOBJECTMETHOD.ru.md)

[fvm_bitmap_set_model_glb](FVM_BITMAP_SET_MODEL_GLB.ru.md)

[PCM через VFS DisVM](STYX_RPC_PCM.ru.md) · [open](FVM_STYXRPC_PCM_OPEN.ru.md) · [recv](FVM_STYXRPC_PCM_RECV.ru.md) · [send](FVM_STYXRPC_PCM_SEND.ru.md) · [output](FVM_STYXRPC_PCM_OUTPUT.ru.md) · [close](FVM_STYXRPC_PCM_CLOSE.ru.md)

[Управляемая парная PCM-очередь](STYX_RPC_PCM_QUEUE.ru.md) · [Командный worker](STYX_RPC_PCM_QUEUE_WORKER.ru.md)

[Асинхронный вывод PCM](STYX_RPC_PCM_ASYNC.ru.md) · [start](FVM_STYXRPC_PCM_ASYNC_START.ru.md) · [output](FVM_STYXRPC_PCM_ASYNC_OUTPUT.ru.md) · [status](FVM_STYXRPC_PCM_ASYNC_STATUS.ru.md) · [destroy](FVM_STYXRPC_PCM_ASYNC_DESTROY.ru.md)


[BitmapData.drawMesh3D](AVM2_BITMAPDATA_DRAW_MESH_3D.ru.md) · [BitmapData.setModel3D](AVM2_BITMAPDATA_SET_MODEL_3D.ru.md) · [BitmapData.setSmdSkin3D](AVM2_BITMAPDATA_SET_SMD_SKIN_3D.ru.md) · [BitmapData.drawModel3D](AVM2_BITMAPDATA_DRAW_MODEL_3D.ru.md) · [fvm_stage3d_mesh_renderer_info](FVM_STAGE3D_MESH_RENDERER_INFO.ru.md)

[FREAcquireByteArray](FREACQUIREBYTEARRAY.ru.md) · [FREReleaseByteArray](FRERELEASEBYTEARRAY.ru.md)

[FREAcquireBitmapData](FREACQUIREBITMAPDATA.ru.md) · [FREAcquireBitmapData2](FREACQUIREBITMAPDATA2.ru.md) · [FREInvalidateBitmapDataRect](FREINVALIDATEBITMAPDATARECT.ru.md) · [FREReleaseBitmapData](FRERELEASEBITMAPDATA.ru.md)

[FREGetArrayLength](FREGETARRAYLENGTH.ru.md) · [FREGetArrayElementAt](FREGETARRAYELEMENTAT.ru.md) · [FRESetArrayLength](FRESETARRAYLENGTH.ru.md) · [FRESetArrayElementAt](FRESETARRAYELEMENTAT.ru.md)

[FRENewObject](FRENEWOBJECT.ru.md) · [FREGetObjectProperty](FREGETOBJECTPROPERTY.ru.md) · [FRESetObjectProperty](FRESETOBJECTPROPERTY.ru.md)

[Опрос провайдеров и смена живого рендерера](STAGE3D_RUNTIME_RENDERERS.ru.md).

[R17 · Автоматический выбор GPU и проверка Stage3D](STAGE3D_GLES.ru.md) · [fvm_stage3d_set_renderer](FVM_STAGE3D_SET_RENDERER.ru.md) · [fvm_stage3d_renderer_info](FVM_STAGE3D_RENDERER_INFO.ru.md)

[R55 · Точные целые числа в FRE](FRE_ADAPTER.ru.md#integers) · [FREGetObjectAsInt32](FREGETOBJECTASINT32.ru.md) · [FRENewObjectFromInt32](FRENEWOBJECTFROMINT32.ru.md) · [FREGetObjectAsUint32](FREGETOBJECTASUINT32.ru.md) · [FRENewObjectFromUint32](FRENEWOBJECTFROMUINT32.ru.md)

[R55 · Асинхронные события FRE в AVM2](FRE_ADAPTER.ru.md#status) · [FREDispatchStatusEventAsync](FREDISPATCHSTATUSEVENTASYNC.ru.md) · [fvm_fre_context_poll_status](FVM_FRE_CONTEXT_POLL_STATUS.ru.md) · [fvm_fre_context_dispatch_status](FVM_FRE_CONTEXT_DISPATCH_STATUS.ru.md)

[R55 · Сохранение значений ActionScript между вызовами FRE](FRE_ADAPTER.ru.md#script-data) · [FRESetContextActionScriptData](FRESETCONTEXTACTIONSCRIPTDATA.ru.md) · [FREGetContextActionScriptData](FREGETCONTEXTACTIONSCRIPTDATA.ru.md)

[R55 · Обработчики FRE и отзыв функций](FRE_ADAPTER.ru.md)

[fvm_fre_extension_open](FVM_FRE_EXTENSION_OPEN.ru.md) · [fvm_fre_context_create](FVM_FRE_CONTEXT_CREATE.ru.md) · [fvm_fre_context_function](FVM_FRE_CONTEXT_FUNCTION.ru.md) · [fvm_fre_context_dispose](FVM_FRE_CONTEXT_DISPOSE.ru.md) · [fvm_fre_extension_close](FVM_FRE_EXTENSION_CLOSE.ru.md) · [FREGetContextNativeData](FREGETCONTEXTNATIVEDATA.ru.md) · [FRESetContextNativeData](FRESETCONTEXTNATIVEDATA.ru.md) · [FREGetObjectType](FREGETOBJECTTYPE.ru.md) · [FREGetObjectAsDouble](FREGETOBJECTASDOUBLE.ru.md) · [FRENewObjectFromDouble](FRENEWOBJECTFROMDOUBLE.ru.md) · [FREGetObjectAsBool](FREGETOBJECTASBOOL.ru.md) · [FRENewObjectFromBool](FRENEWOBJECTFROMBOOL.ru.md) · [FREGetObjectAsUTF8](FREGETOBJECTASUTF8.ru.md) · [FRENewObjectFromUTF8](FRENEWOBJECTFROMUTF8.ru.md)

[Поверхность GLB и пять карт PBR](../../common/modelio/doc/modelio_gltf_decode_surface.ru.md). Сетка принадлежит вызывающему, встроенные изображения заимствуют исходный GLB. Поддержан TEXCOORD_0. Декодирование пикселей и отображение остаются открытыми.

[R55 · Библиотеки ANE для выбранной платформы](FVM_ANE_READ_LIBRARY.ru.md).

[R55: Выбор метаданных платформы ANE](FVM_ANE_SELECT_PLATFORM.ru.md).

[R55: Чтение XML-дескриптора ANE](FVM_ANE_READ_DESCRIPTOR.ru.md).

[Одна кнопка AS3 со сменными обработчиками C и DisVM](../examples/embedding/lease_button/README.ru.md) — Исходник SWF, настоящая DSO, DisVM, переключение и отзыв функций: урок с кликами и двумя режимами VM.

[Заимствованный срез встроенного изображения GLB](../../common/modelio/doc/modelio_gltf_view_image.ru.md) — Объявленный тип PNG/JPEG и ограниченный диапазон BIN, без открытия URI и декодирования пикселей.

[Передача функций локальных модулей и DisVM без глобальных имён](AIR_RUNTIME.ru.md#native-private)

[fvm_native_lease_create](FVM_NATIVE_LEASE_CREATE.ru.md) · [fvm_native_module_function](FVM_NATIVE_MODULE_FUNCTION.ru.md) · [fvm_styxrpc_module_lease](FVM_STYXRPC_MODULE_LEASE.ru.md) · [fvm_styxrpc_module_unload](FVM_STYXRPC_MODULE_UNLOAD.ru.md)

[Нативные lease-callbacks String.replace](AIR_RUNTIME.ru.md#native-module-replace).

[Метаданные текстур и sampler GLB](../../common/modelio/doc/modelio_gltf_decode_texture.ru.md).

[Таймеры AS3 с нативными lease-функциями](AIR_RUNTIME.ru.md#native-module-timers).

[Доставка событий AVM2 нативным lease-функциям](AIR_RUNTIME.ru.md#native-module-events).

[Нативные lease-callbacks Array и Vector](AIR_RUNTIME.ru.md#native-module-collections).

[Метаданные PBR-материала GLB](../../common/modelio/doc/modelio_gltf_decode_material.ru.md).

[Вызов явно переданных нативных функций из AVM2](AIR_RUNTIME.ru.md#native-module-avm2).

[Камеры GLB и матрицы проекции](../../common/modelio/doc/modelio_gltf_decode_camera.ru.md) · [modelio_gltf_camera_projection](../../common/modelio/doc/modelio_gltf_camera_projection.ru.md).

[Уничтожение владельца нативного модуля](AIR_RUNTIME.ru.md#native-module-owner-teardown).

[R55: Локальный загрузчик нативных C-модулей](AIR_RUNTIME.ru.md#native-module-loader).

[R53: Запросы String, Array и Vector AIR 51](AIR_RUNTIME.ru.md#air51-sequences).

[R54: Событие AIR PermissionEvent](AIR_RUNTIME.ru.md#permission-event).

[R55: Согласуемая локальная таблица v3](AIR_RUNTIME.ru.md#native-table-v3).

[R55: Время жизни модуля в рабочих контекстах](AIR_RUNTIME.ru.md#native-workers).

[Переносимые таблицы имён STEPcode](../../external/stepcode/README.ru.md#portable-names).

[R52: Подстановка и условное чтение членов AS3](AIR_RUNTIME.ru.md#nullish).

[R55: Групповой отзыв перед выгрузкой модуля](AIR_RUNTIME.ru.md#native-group).

[R54: Разрешения захвата в AIR](AIR_RUNTIME.ru.md#capture-access).

[R55: Отзыв нативной функции](AIR_RUNTIME.ru.md#native-leases).

[R53: Base64 и hex для ByteArray AIR 51](AIR_RUNTIME.ru.md#binary-text).

[R49: Явные корни AIR для SWF44, SWF50 и SWF51](AIR_RUNTIME.ru.md#roots).

[R44: SWF39–43 в инструментах AS3 и VM](SWF43_SUBSET.ru.md#targets).

[R39: SWF38 и выбор аудиовыхода с разрешения хоста](SWF38_SUBSET.ru.md#targets).

[R38: SWF37 и переносимые векторные страницы](SWF37_SUBSET.ru.md#targets).

[R37: SWF36 и выдача устройств по URL фильма](SWF36_SUBSET.ru.md#targets).

[R36: SWF35 и метаданные сферического видео](SWF35_SUBSET.ru.md#targets).

[R35: SWF34, FP23 и локальные разрешения AVM2](SWF34_SUBSET.ru.md#targets).

[R34: SWF32–33, память GPU и восстановление Loader](SWF33_SUBSET.ru.md#targets).

[R32: SWF31, FP20 и поворот StageVideo](SWF31_SUBSET.ru.md#targets).

[R31: SWF30 и методы коллекций FP19](SWF30_SUBSET.ru.md#targets).

[R30: Плотность пикселей Stage3D и масштаб браузера](SWF29_SUBSET.ru.md#scale).

[R30: SWF29 и raw ATF v3](SWF29_SUBSET.ru.md#targets).

[R29: SWF28, FP17 и сравнение исторических SDK](SWF28_SUBSET.ru.md#targets).

[R28: Standard Constrained на CPU](SWF27_SUBSET.ru.md#limited).

[R28: Инструменты SWF27 и предел FP16](SWF27_SUBSET.ru.md#targets).

[R27: Масштаб Stage и координаты устройства](SWF26_SUBSET.ru.md#zoom).

[R27: Очистка целей FP15 и перенос D24S8](SWF26_SUBSET.ru.md#preserve).

[R27: Цели SWF26 и профили вызывающего кода FP15](SWF26_SUBSET.ru.md#targets).

[R26: Несколько целей рендеринга SWF25 Standard](GRAPHICS_AGAL2.ru.md#guest-mrt-02831).

[R26: Гостевые текстуры RGBA16F и отрисовка SWF25](GRAPHICS_AGAL2.ru.md#guest-half-02829).

[R26: Явное включение Standard на CPU и гостевой AGAL2 в SWF25](GRAPHICS_AGAL2.ru.md#guest-standard-02828).

[R26: MSAA для MRT и смешивание по выходам](GRAPHICS_AGAL2.ru.md#mrt-msaa-02827).

[R26: Цели RGBA16F с выбором грани и MSAA](GRAPHICS_AGAL2.ru.md#half-scope-02826).

[R26: Смешивание RGBA16F](GRAPHICS_AGAL2.ru.md#half-blend-02825).

[R26: Смешанный нативный MRT RGBA16F](GRAPHICS_AGAL2.ru.md#rgba16f-mrt-02823).

[R26: Нативное хранение и выборка RGBA16F](GRAPHICS_AGAL2.ru.md#rgba16f-storage-02822).

[fvm_graphics_texture_layout_half](FVM_GRAPHICS_TEXTURE_LAYOUT_HALF.ru.md) · [fvm_graphics_texture_upload_half](FVM_GRAPHICS_TEXTURE_UPLOAD_HALF.ru.md) · [fvm_graphics_texture_read_half](FVM_GRAPHICS_TEXTURE_READ_HALF.ru.md).

[R26: Mip после слияния ветвей](GRAPHICS_AGAL2.ru.md#converged-flow-mip-02821).

[R26: Квадраты производных на одинаковых пробах MSAA](GRAPHICS_AGAL2.ru.md#derivative-msaa-02818).

[R26: Атомарный CPU-растр нескольких целей](GRAPHICS_AGAL2.ru.md#mrt-draw-02817).

[R26: Полные результаты фрагмента MRT](GRAPHICS_AGAL2.ru.md#mrt-results-02816).

[R26: Программируемая глубина фрагмента AGAL2](GRAPHICS_AGAL2.ru.md#fragment-depth-02815).

[R26: Отбрасывание после зависимостей квадрата](GRAPHICS_AGAL2.ru.md#derivative-kill-02814).

[R26: Производные после слияния ветвей AGAL2](GRAPHICS_AGAL2.ru.md#derivative-reconvergence-02813).

[R26: Выровненный неявный mip в квадратах производных](GRAPHICS_AGAL2.ru.md#derivative-mip-02812).

[R26: Производные текстур без mip](GRAPHICS_AGAL2.ru.md#derivative-textures-02811).

[R26: Выровненные производные фрагментов](GRAPHICS_AGAL2.ru.md#derivatives-02810).

[R26: Выборка TEX без mip в ветвлениях AGAL2](GRAPHICS_AGAL2.ru.md#flow-tex-02808).

[R26: Ограничение работы CPU-шейдеров AGAL2](GRAPHICS_AGAL2.ru.md#draw-work-02807).

[fvm_graphics_texture_bind2](FVM_GRAPHICS_TEXTURE_BIND2.ru.md) · [fvm_graphics_texture_get_bound2](FVM_GRAPHICS_TEXTURE_GET_BOUND2.ru.md) · [fvm_graphics_program_sampler2](FVM_GRAPHICS_PROGRAM_SAMPLER2.ru.md) · [fvm_graphics_program_sampler_encoding2](FVM_GRAPHICS_PROGRAM_SAMPLER_ENCODING2.ru.md) · [fvm_graphics_program_set_sampler_state2](FVM_GRAPHICS_PROGRAM_SET_SAMPLER_STATE2.ru.md) · [fvm_graphics_program_get_sampler_state2](FVM_GRAPHICS_PROGRAM_GET_SAMPLER_STATE2.ru.md).

[R26: Шестнадцать семплеров фрагмента AGAL2](GRAPHICS_AGAL2.ru.md#samplers-02806).

[fvm_graphics_program_run2](FVM_GRAPHICS_PROGRAM_RUN2.ru.md) · [fvm_graphics_program_run_bound2](FVM_GRAPHICS_PROGRAM_RUN_BOUND2.ru.md) · [fvm_graphics_program_run_bound_vertex2](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX2.ru.md).
[fvm_graphics_program_run_fragment2](FVM_GRAPHICS_PROGRAM_RUN_FRAGMENT2.ru.md) · [fvm_graphics_program_run_bound_fragment2](FVM_GRAPHICS_PROGRAM_RUN_BOUND_FRAGMENT2.ru.md).
[fvm_graphics_device_draw_triangles_mrt2](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT2.ru.md).

[R26: Десять varying AGAL2 и полный ABI записей C](GRAPHICS_AGAL2.ru.md#varyings-02804).

[R26: 1024 команды AGAL2 и точный учёт хранилища](GRAPHICS_AGAL2.ru.md#tokens-02802).

[R26: Структурные ветвления AGAL2](GRAPHICS_AGAL2.ru.md#flow-02801).

[R26: Полный банк vc AGAL2](GRAPHICS_AGAL2.ru.md#vc-02800).

[R26: Расширенный банк fc AGAL2](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS_OPTIONS.ru.md).

[R16: привязка атрибутов AS3](AVM2_CONTEXT3D_SET_VERTEX_BUFFER.ru.md).

[R16: атрибуты вершин и вызов AGAL](GRAPHICS_VERTEX.ru.md).

[R16: выбор программы и константы AS3](AVM2_STAGE3D_PROGRAMS.ru.md).

[R16: привязка программы и банки констант](FVM_GRAPHICS_PROGRAM_BIND.ru.md).

[Программы AS3 (R14)](AVM2_STAGE3D_PROGRAMS.ru.md).


[Нативные программы AGAL1 (R14/R15)](GRAPHICS_PROGRAM.ru.md) · [Пример C90](../examples/embedding/graphics_program/README.ru.md).


[Таблица нативного C API v1 (R55)](NATIVE_API.ru.md) · [Туториал C89](../examples/extending/native_api/README.ru.md).

[Бинарный текст Base64/hex: общий C API (R53)](BINARY_TEXT.ru.md) · [Туториал C90](../examples/embedding/binary_text/README.ru.md).

[Хранилище текстур RGBA8](GRAPHICS_TEXTURE.ru.md). [Эталонный сэмплер RGBA8](GRAPHICS_SAMPLER.ru.md). [AGAL tex и слоты](GRAPHICS_AGAL_TEXTURE.ru.md). [Нативный вывод в текстуру](GRAPHICS_RENDER_TEXTURE.ru.md).

[Выбор графических провайдеров](GRAPHICS_BACKEND_CHOICES.ru.md).
[Графические зависимости из исходников](../../external/graphics/README.ru.md).

- Graphics device / Графическое устройство: [EN](GRAPHICS_DEVICE.md) / [RU](GRAPHICS_DEVICE.ru.md).
- Graphics device submit / Пакет команд: [EN](FVM_GRAPHICS_DEVICE_SUBMIT.md) / [RU](FVM_GRAPHICS_DEVICE_SUBMIT.ru.md).
- Typed graphics buffers / Типизированные буферы графики: [create](FVM_GRAPHICS_BUFFER_CREATE_TYPED.ru.md) · [info](FVM_GRAPHICS_BUFFER_INFO.ru.md) · [upload](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.ru.md).
- Stage3D and Context3D software lifecycle / Жизненный цикл Stage3D: [EN](AVM2_STAGE3D.md) / [RU](AVM2_STAGE3D.ru.md).
- [Буферы геометрии AS3](AVM2_STAGE3D_BUFFERS.ru.md).
- [Текстуры AS3](AVM2_STAGE3D_TEXTURES.ru.md).
- Stage3D host info and readback / Снимки хоста: [info](FVM_STAGE3D_INFO.ru.md) · [readback](FVM_STAGE3D_READBACK.ru.md).
- Graphics pipeline state / Состояние pipeline: [EN](FVM_GRAPHICS_DEVICE_SET_PIPELINE.md) / [RU](FVM_GRAPHICS_DEVICE_SET_PIPELINE.ru.md).
- MovieClip.isPlaying / GraphicsPath.cubicCurveTo: [EN](AVM2_TIMELINE_PATHS.md) / [RU](AVM2_TIMELINE_PATHS.ru.md).
- System.pauseForGCIfCollectionImminent: [EN](AVM2_GC_HINT.md) / [RU](AVM2_GC_HINT.ru.md).
- NetStream.dispose: [EN](AVM2_NET_STREAM_DISPOSE.md) / [RU](AVM2_NET_STREAM_DISPOSE.ru.md).
- DisplayObjectContainer.stopAllMovieClips: [EN](AVM2_STOP_ALL_MOVIE_CLIPS.md) / [RU](AVM2_STOP_ALL_MOVIE_CLIPS.ru.md).
- DisplayObjectContainer.removeChildren: [EN](AVM2_REMOVE_CHILDREN.md) / [RU](AVM2_REMOVE_CHILDREN.ru.md).

- [Допуск аппаратных FFT и DMA](COMPUTE_PROVIDER.ru.md): [fvm_runtime_create_with_compute](FVM_RUNTIME_CREATE_WITH_COMPUTE.ru.md) · [fvm_runtime_compute_info](FVM_RUNTIME_COMPUTE_INFO.ru.md).

- [Ускорение вычислений при запуске](COMPUTE_ACCELERATION.ru.md): [fvm_runtime_acceleration](FVM_RUNTIME_ACCELERATION.ru.md) · [fvm_runtime_copy_backend](FVM_RUNTIME_COPY_BACKEND.ru.md) · [fvm_runtime_copy_bytes](FVM_RUNTIME_COPY_BYTES.ru.md).

- Файловое окно Linux на SWF и независимые виджеты IDE: [EN](LINUX_SWF_FILE_WINDOW.md) / [RU](LINUX_SWF_FILE_WINDOW.ru.md).
- История SWF 1–43 и Flash Player 1–32: [EN](SWF_HISTORY.md) / [RU](SWF_HISTORY.ru.md).
- Роадмап SWF 10–51 / FP32 + AIR (R01–R55): [EN](SWF13_3D_ROADMAP.md) / [RU](SWF13_3D_ROADMAP.ru.md).

[AIR и SWF 44–51: R49–R55, C ABI, DisVM и ANE/FRE](AIR_COMPATIBILITY_ROADMAP.ru.md)
- Журнал ограничений и доступа: [EN](SWF_HOST_LIMITS.md) / [RU](SWF_HOST_LIMITS.ru.md).
- Enhanced microphone, подтверждённые параметры и обмен владельца: [EN](AVM2_MICROPHONE_ENHANCED.md) / [RU](AVM2_MICROPHONE_ENHANCED.ru.md).
  - [fvm_avm1_microphone_enhanced_init](FVM_AVM1_MICROPHONE_ENHANCED_INIT.ru.md) · [fvm_avm1_microphone_enhanced_adapter](FVM_AVM1_MICROPHONE_ENHANCED_ADAPTER.ru.md) · [fvm_avm1_microphone_enhanced_read](FVM_AVM1_MICROPHONE_ENHANCED_READ.ru.md) · [fvm_avm1_microphone_enhanced_request](FVM_AVM1_MICROPHONE_ENHANCED_REQUEST.ru.md) · [fvm_avm1_microphone_enhanced_take](FVM_AVM1_MICROPHONE_ENHANCED_TAKE.ru.md) · [fvm_avm1_microphone_enhanced_complete](FVM_AVM1_MICROPHONE_ENHANCED_COMPLETE.ru.md) · [fvm_avm1_microphone_enhanced_report_voice](FVM_AVM1_MICROPHONE_ENHANCED_REPORT_VOICE.ru.md).

- Stage3D ATF v2: [EN](AVM2_STAGE3D_ATF_V2.md) / [RU](AVM2_STAGE3D_ATF_V2.ru.md).
- SWF21–24 container / Контейнер: [EN](SWF24_SUBSET.md) / [RU](SWF24_SUBSET.ru.md).
- SWF18–20 container / Контейнер: [EN](SWF20_SUBSET.md) / [RU](SWF20_SUBSET.ru.md).
- Stage3D streamingLevels: [EN](AVM2_STAGE3D_STREAMING.md) / [RU](AVM2_STAGE3D_STREAMING.ru.md).
- RectangleTexture / NPOT: [EN](AVM2_RECTANGLE_TEXTURE.md) / [RU](AVM2_RECTANGLE_TEXTURE.ru.md).
- [fvm_graphics_texture_layout_rectangle](../include/flashvm/graphics_texture.h#L169): [EN](FVM_GRAPHICS_TEXTURE_LAYOUT_RECTANGLE.md) / [RU](FVM_GRAPHICS_TEXTURE_LAYOUT_RECTANGLE.ru.md).
- [fvm_graphics_texture_create_rectangle](../include/flashvm/graphics_texture.h#L171): [EN](FVM_GRAPHICS_TEXTURE_CREATE_RECTANGLE.md) / [RU](FVM_GRAPHICS_TEXTURE_CREATE_RECTANGLE.ru.md).
- [fvm_graphics_texture_is_rectangle](../include/flashvm/graphics_texture.h#L176): [EN](FVM_GRAPHICS_TEXTURE_IS_RECTANGLE.md) / [RU](FVM_GRAPHICS_TEXTURE_IS_RECTANGLE.ru.md).
- Context3DBufferUsage, createVertexBuffer/createIndexBuffer: [EN](AVM2_CONTEXT3D_BUFFER_USAGE.md) / [RU](AVM2_CONTEXT3D_BUFFER_USAGE.ru.md).
- [fvm_graphics_buffer_create_typed_usage](../include/flashvm/graphics_buffer.h#L66): [EN](FVM_GRAPHICS_BUFFER_CREATE_TYPED_USAGE.md) / [RU](FVM_GRAPHICS_BUFFER_CREATE_TYPED_USAGE.ru.md); [fvm_graphics_buffer_usage](../include/flashvm/graphics_buffer.h#L75): [EN](FVM_GRAPHICS_BUFFER_USAGE.md) / [RU](FVM_GRAPHICS_BUFFER_USAGE.ru.md).
- Stage3D.requestContext3DMatchingProfiles, Context3D.profile, Context3DProfile.BASELINE_EXTENDED: [EN](AVM2_STAGE3D_PROFILE_MATCHING.md) / [RU](AVM2_STAGE3D_PROFILE_MATCHING.ru.md).
- Context3DProfile: [EN](AVM2_CONTEXT3D_PROFILE.md) / [RU](AVM2_CONTEXT3D_PROFILE.ru.md).
- Native ByteArray consumers: [EN](AVM2_BYTE_ARRAY_NATIVE_CONSUMERS.md) / [RU](AVM2_BYTE_ARRAY_NATIVE_CONSUMERS.ru.md).
- Shared ByteArray codecs: [EN](AVM2_BYTE_ARRAY_SHARED_CODECS.md) / [RU](AVM2_BYTE_ARRAY_SHARED_CODECS.ru.md).
- ByteArray.shareable: [EN](AVM2_BYTE_ARRAY_SHAREABLE.md) / [RU](AVM2_BYTE_ARRAY_SHAREABLE.ru.md).
- ByteArray CAS: [EN](AVM2_BYTE_ARRAY_ATOMIC.md) / [RU](AVM2_BYTE_ARRAY_ATOMIC.ru.md).
- Mutex / Condition: [EN](AVM2_STANDARD_SYNC.md) / [RU](AVM2_STANDARD_SYNC.ru.md).
- MessageChannel / Каналы сообщений: [EN](AVM2_MESSAGE_CHANNEL.md) / [RU](AVM2_MESSAGE_CHANNEL.ru.md).
- Standard Worker / Стандартный Worker: [EN](AVM2_STANDARD_WORKERS.md) / [RU](AVM2_STANDARD_WORKERS.ru.md).
- ByteArray compression / Сжатие ByteArray: [EN](AVM2_BYTE_ARRAY_COMPRESSION.md) / [RU](AVM2_BYTE_ARRAY_COMPRESSION.ru.md).
- AVM2 API name profiles / Профили имён API: [EN](AVM2_API_PROFILE.md) / [RU](AVM2_API_PROFILE.ru.md).
- Socket output progress / Ход записи Socket: [EN](AVM2_OUTPUT_PROGRESS.md) / [RU](AVM2_OUTPUT_PROGRESS.ru.md); [fvm_avm2_socket_pending](FVM_AVM2_SOCKET_PENDING.ru.md).
- SWF 13 bounded ZWS / Ограниченный ZWS: [EN](SWF13_ZWS.md) / [RU](SWF13_ZWS.ru.md). [Кодировщик линкера](../../linker/swl_encode_zws.ru.md).
- TouchEvent and explicit host contacts / TouchEvent и явные контакты хоста: [EN](AVM2_TOUCH_EVENT.md) / [RU](AVM2_TOUCH_EVENT.ru.md); [shared FIFO / общая FIFO](INPUT_QUEUE.md).
- Multitouch host capabilities and mode / Возможности и режим касаний: [EN](AVM2_MULTITOUCH.md) / [RU](AVM2_MULTITOUCH.ru.md).
  - [fvm_input_set_max_touch_points](FVM_INPUT_SET_MAX_TOUCH_POINTS.ru.md) · [fvm_input_get_max_touch_points](FVM_INPUT_GET_MAX_TOUCH_POINTS.ru.md) · [fvm_input_set_multitouch_mode](FVM_INPUT_SET_MULTITOUCH_MODE.ru.md) · [fvm_input_get_multitouch_mode](FVM_INPUT_GET_MULTITOUCH_MODE.ru.md).
- Gesture events / События жестов: [EN](AVM2_GESTURE_EVENTS.md) / [RU](AVM2_GESTURE_EVENTS.ru.md).
  - [fvm_input_dispatch_gesture_event](FVM_INPUT_DISPATCH_GESTURE_EVENT.ru.md) · [fvm_input_enqueue_gesture_event](FVM_INPUT_ENQUEUE_GESTURE_EVENT.ru.md) · [fvm_input_set_gesture_event_mask](FVM_INPUT_SET_GESTURE_EVENT_MASK.ru.md) · [fvm_input_get_gesture_event_mask](FVM_INPUT_GET_GESTURE_EVENT_MASK.ru.md).

- DisVM → FlashVM · AS3 [EN](DIS_AS3_PLAYBACK.md) / [RU](DIS_AS3_PLAYBACK.ru.md).
- SWF 10 ContentElement, TextElement, GraphicElement / Элементы содержимого FTE: [EN](AVM2_SWF10_CONTENT_ELEMENT.md) / [RU](AVM2_SWF10_CONTENT_ELEMENT.ru.md).
- SWF 10 ElementFormat / Формат текста: [EN](AVM2_SWF10_ELEMENT_FORMAT.md) / [RU](AVM2_SWF10_ELEMENT_FORMAT.ru.md).
- SWF 10 FontMetrics / Метрики шрифта: [EN](AVM2_SWF10_FONT_METRICS.md) / [RU](AVM2_SWF10_FONT_METRICS.ru.md) · [getFontMetrics](AVM2_ELEMENT_FORMAT_GET_FONT_METRICS.ru.md).
- SWF 10 GroupElement / Составное содержимое FTE: [EN](AVM2_SWF10_GROUP_ELEMENT.md) / [RU](AVM2_SWF10_GROUP_ELEMENT.ru.md).
- SWF 10 TextBlock, TabStop, TextJustifier / Настройки абзаца FTE: [EN](AVM2_SWF10_TEXT_BLOCK.md) / [RU](AVM2_SWF10_TEXT_BLOCK.ru.md).
- FTE logical atoms and validity / Атомы FTE и validity: [EN](AVM2_FTE_ATOMS.md) / [RU](AVM2_FTE_ATOMS.ru.md).
- TextBlock navigation / Навигация TextBlock: [EN](AVM2_FTE_BOUNDARY.md) / [RU](AVM2_FTE_BOUNDARY.ru.md).
- Homogeneous FTE group layout / Компоновка однородных групп FTE: [EN](AVM2_FTE_GROUP_LAYOUT.md) / [RU](AVM2_FTE_GROUP_LAYOUT.ru.md).
- FTE mixed faces and sizes / Разные шрифты и размеры FTE: [EN](AVM2_FTE_MIXED_FACES.md) / [RU](AVM2_FTE_MIXED_FACES.ru.md).
- FTE mixed colors and opacity / Разные цвета и прозрачность FTE: [EN](AVM2_FTE_MIXED_PAINT.md) / [RU](AVM2_FTE_MIXED_PAINT.ru.md).
- FTE START tab stops / Позиции табуляции START: [EN](AVM2_FTE_START_TABS.md) / [RU](AVM2_FTE_START_TABS.ru.md).
- Native TextLine scene and chain / Нативные строки TextLine: [EN](AVM2_SWF10_TEXT_LINE.md) / [RU](AVM2_SWF10_TEXT_LINE.ru.md).
- Native FTE first line composition / Нативная компоновка строки: [EN](AVM2_FTE_LINE_LAYOUT.md) / [RU](AVM2_FTE_LINE_LAYOUT.ru.md).
- SWF 10 FontDescription · CFF [EN](AVM2_SWF10_FONT_DESCRIPTION.md) / [RU](AVM2_SWF10_FONT_DESCRIPTION.ru.md).
- SWF 10 flash.text.engine / Параметры FTE: [EN](AVM2_SWF10_TEXT_OPTIONS.md) / [RU](AVM2_SWF10_TEXT_OPTIONS.ru.md).
- SWF 10 DefineFont4 / Встроенные шрифты CFF: [EN](AVM2_SWF10_FONT4.md) / [RU](AVM2_SWF10_FONT4.ru.md).
  - [fvm_swf_font4_open](FVM_SWF_FONT4_OPEN.ru.md) · [Font4Movie](../examples/actionscript/swf10_font4/README.ru.md).
- SWF 10 typed containers and AMF3 / Типизированные контейнеры и AMF3: [EN](AVM2_SWF10_CONTAINERS.md) / [RU](AVM2_SWF10_CONTAINERS.ru.md).
- SWF 10 SampleDataEvent / Аудиособытие SampleDataEvent: [EN](AVM2_SWF10_SAMPLE_DATA_EVENT.md) / [RU](AVM2_SWF10_SAMPLE_DATA_EVENT.ru.md).
- SWF 10 Sound.extract / Извлечение PCM Sound: [EN](AVM2_SWF10_SOUND_EXTRACT.md) / [RU](AVM2_SWF10_SOUND_EXTRACT.ru.md).
  - [Sound.extract](AVM2_SOUND_EXTRACT.ru.md), [fvm_sound_pcm_extract](FVM_SOUND_PCM_EXTRACT.ru.md).
- SWF 10 dynamic Sound / Динамический звук: [EN](AVM2_SWF10_DYNAMIC_SOUND.md) / [RU](AVM2_SWF10_DYNAMIC_SOUND.ru.md).
  - [Sound.play](AVM2_SOUND_PLAY.ru.md), [fvm_sound_sample_data_pcm](FVM_SOUND_SAMPLE_DATA_PCM.ru.md).
- SWF 10 FileReference.load / Локальная загрузка файла: [EN](AVM2_SWF10_FILE_LOAD.md) / [RU](AVM2_SWF10_FILE_LOAD.ru.md).
  - Native Linux GTK / Нативный GTK Linux: [EN](LINUX_FILE_REFERENCE_LOAD.md) / [RU](LINUX_FILE_REFERENCE_LOAD.ru.md).
  - [FileReference.load()](AVM2_FILE_REFERENCE_LOAD.ru.md), [FileReference.data](AVM2_FILE_REFERENCE_DATA.ru.md).
  - [fvm_avm1_set_file_host_ex](FVM_AVM1_SET_FILE_HOST_EX.ru.md), [fvm_avm2_file_load_complete](FVM_AVM2_FILE_LOAD_COMPLETE.ru.md).
- SWF 10 FileReference.save / Запись снимка: [AS3](AVM2_FILE_REFERENCE_SAVE.ru.md), [C API](FVM_AVM2_FILE_SAVE_VIEW.ru.md).
  - [Linux native SAVE / Локальная запись](LINUX_FILE_REFERENCE_SAVE.ru.md).
- SWF 10 spatial geometry / Пространственная геометрия: [EN](AVM2_SWF10_GEOMETRY.md) / [RU](AVM2_SWF10_GEOMETRY.ru.md). [ Справочник методов](AVM2_SWF10_GEOMETRY_REFERENCE.ru.md).
- Spatial transform C API / C API пространственных преобразований: [EN](SCENE3D_MATH.md) / [RU](SCENE3D_MATH.ru.md).
  - [fvm_scene3d_compose](FVM_SCENE3D_COMPOSE.ru.md) — Композиция родительского и локального преобразований.
  - [fvm_scene3d_from_affine](FVM_SCENE3D_FROM_AFFINE.ru.md) — Включение двумерного преобразования.
  - [fvm_scene3d_project](FVM_SCENE3D_PROJECT.ru.md) — Проекция локальной точки в пиксели сцены.
  - [fvm_scene3d_relative](FVM_SCENE3D_RELATIVE.ru.md) — Вычисление относительного пространственного преобразования.
  - [fvm_scene3d_unproject](FVM_SCENE3D_UNPROJECT.ru.md) — Восстановление точки локальной плоскости.
  - [fvm_scene3d_project_centerline_device](FVM_SCENE3D_PROJECT_CENTERLINE_DEVICE.ru.md) — Отсечение и проекция осевой линии.
  - [fvm_scene3d_screen_stroke_outline_device](FVM_SCENE3D_SCREEN_STROKE_OUTLINE_DEVICE.ru.md) — Общее экранное покрытие для рендера и hit test.
- [Пространственные позы живых клипов](SCENE3D_CLIP.ru.md) / [EN](SCENE3D_CLIP.md).
  - [fvm_scene3d_clip_get_pose](FVM_SCENE3D_CLIP_GET_POSE.ru.md) — Чтение независимой копии заданной позы.
  - [fvm_scene3d_clip_relative_pose](FVM_SCENE3D_CLIP_RELATIVE_POSE.ru.md) — Относительная матрица живых клипов.
  - [fvm_scene3d_clip_set_pose](FVM_SCENE3D_CLIP_SET_POSE.ru.md) — Установка и удаление пространственной позы.
  - [fvm_scene3d_clip_set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) — Атомарный переход 2D/3D.
  - [fvm_scene3d_clip_world_pose](FVM_SCENE3D_CLIP_WORLD_POSE.ru.md) — Композиция мировой позы живого дерева.
  - [fvm_scene3d_clip_subtree_projection_state](FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.ru.md) — Проекция поддерева рисования.
- [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.ru.md), [Transform.getRelativeMatrix3D](AVM2_TRANSFORM_GETRELATIVEMATRIX3D.ru.md) — Профиль SWF 10.


[Подключение служб Player 9](FVM_PLAYER9_SET_CALLBACK.ru.md)


- `gc.h`: сборка мусора, режимы, закрепление объектов и диагностика.
- `value.h`: значения примитивов и объектов.
- `value.h`: также свойства, регистрация функций и время жизни объектов.
- `avm1.h`: действия AVM1, обработчики Trace/URL и просмотр активного target.
- [avm1_data.h](../include/flashvm/avm1_data.h) объявляет [получатель GET](FVM_AVM1_SET_DATA_REQUEST.ru.md) и [доставку в потоке-владельце](FVM_AVM1_DATA_UPDATE.ru.md) для XML и LoadVars.
- `stage.h`: получение, задание и сброс RGBA-фона.
- `movieclip.h`: импорт SWF, кадры клипа, матрицы и отрисовка.
- `table.h`: числовые элементы и метатаблицы.
- `channel.h`: передача типизированных сообщений, если модуль включён.

Все публичные заголовки должны компилироваться как C89 и C++98. STL-типы не должны пересекать границу C ABI.

[`fvm_movieclip_swf_document_info`](../include/flashvm/movieclip.h#L42) — [SWF document metadata / метаданные SWF](SWF_DOCUMENT_METADATA.md), `include/flashvm/movieclip.h`.

[`fvm_stage_get_frame_rate`](FVM_STAGE_GET_FRAME_RATE.ru.md) возвращает текущую частоту Stage в кадрах в секунду. [English](FVM_STAGE_GET_FRAME_RATE.md)

[Объекты StageVideo, viewport, NetStream и Camera](AVM2_STAGE_VIDEO.ru.md) ([English](AVM2_STAGE_VIDEO.md)).
[Выборка StageVideo: чтение](FVM_STAGE_VIDEO_GET_SAMPLING.ru.md) · [установка](FVM_STAGE_VIDEO_SET_SAMPLING.ru.md) · [Привязка камеры](FVM_STAGE_VIDEO_ATTACH_CAMERA.ru.md)
[Подавление эха микрофона: запрос](FVM_AVM1_MICROPHONE_ECHO_REQUESTED.ru.md) · [опора PCM](FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.ru.md).
[FFT-режим микрофона](MICROPHONE_SPECTRAL.ru.md) · [установка](FVM_AVM1_MICROPHONE_SET_SPECTRAL_MODE.ru.md) · [чтение](FVM_AVM1_MICROPHONE_GET_SPECTRAL_MODE.ru.md).

[Классы событий StageVideo и уведомления владельца](AVM2_STAGE_VIDEO_EVENTS.ru.md) ([English](AVM2_STAGE_VIDEO_EVENTS.md)).

[Нативные видеоплоскости](STAGE_VIDEO_PLANES.ru.md): общий C API кадров NetStream, viewport и снимков RGBA с revision. [English](STAGE_VIDEO_PLANES.md)


Prepared PCM stream snapshots / Независимые индексированные снимки PCM: [SWF_STREAM_SOUND.md](SWF_STREAM_SOUND.md#prepared-immutable-pcm-index--подготовленный-неизменяемый-индекс-pcm). Six C89 functions copy/index one validated root PCM segment; indexed reads survive source VM destruction without allocation. Preparation is explicitly budgeted; compressed codecs and automatic MovieClip audio clocks remain unsupported.


Windows x64 backend selection, W^X and OS unwind-table ownership / выбор Windows x64 backend, W^X и время жизни unwind: [JIT_WINDOWS_X64.md](JIT_WINDOWS_X64.md). Native Windows acceptance is pending / нативная приёмка Windows ещё не выполнена.


macOS Intel classic JIT memory policy, frame chain and host preparation / память JIT, цепочка кадров и подготовка host: [JIT_MACOS_X64.md](JIT_MACOS_X64.md). Apple Silicon/MAP_JIT and native macOS acceptance remain open / Apple Silicon/MAP_JIT и нативная приёмка остаются открытыми.


[Keyboard snapshot and Key polling / клавиатурный снимок и опрос Key](KEYBOARD.md) ([RU](KEYBOARD.ru.md)): [`fvm_input_set_keyboard`](../include/flashvm/keyboard.h#L73), [`fvm_input_get_keyboard`](../include/flashvm/keyboard.h#L77), [`fvm_input_reset_keyboard`](../include/flashvm/keyboard.h#L81), [`fvm_standard_keyboard_install`](../include/flashvm/keyboard.h#L127).


[Keyboard listeners / слушатели клавиатуры](KEYBOARD_LISTENERS.md) ([RU](KEYBOARD_LISTENERS.ru.md)): [`fvm_input_add_key_listener`](../include/flashvm/keyboard.h#L88), [`fvm_input_remove_key_listener`](../include/flashvm/keyboard.h#L92), [`fvm_input_dispatch_keyboard`](../include/flashvm/keyboard.h#L108).

[Выбор клипа хостом](KEYBOARD_FOCUS.ru.md) ([EN](KEYBOARD_FOCUS.md)): [`fvm_input_set_keyboard_focus`](../include/flashvm/keyboard.h#L97), [`fvm_input_get_keyboard_focus`](../include/flashvm/keyboard.h#L102).

[Selection MovieClip subset / Скриптовый выбор клипа](SELECTION.md) ([RU](SELECTION.ru.md)): [`fvm_standard_selection_install`](../include/flashvm/keyboard.h#L123).


KeyPress v0.628: [`fvm_input_clip_key_code`](../include/flashvm/keyboard.h#L68) проверяет копию transition и переводит
special/printable selectors без allocation/мутации. Отдельный
[`fvm_movieclip_dispatch_key_press`](../include/flashvm/clip_actions.h#L106) рассылает точные retained selectors.
[Контракт](CLIP_KEYPRESS.ru.md) / [EN](CLIP_KEYPRESS.md).
Windowless logical-stage adapter / Адаптер без окна: [EN](OFFSCREEN_PLAYER.md) / [RU](OFFSCREEN_PLAYER.ru.md).
Binary S-record codec / Двоичный codec: [EN](SRECORD.md) / [RU](SRECORD.ru.md).
Accepted resource/filesystem design / Принятый план ФС ресурсов: [EN](RESOURCE_NAMESPACE.md) / [RU](RESOURCE_NAMESPACE.ru.md).
Resource dispatcher / Диспетчер: [EN](RESOURCE_DISPATCH.md) / [RU](RESOURCE_DISPATCH.ru.md).

[Индексированное эталонное рисование](GRAPHICS_DRAW.ru.md).
[Эталонное D24S8](GRAPHICS_DEPTH.ru.md) · [Эталонный stencil](GRAPHICS_STENCIL.ru.md) · [AS3 stencil](AVM2_CONTEXT3D_STENCIL.ru.md).

[Состояния конвейера AS3](AVM2_CONTEXT3D_PIPELINE.ru.md). · [fvm_graphics_device_set_blend_factors](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.ru.md).

- [fvm_graphics_texture_layout_extended](FVM_GRAPHICS_TEXTURE_LAYOUT_EXTENDED.md) / [RU](FVM_GRAPHICS_TEXTURE_LAYOUT_EXTENDED.ru.md).
- [fvm_graphics_texture_create_extended](FVM_GRAPHICS_TEXTURE_CREATE_EXTENDED.md) / [RU](FVM_GRAPHICS_TEXTURE_CREATE_EXTENDED.ru.md).
- [fvm_stage3d_configure_extended_reference](FVM_STAGE3D_CONFIGURE_EXTENDED_REFERENCE.md) / [RU](FVM_STAGE3D_CONFIGURE_EXTENDED_REFERENCE.ru.md).
- [fvm_stage3d_configure_standard_reference](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.md) / [RU](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.ru.md).

- [fvm_graphics_program_upload_options](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.md) / [RU](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.ru.md).

- [fvm_graphics_program_set_sampler_state](FVM_GRAPHICS_PROGRAM_SET_SAMPLER_STATE.md) / [RU](FVM_GRAPHICS_PROGRAM_SET_SAMPLER_STATE.ru.md).
- [fvm_graphics_program_get_sampler_state](FVM_GRAPHICS_PROGRAM_GET_SAMPLER_STATE.md) / [RU](FVM_GRAPHICS_PROGRAM_GET_SAMPLER_STATE.ru.md).

[fvm_host_stage_transform](FVM_HOST_STAGE_TRANSFORM.ru.md) · [Stage](SWF26_SUBSET.ru.md#zoom).

[fvm_stage_set_display_scale](FVM_STAGE_SET_DISPLAY_SCALE.ru.md) · [Stage3D HiDPI / zoom](SWF29_SUBSET.ru.md#scale).

Поворот StageVideo — [fvm_stage_video_set_rotation](FVM_STAGE_VIDEO_SET_ROTATION.ru.md) · [fvm_stage_video_get_rotation](FVM_STAGE_VIDEO_GET_ROTATION.ru.md).

[fvm_stage3d_memory](FVM_STAGE3D_MEMORY.ru.md)

[fvm_graphics_device_memory](FVM_GRAPHICS_DEVICE_MEMORY.ru.md)

Политика локального AVM2 — [fvm_context_set_avm2_local_sandbox](FVM_CONTEXT_SET_AVM2_LOCAL_SANDBOX.ru.md).

Метаданные исходного MP4 — [fvm_avm2_net_stream_set_mp4_metadata](FVM_AVM2_NET_STREAM_SET_MP4_METADATA.ru.md).

Ограничение выдачи по URL фильма — [fvm_avm2_set_camera_source_for_movie](AVM2_CAPTURE_GRANTS.ru.md) · [fvm_avm2_set_microphone_source_for_movie](AVM2_CAPTURE_GRANTS.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_enhanced_adapter` | function | [include/flashvm/avm1_microphone.h:140](../include/flashvm/avm1_microphone.h#L140) |
| `fvm_avm1_microphone_enhanced_complete` | function | [include/flashvm/avm1_microphone.h:180](../include/flashvm/avm1_microphone.h#L180) |
| `fvm_avm1_microphone_enhanced_init` | function | [include/flashvm/avm1_microphone.h:128](../include/flashvm/avm1_microphone.h#L128) |
| `fvm_avm1_microphone_enhanced_read` | function | [include/flashvm/avm1_microphone.h:150](../include/flashvm/avm1_microphone.h#L150) |
| `fvm_avm1_microphone_enhanced_report_voice` | function | [include/flashvm/avm1_microphone.h:187](../include/flashvm/avm1_microphone.h#L187) |
| `fvm_avm1_microphone_enhanced_request` | function | [include/flashvm/avm1_microphone.h:160](../include/flashvm/avm1_microphone.h#L160) |
| `fvm_avm1_microphone_enhanced_take` | function | [include/flashvm/avm1_microphone.h:170](../include/flashvm/avm1_microphone.h#L170) |
| `fvm_avm1_set_file_host_ex` | function | [include/flashvm/avm1_file_reference.h:107](../include/flashvm/avm1_file_reference.h#L107) |
| `fvm_avm2_file_load_complete` | function | [include/flashvm/avm1_file_reference.h:136](../include/flashvm/avm1_file_reference.h#L136) |
| `fvm_avm2_net_stream_set_mp4_metadata` | function | [include/flashvm/avm2_net_stream.h:44](../include/flashvm/avm2_net_stream.h#L44) |
| `fvm_avm2_set_camera_source_for_movie` | function | [include/flashvm/avm1_camera.h:50](../include/flashvm/avm1_camera.h#L50) |
| `fvm_avm2_set_microphone_source_for_movie` | function | [include/flashvm/avm1_microphone.h:43](../include/flashvm/avm1_microphone.h#L43) |
| `fvm_avm2_socket_pending` | function | [include/flashvm/avm2_socket.h:27](../include/flashvm/avm2_socket.h#L27) |
| `fvm_bitmap_set_model_glb` | function | [include/flashvm/model_preview.h:36](../include/flashvm/model_preview.h#L36) |
| `fvm_context_set_avm2_local_sandbox` | function | [include/flashvm/avm2_api_profile.h:71](../include/flashvm/avm2_api_profile.h#L71) |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_context_dispatch_status` | function | [include/flashvm/fre.h:219](../include/flashvm/fre.h#L219) |
| `fvm_fre_context_dispatcher` | function | [include/flashvm/fre.h:228](../include/flashvm/fre.h#L228) |
| `fvm_fre_context_dispose` | function | [include/flashvm/fre.h:121](../include/flashvm/fre.h#L121) |
| `fvm_fre_context_function` | function | [include/flashvm/fre.h:111](../include/flashvm/fre.h#L111) |
| `fvm_fre_context_object` | function | [include/flashvm/fre.h:237](../include/flashvm/fre.h#L237) |
| `fvm_fre_context_poll_status` | function | [include/flashvm/fre.h:210](../include/flashvm/fre.h#L210) |
| `fvm_fre_extension_close` | function | [include/flashvm/fre.h:128](../include/flashvm/fre.h#L128) |
| `fvm_fre_extension_open` | function | [include/flashvm/fre.h:63](../include/flashvm/fre.h#L63) |
| `fvm_fre_extension_open_ane` | function | [include/flashvm/fre.h:93](../include/flashvm/fre.h#L93) |
| `fvm_fre_extension_publish` | function | [include/flashvm/fre.h:161](../include/flashvm/fre.h#L161) |
| `fvm_graphics_buffer_create_typed_usage` | function | [include/flashvm/graphics_buffer.h:66](../include/flashvm/graphics_buffer.h#L66) |
| `fvm_graphics_buffer_usage` | function | [include/flashvm/graphics_buffer.h:75](../include/flashvm/graphics_buffer.h#L75) |
| `fvm_graphics_device_draw_triangles_mrt2` | function | [include/flashvm/graphics_render_mrt.h:65](../include/flashvm/graphics_render_mrt.h#L65) |
| `fvm_graphics_device_memory` | function | [include/flashvm/graphics_device.h:148](../include/flashvm/graphics_device.h#L148) |
| `fvm_graphics_device_set_blend_factors` | function | [include/flashvm/graphics_device.h:412](../include/flashvm/graphics_device.h#L412) |
| `fvm_graphics_program_get_sampler_state` | function | [include/flashvm/graphics_program.h:110](../include/flashvm/graphics_program.h#L110) |
| `fvm_graphics_program_get_sampler_state2` | function | [include/flashvm/graphics_program2.h:149](../include/flashvm/graphics_program2.h#L149) |
| `fvm_graphics_program_run2` | function | [include/flashvm/graphics_program2.h:47](../include/flashvm/graphics_program2.h#L47) |
| `fvm_graphics_program_run_bound2` | function | [include/flashvm/graphics_program2.h:92](../include/flashvm/graphics_program2.h#L92) |
| `fvm_graphics_program_run_bound_fragment2` | function | [include/flashvm/graphics_program2.h:84](../include/flashvm/graphics_program2.h#L84) |
| `fvm_graphics_program_run_bound_vertex2` | function | [include/flashvm/graphics_program2.h:103](../include/flashvm/graphics_program2.h#L103) |
| `fvm_graphics_program_run_fragment2` | function | [include/flashvm/graphics_program2.h:75](../include/flashvm/graphics_program2.h#L75) |
| `fvm_graphics_program_sampler2` | function | [include/flashvm/graphics_program2.h:124](../include/flashvm/graphics_program2.h#L124) |
| `fvm_graphics_program_sampler_encoding2` | function | [include/flashvm/graphics_program2.h:131](../include/flashvm/graphics_program2.h#L131) |
| `fvm_graphics_program_set_sampler_state` | function | [include/flashvm/graphics_program.h:108](../include/flashvm/graphics_program.h#L108) |
| `fvm_graphics_program_set_sampler_state2` | function | [include/flashvm/graphics_program2.h:141](../include/flashvm/graphics_program2.h#L141) |
| `fvm_graphics_program_upload_options` | function | [include/flashvm/graphics_program.h:96](../include/flashvm/graphics_program.h#L96) |
| `fvm_graphics_texture_bind2` | function | [include/flashvm/graphics_program2.h:110](../include/flashvm/graphics_program2.h#L110) |
| `fvm_graphics_texture_create_extended` | function | [include/flashvm/graphics_texture.h:96](../include/flashvm/graphics_texture.h#L96) |
| `fvm_graphics_texture_create_rectangle` | function | [include/flashvm/graphics_texture.h:171](../include/flashvm/graphics_texture.h#L171) |
| `fvm_graphics_texture_get_bound2` | function | [include/flashvm/graphics_program2.h:116](../include/flashvm/graphics_program2.h#L116) |
| `fvm_graphics_texture_is_rectangle` | function | [include/flashvm/graphics_texture.h:176](../include/flashvm/graphics_texture.h#L176) |
| `fvm_graphics_texture_layout_extended` | function | [include/flashvm/graphics_texture.h:88](../include/flashvm/graphics_texture.h#L88) |
| `fvm_graphics_texture_layout_half` | function | [include/flashvm/graphics_texture_half.h:21](../include/flashvm/graphics_texture_half.h#L21) |
| `fvm_graphics_texture_layout_rectangle` | function | [include/flashvm/graphics_texture.h:169](../include/flashvm/graphics_texture.h#L169) |
| `fvm_graphics_texture_read_half` | function | [include/flashvm/graphics_texture_half.h:48](../include/flashvm/graphics_texture_half.h#L48) |
| `fvm_graphics_texture_upload_half` | function | [include/flashvm/graphics_texture_half.h:37](../include/flashvm/graphics_texture_half.h#L37) |
| `fvm_host_stage_transform` | function | [include/flashvm/host.h:38](../include/flashvm/host.h#L38) |
| `fvm_input_add_key_listener` | function | [include/flashvm/keyboard.h:88](../include/flashvm/keyboard.h#L88) |
| `fvm_input_clip_key_code` | function | [include/flashvm/keyboard.h:68](../include/flashvm/keyboard.h#L68) |
| `fvm_input_dispatch_gesture_event` | function | [include/flashvm/gesture_event.h:62](../include/flashvm/gesture_event.h#L62) |
| `fvm_input_dispatch_keyboard` | function | [include/flashvm/keyboard.h:108](../include/flashvm/keyboard.h#L108) |
| `fvm_input_enqueue_gesture_event` | function | [include/flashvm/input_queue.h:63](../include/flashvm/input_queue.h#L63) |
| `fvm_input_get_gesture_event_mask` | function | [include/flashvm/gesture_event.h:71](../include/flashvm/gesture_event.h#L71) |
| `fvm_input_get_keyboard` | function | [include/flashvm/keyboard.h:77](../include/flashvm/keyboard.h#L77) |
| `fvm_input_get_keyboard_focus` | function | [include/flashvm/keyboard.h:102](../include/flashvm/keyboard.h#L102) |
| `fvm_input_get_max_touch_points` | function | [include/flashvm/touch.h:69](../include/flashvm/touch.h#L69) |
| `fvm_input_get_multitouch_mode` | function | [include/flashvm/touch.h:78](../include/flashvm/touch.h#L78) |
| `fvm_input_remove_key_listener` | function | [include/flashvm/keyboard.h:92](../include/flashvm/keyboard.h#L92) |
| `fvm_input_reset_keyboard` | function | [include/flashvm/keyboard.h:81](../include/flashvm/keyboard.h#L81) |
| `fvm_input_set_gesture_event_mask` | function | [include/flashvm/gesture_event.h:70](../include/flashvm/gesture_event.h#L70) |
| `fvm_input_set_keyboard` | function | [include/flashvm/keyboard.h:73](../include/flashvm/keyboard.h#L73) |
| `fvm_input_set_keyboard_focus` | function | [include/flashvm/keyboard.h:97](../include/flashvm/keyboard.h#L97) |
| `fvm_input_set_max_touch_points` | function | [include/flashvm/touch.h:68](../include/flashvm/touch.h#L68) |
| `fvm_input_set_multitouch_mode` | function | [include/flashvm/touch.h:77](../include/flashvm/touch.h#L77) |
| `fvm_movieclip_dispatch_key_press` | function | [include/flashvm/clip_actions.h:106](../include/flashvm/clip_actions.h#L106) |
| `fvm_movieclip_swf_document_info` | function | [include/flashvm/movieclip.h:42](../include/flashvm/movieclip.h#L42) |
| `fvm_native_lease_create` | function | [include/flashvm/native_lease.h:38](../include/flashvm/native_lease.h#L38) |
| `fvm_native_module_function` | function | [include/flashvm/native_module.h:175](../include/flashvm/native_module.h#L175) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `fvm_runtime_acceleration` | function | [include/flashvm/acceleration.h:26](../include/flashvm/acceleration.h#L26) |
| `fvm_runtime_compute_info` | function | [include/flashvm/compute_provider.h:82](../include/flashvm/compute_provider.h#L82) |
| `fvm_runtime_copy_backend` | function | [include/flashvm/acceleration.h:33](../include/flashvm/acceleration.h#L33) |
| `fvm_runtime_copy_bytes` | function | [include/flashvm/acceleration.h:44](../include/flashvm/acceleration.h#L44) |
| `fvm_runtime_create_with_compute` | function | [include/flashvm/compute_provider.h:72](../include/flashvm/compute_provider.h#L72) |
| `fvm_scene3d_clip_get_pose` | function | [include/flashvm/scene3d.h:134](../include/flashvm/scene3d.h#L134) |
| `fvm_scene3d_clip_relative_pose` | function | [include/flashvm/scene3d.h:362](../include/flashvm/scene3d.h#L362) |
| `fvm_scene3d_clip_set_pose` | function | [include/flashvm/scene3d.h:126](../include/flashvm/scene3d.h#L126) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_subtree_projection_state` | function | [include/flashvm/scene3d.h:640](../include/flashvm/scene3d.h#L640) |
| `fvm_scene3d_clip_world_pose` | function | [include/flashvm/scene3d.h:148](../include/flashvm/scene3d.h#L148) |
| `fvm_scene3d_compose` | function | [include/flashvm/scene3d.h:77](../include/flashvm/scene3d.h#L77) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:70](../include/flashvm/scene3d.h#L70) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_project_centerline_device` | function | [include/flashvm/scene3d.h:601](../include/flashvm/scene3d.h#L601) |
| `fvm_scene3d_relative` | function | [include/flashvm/scene3d.h:87](../include/flashvm/scene3d.h#L87) |
| `fvm_scene3d_screen_stroke_outline_device` | function | [include/flashvm/scene3d.h:620](../include/flashvm/scene3d.h#L620) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `fvm_sound_pcm_extract` | function | [include/flashvm/sound_pcm_extract.h:40](../include/flashvm/sound_pcm_extract.h#L40) |
| `fvm_sound_sample_data_pcm` | function | [include/flashvm/sound_sample_data.h:39](../include/flashvm/sound_sample_data.h#L39) |
| `fvm_stage3d_configure_extended_reference` | function | [include/flashvm/stage3d.h:88](../include/flashvm/stage3d.h#L88) |
| `fvm_stage3d_configure_standard_reference` | function | [include/flashvm/stage3d.h:97](../include/flashvm/stage3d.h#L97) |
| `fvm_stage3d_memory` | function | [include/flashvm/stage3d.h:27](../include/flashvm/stage3d.h#L27) |
| `fvm_stage3d_mesh_renderer_info` | function | [include/flashvm/stage3d_renderer.h:72](../include/flashvm/stage3d_renderer.h#L72) |
| `fvm_stage3d_renderer_info` | function | [include/flashvm/stage3d_renderer.h:47](../include/flashvm/stage3d_renderer.h#L47) |
| `fvm_stage3d_set_renderer` | function | [include/flashvm/stage3d_renderer.h:40](../include/flashvm/stage3d_renderer.h#L40) |
| `fvm_stage_get_frame_rate` | function | [include/flashvm/stage.h:61](../include/flashvm/stage.h#L61) |
| `fvm_stage_set_display_scale` | function | [include/flashvm/stage.h:54](../include/flashvm/stage.h#L54) |
| `fvm_stage_video_get_rotation` | function | [include/flashvm/stage_video.h:120](../include/flashvm/stage_video.h#L120) |
| `fvm_stage_video_set_rotation` | function | [include/flashvm/stage_video.h:113](../include/flashvm/stage_video.h#L113) |
| `fvm_standard_keyboard_install` | function | [include/flashvm/keyboard.h:127](../include/flashvm/keyboard.h#L127) |
| `fvm_standard_selection_install` | function | [include/flashvm/keyboard.h:123](../include/flashvm/keyboard.h#L123) |
| `fvm_styxrpc_module_lease` | function | [include/flashvm/styxrpc_module.h:90](../include/flashvm/styxrpc_module.h#L90) |
| `fvm_styxrpc_module_unload` | function | [include/flashvm/styxrpc_module.h:100](../include/flashvm/styxrpc_module.h#L100) |
| `fvm_swf_font4_open` | function | [include/flashvm/swf_font4.h:34](../include/flashvm/swf_font4.h#L34) |
<!-- source-links:end -->
