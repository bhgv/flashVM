/* Copyright (c) 2026 bhgv
 * [GC:] EN: Private field declarations of FVM_Context; included only in runtime.hpp.
 * RU: Закрытые поля FVM_Context; включаются только в runtime.hpp.
 */
    fvm_avm2::StandardWorkers *standard_workers; /* Owner-local WorkerDomain binding. */
    FVM_SamplerState *avm2_sampler; /* Optional owner-local bounded diagnostics session. */
    FVM_SamplerFrame *avm2_sample_frame; /* Borrowed frame chain during AVM2 execution. */
    uint64_t avm2_sample_identity; /* Never reused while this context exists. */
    FVM_Player9Callback player9_callback; /* Explicit native Player 9 capability. */
    void *player9_userdata; /* Borrowed host data until capability replacement or teardown. */
    unsigned long player9_revision; /* Invalidate pending print jobs after capability changes. */
    bool player9_callback_active; /* Suppress nested host calls while a callback is active. */
    bool player9_input_gesture; /* Dynamic authorization from a physical keyboard or pointer action. */
    bool player9_system_paused; /* Owner admits socket events while script scheduling is paused. */
    int player9_text_adf; /* TextRenderer ADF level, zero selects the default. */
    unsigned int player9_text_mode; /* TextRenderer context-wide display mode index. */
    unsigned int player9_text_antialias; /* TextRenderer context-wide antialias mode index. */
    FVM_XmlSettings xml_settings; /* Static XML options owned by this AVM2 context. */
    bool avm2_use_code_page; /* Player 9 System string-encoding preference. */
    bool avm2_trace_active; /* Prevent recursive calls from the owner Trace listener. */
    unsigned int avm2_trace_level; /* Selected listener method tracing level. */
    FVM_CrashState crash;                  /* Copied postmortem reports and stack-owned diagnostic links. */
    struct FVM_FsMount *filesystems;       /* Owner-local mounts with no managed GC edges. */
    FVM_ExecutionModeState execution_mode; /* Context-owned native cache, policy and diagnostic counters. */
    FVM_Object *calling_constructor;       /* [GC:] Constructor identity of the current call mode. */
    FVM_Object *calling_function;          /* [GC:] Function whose selected method owner is recorded. */
    FVM_Object *calling_owner;             /* [GC:] Prototype or object that supplied the current method. */
    bool calling_this_undefined;           /* Actual this is Undefined for the current anonymous invocation. */
    unsigned int calling_super_depth;      /* Explicit superclass depth, or the call-scope inference sentinel. */
    FVM_Object *calling_setter_owner;      /* [GC:] Accessor lookup owner retained by the active setter scope. */
    const fvm_detail::string *calling_setter_name; /* Borrowed immutable key owned by the active setter scope. */
    bool exception_pending /* Whether an ActionScript exception is awaiting handling. */,
        /* [GC:] Работаем с очередью объектов для итеративного обхода графа. */
        fault_pending;         /* Whether structured resource fault information is pending. */
    FVM_Value exception_value; /* [GC:] Pending ActionScript thrown value. */
    FVM_ExceptionInfo fault;   /* [GC:] Structured pending resource fault information. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::string resource_recv_path; /* [GC:] File origin retained while restoring received resources. */
    FVM_ResourceBroker *broker;               /* [GC:] Broker serving distributed shared resources. */
    unsigned long identity;                   /* [GC:] Stable identity of this shared resource. */
    unsigned long debug_line /* [GC:] Current debugger source line. */,
        debug_offset;                         /* [GC:] Current debugger bytecode offset. */
    fvm_detail::string debug_source /* [GC:] Current debugger source name. */,
        debug_function;                       /* [GC:] Current debugger function name. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::vector<FVM_SourceLocation>
        debug_locations;                 /* [GC:] Bytecode-to-source mappings registered by the host. */
    void *transfer_resources;            /* [GC:] Resource identity registry used by graph transfer. */
    FVM_StyxRpcMovies *styxrpc_movies;    /* Borrowed paired state through context teardown. */
    FVM_StyxLocalChannels *local_channels; /* Shared private Styx service of this movie and workers. */
    void (*release_local_channels)(FVM_StyxLocalChannels *); /* Root-owned teardown, after workers join. */
    FVM_NativeFunction channel_constructor; /* Constructor for the admitted UniBus service. */
    FVM_AsyncWorkerSetup async_setup;    /* Borrowed native capabilities for future script tasks. */
    FVM_AsyncShaderJob *shader_jobs;      /* EN: Queue head; RU: начало очереди. */
    FVM_AsyncShaderJob *shader_jobs_tail; /* EN: Queue tail; RU: конец очереди. */
    bool shader_jobs_polling;            /* EN: Active owner poll; RU: активный опрос. */
    FVM_AsyncTask *async_tasks;           /* Script tasks and released workers awaiting reaping. */
    FVM_AsyncCapture *async_capture;      /* Publication state of this context's worker call. */
    FVM_Object *async_capture_scope;      /* Pinned private scope of that worker call. */
    struct FVM_AsyncObserver *async_observers; /* Owner-local subscriptions. */
    bool async_exchanging;               /* Suppress exchange from reentrant callbacks. */
    bool async_event_pending;            /* At least one accepted publication was queued. */
    unsigned long async_publications;    /* Accepted changes on this owner, including unwatched bindings. */
    unsigned long async_task_id;          /* Last assigned owner-local writer identity. */
    FVM_Worker *worker;                  /* [GC:] Worker executing this context, when present. */
    FVM_Object *array_builtin_prototype; /* [GC:] Original Array prototype retained for native result builders. */
    FVM_Object
        *object_builtin_prototype; /* [GC:] Original Object prototype retained for script constructor prototypes. */
    bool standard_library;         /* [GC:] Whether core standard objects have been installed. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    unsigned int avm1_execution_depth; /* [GC:] avm  execution depth: stored state of the enclosing type. */
    FVM_Value avm1_global_registers[FVM_EXEC_GLOBAL_REGISTER_COUNT]; /* [GC:] Persistent context-local value roots. */
    unsigned long avm1_steps; /* [GC:] avm  steps: stored state of the enclosing type. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_Object *>
        function_objects;                            /* [GC:] Registered script Function instances. */
    fvm_detail::map<unsigned long, FVM_Object *> native_leases; /* [GC:] Revocable callback roots / Отзываемые вызовы. */
    FVM_GCReferencePages native_lease_refs; /* [GC:] Published lease anchors / Опубликованные ссылки привязок. */
    FVM_GCReferencePages native_function_refs;    /* [GC:] Global callback captures. */
    FVM_GCReferencePages native_constructor_refs; /* [GC:] Native constructor captures. */
    FVM_GCReferencePages native_stack_refs;       /* [GC:] Native stack callback captures. */
    FVM_GCReferencePages native_wrapper_refs;     /* [GC:] Retained global Function wrappers. */
    struct FVM_NativeModule *native_modules; /* Intrusive host handle list / Список handle хоста. */
    bool native_module_busy; /* Host module operation prevents teardown / Операция модуля блокирует завершение. */
    fvm_detail::vector<FVM_Object *> lexical_scopes; /* [GC:] Captured lexical scope chain. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::vector<FVM_Object *> watch_running; /* [GC:] Watch callbacks currently executing; prevents recursion. */
    bool standard_text_library;                     /* [GC:] Whether standard text objects have been installed. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_FontSource *> fonts; /* [GC:] Font sources registered by name. */
    fvm_detail::string default_font;                             /* [GC:] Default registered font name. */
    double timer_origin_ms;      /* Monotonic sample establishing this context's timer origin. */
    double timer_elapsed_ms;     /* Last unwrapped elapsed sample, retaining monotonicity on rollback. */
    fvm_detail::map<unsigned long, FVM_ScheduledCall *>
        scheduled_calls;         /* [GC:] Strong pending timer records, ordered by registration. */
    unsigned long last_timer_id; /* Last published ID; zero precedes the first registration. */
    bool timers_dispatching;     /* Prevent recursive polling and destruction during callbacks. */
    FVM_NetStreamState *net_streams; /* [GC:] Weak list of owner-local FLV decoder states. */
    struct FVM_RemotingBatch *remoting_head; /* [GC:] First queued AMF0 batch, independently pinned. */
    FVM_RemotingBatch *remoting_tail; /* [GC:] Last queued AMF0 batch, or null with an empty queue. */
    unsigned int remoting_count;      /* Count of owner-queued AMF0 batches. */
    FVM_XmlSocketConnection *xml_sockets; /* [GC:] Owned TCP attempts with independent instance pins. */
    FVM_XmlSocketPolicyRegistration *xml_socket_registrations; /* Native registrations owned by this context. */
    FVM_LocalConnectionState *local_connections; /* [GC:] Owner routes and sender pins. */
    bool local_connection_ipc; /* Opt in to same-user process routes on this owner. */
    FVM_AVM1XMLSocketPolicy xml_socket_policy; /* Borrowed host authorization for future connects. */
    void *xml_socket_policy_data;             /* Borrowed through replacement or teardown. */
    bool avm1_connections_dispatching;        /* Suppress nested connection event delivery. */
    bool timer_clock_valid;      /* Whether a valid timer origin has been captured. */
    unsigned long random_state;  /* [GC:] State of the context-local pseudo-random generator. */
    FVM_Runtime *runtime;        /* [GC:] Runtime owning this context. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_StackEntry> stack_functions; /* [GC:] Registered stack API functions. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::vector<class FVM_GCValueBuffer *>
        /* [GC:] Регистрируем временный стек значений среди корней контекста. */
        gc_stacks;                                      /* Temporary value stacks exposed to the collector. */
    FVM_Object *global;                                 /* [GC:] Global ActionScript object of this context. */
    FVM_GCHeapPages object_pages;                       /* [GC:] Immutable heap handles and identities. */
    fvm_detail::vector<FVM_Object *> objects;           /* [GC:] Managed objects owned by the context. */
    fvm_detail::map<size_t, size_t> string_allocations; /* [GC:] Buffer address to descriptor index. */
    FVM_GCStringPages string_pages;                     /* [GC:] Immutable range metadata for the tracing worker. */
    fvm_detail::vector<FVM_ContextString> strings;      /* [GC:] Owned strings with exact payload lengths. */
    FVM_LiteralStrings literal_strings;                 /* [GC:] Weak cache of AVM1 operands. */
    FVM_StringReadCache string_reads;                    /* [GC:] Weak identities of decoded string views. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_NativeEntry> functions; /* [GC:] Registered native global functions. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_NativeEntry> constructors; /* [GC:] Registered native constructors. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_NativeFunction>
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        serialization_callbacks;                 /* serialization callbacks: stored callback used by the enclosing
                                   API. */
    fvm_detail::vector<unsigned char> swf_bytes; /* [GC:] Stored bytes of the loaded SWF. */
    FVM_Object *avm2_pending;                    /* [GC:] Canonical AVM2 domain until the root is imported. */
    FVM_Object *avm2_font_registry;              /* [GC:] Explicitly registered outlines for this owner. */
    size_t avm2_domains;                         /* Live native domains in this heap. */
    FVM_AVM2LocalSandbox avm2_local_sandbox;     /* Host selection / Выбор хоста. */
    FVM_AVM2ApiProfile avm2_api_profile;          /* EN: Requested selection. RU: Запрошенный профиль. */
    fvm_avm2::FramePhases *avm2_frame_phases;      /* Borrowed owner-thread tick coordinator, or null. */
    fvm_avm2::FrameSubscription *avm2_frame_subscriptions; /* Owner-thread list of frame subscriptions. */
    const fvm_avm2::ServiceEventFrame *avm2_service_frame;  /* Active legacy service call, or null. */
    unsigned long avm2_display_sequence;         /* Owner-local anonymous AS3 display names. */
    FVM_Object *avm2_calling_movie;              /* [GC:] Domain rooted by the current ABC activation. */
    bool avm2_running;                           /* One of this context's AVM2 movies is executing. */
    bool avm2_loading;                           /* Owner is applying a deferred Loader batch. */
    fvm_detail::vector<FVM_Object *> avm2_loads;    /* [GC:] Pending managed Loader operations in call order. */
    bool swf_is_avm2;                            /* Language of the canonical SWF bytes. */
    FVM_SWFInfo swf_info;                        /* Parsed movie metadata, or the copied language version on a worker. */
    bool swf_loaded;                             /* SWF language profile is active. Only swf_bytes stores a movie. */
    size_t swf_source_size;                      /* Original byte count, including compressed input. */
    FVM_Object *swf_root;                        /* [GC:] Cached root of the current context movie. */
    unsigned long debug_watch_sequence;          /* Non-recycled Watch identities in this context. */
    unsigned long debug_clip_sequence;           /* Non-recycled MovieClip identities on this context. */
    FVM_Object *swf_levels;                      /* [GC:] Retains the additional numbered stage roots. */
    double swf_rate_override;                    /* Stage's frames per second, or zero to use the file rate. */
    double swf_frame_fraction;                   /* Fractional frame credit after the last clock advance. */
    bool swf_advancing;                          /* Prevents nested clock advances and reloads from frame callbacks. */
    FVM_SWFLibraryReader swf_library_reader;       /* Borrowed host policy for resolving ImportAssets. */
    void *swf_library_userdata;                  /* Borrowed until reader replacement or destruction. */
    FVM_SWFLibraryOpenStream swf_stream_reader;    /* Optional owner-thread Loader.load opener. */
    void *swf_stream_userdata;                    /* Borrowed for subsequent streamed opens. */
    size_t swf_stream_bytes;                      /* Encoded byte buffers held by queued Loader jobs. */
    fvm_detail::string swf_library_base;          /* Owned default importer location. */
    bool swf_importing;                           /* Guards canonical movie storage against reader reentry. */
    const struct FVM_SWFSoundSource *swf_sound_source; /* Borrowed only during owner sound operations. */
    FVM_MovieClipSoundCallback movieclip_sound_callback; /* Borrowed host callback; never a serialized graph edge. */
    void *movieclip_sound_userdata;   /* Borrowed until callback replacement or context destruction. */
    bool movieclip_sound_busy;        /* Reject recursive delivery/source replacement during a
                                      notification. */
    FVM_SoundAnalysisCallback sound_analysis; /* Owner-only provider for audio samples and access. */
    void *sound_analysis_userdata; /* Borrowed until the output provider is detached. */
    FVM_ScriptSoundCallback script_sound_callback; /* Borrowed owner-thread linked-audio provider. */
    bool script_sound_progressive; /* The provider can append PCM without retiring the current voice. */
    double script_sound_master[5]; /* Overall volume followed by LL, LR, RL and RR coefficients. */
    void *script_sound_userdata;                  /* Borrowed until provider replacement or teardown. */
    unsigned long script_sound_sequence;          /* Monotonic Sound instance and playback identities. */
    size_t external_sound_bytes;      /* Owner-local retained decoded Sound.loadSound source budget. */
    struct FVM_ScriptSoundPending *script_sound_pending; /* [GC:] Owner-local pinned pending receivers. */
    bool script_sound_dispatching;                 /* Exclude nested completion delivery. */
    fvm_detail::vector<FVM_AudioStopBinding *>
        audio_stop_bindings;          /* Context-owned, always-called native stop controls. */
    fvm_detail::vector<FVM_AudioChannel *>
        audio_channels;               /* Context-owned registrations; callbacks borrow host userdata. */
    bool audio_busy;                  /* Reject nested channel mutation while a host output callback runs. */
    unsigned long redraw_outline_rgb; /* RGB of the diagnostic presentation border. */
    bool redraw_outline;             /* Whether to outline the whole presented viewport. */
    FVM_StageVideoHost stage_video;   /* [GC:] Native planes and stream roots / Видеоплоскости. */
    bool stage_update_pending;        /* Coalesced host presentation request; never a GC edge. */
    bool stage_update_allowed;        /* Dynamic eligibility of supported input/interval callback chains. */
    FVM_StageQuality stage_quality;   /* Context-wide vector rendering policy, default HIGH. */
    FVM_StageScaleMode stage_scale_mode; /* AVM1 Stage scale preference, default showAll. */
    unsigned int stage_align;            /* Index of the canonical AVM1 alignment, zero centers. */
    unsigned int stage_view_width;       /* Last published host viewport width, zero until set. */
    unsigned int stage_view_height;      /* Last published host viewport height, zero until set. */
    bool stage_show_menu;                /* Preference for classic context menu items. */
    bool stage_dispatching_resize;       /* Guard against recursive viewport publication. */
    bool stage_quality_best;          /* Remember BEST across LOW transitions from ToggleQuality. */
    bool avm1_stage_focus_rect;       /* Script-visible context focus outline policy, default true. */
    long avm1_sound_buffer_seconds;   /* Script-visible signed legacy buffer setting in seconds. */
    bool stage_background_set;        /* Whether a host or encountered SWF control selected a color. */
    FVM_RasterColor stage_background; /* Straight-alpha RGBA stage color, containing no managed edges. */
    bool avm1_target_active;          /* Whether an AVM1 activation has published display target state. */
    FVM_Object *avm1_base_clip;       /* [GC:] Base clip of the active AVM1 activation. */
    FVM_Object *avm1_target_clip;     /* [GC:] Selected display target; null represents invalid target. */
    FVM_NativeEntry avm1_url;         /* [GC:] Host URL request sink retaining its optional capture. */
    FVM_NativeEntry avm1_trace;       /* [GC:] Host ActionTrace sink retaining its optional capture. */
    FVM_AVM1DataHost avm1_data;      /* Data queue binding without owned or managed host state. */
    FVM_AVM1ExternalBinding avm1_external; /* ExternalInterface authorization and callback roots. */
    FVM_AVM1FileBinding avm1_file;   /* Native FileReference chooser and transport binding. */
    FVM_AVM1SharedHost avm1_shared;  /* Owned local SharedObject cache and borrowed storage callback. */
    FVM_AVM1MovieHost avm1_movies;  /* MovieClipLoader queue binding owned by the host. */
    fvm_detail::vector<FVM_InputRule> input_rules; /* [GC:] Rules mapping input events to callbacks. */
    fvm_detail::vector<FVM_QueuedInput>
        queued_input;                    /* Copied native input payloads; no managed edges or callback userdata. */
    FVM_Object *drag_clip;               /* [GC:] Context-owned root of the currently dragged native instance. */
    bool drag_lock_center;               /* Whether dragging centers the clip on the pointer. */
    bool drag_constrained;               /* Whether normalized parent-space bounds apply. */
    FVM_ExecutionDragBounds drag_bounds; /* Parent-space constraint rectangle; no managed edges. */
    double drag_last_world_x;            /* Last effective pointer X after clamping, for delta dragging. */
    double drag_last_world_y;            /* Last effective pointer Y after clamping, for delta dragging. */
    unsigned long drag_revision;         /* Changes when a drag is replaced/ended to reject stale work. */
    bool drag_updating;                  /* Reentry guard during matrix getters and transform publication. */
    double pointer_world_x;              /* Last accepted host pointer X; no managed edges. */
    double pointer_world_y;              /* Last accepted host pointer Y; no managed edges. */
    fvm_detail::vector<FVM_Object *> selection_listeners; /* [GC:] Strong, context-local focus observers. */
    fvm_detail::vector<FVM_Object *> keyboard_listeners;  /* [GC:] Strong owning-context listener registrations. */
    FVM_Object *keyboard_focus; /* [GC:] Current focus selection, including an offstage Stage.focus target. */
    bool keyboard_focus_offstage; /* Stage.focus selected before attachment; skip host key delivery. */
    unsigned long keyboard_focus_revision; /* Detect reentrant changes during AVM2 focus delivery. */
    fvm_detail::vector<FVM_Object *> mouse_listeners; /* [GC:] Context-owned primary-pointer observers. */
    FVM_CursorKind cursor_kind; /* EN: Requested shape or custom image. RU: Запрос формы или растра. */
    struct FVM_GameInputRegistry *game_input_registry; /* Native copied devices, no GC edges / Без ссылок GC. */
    class GameInputObserver; /* Native observer owned by source / Наблюдатель источника. */
    GameInputObserver *game_input_observers; /* [GC:] Weak source list / Слабые источники. */
    FVM_Object *audio_manager; /* [GC:] Singleton / Единственный диспетчер. */
    FVM_Object *audio_names; /* [GC:] Private label snapshot / Закрытый снимок имён. */
    FVM_AudioOutputSelect audio_select; /* Host permission and switch / Разрешение и смена. */
    void *audio_userdata; /* Borrowed host data / Заимствованные данные. */
    int audio_selected; /* Current slot or -1 / Текущий индекс либо -1. */
    unsigned int audio_count; /* Visible slots / Число устройств. */
    bool audio_output_busy; /* Reject recursive changes / Запрет рекурсии. */
    FVM_Object *game_input_devices; /* [GC:] Strong roots of connected guest devices / Корни живых устройств. */
    FVM_CursorRegistry *cursor_registry; /* No GC edges / Без ссылок GC. */
    bool cursor_native; /* Host declaration / Декларация хоста. */
    bool cursor_persistent; /* EN: Host declaration only. RU: Только декларация хоста. */
    bool cursor_visible; /* Native requested cursor visibility; host applies it to its own window, no GC edges. */
    bool clip_input_dispatching;     /* Reject recursive scene-input delivery; no managed or exported state. */
    bool mouse_dispatching;          /* Reject recursive Mouse delivery and teardown during a callback. */
    bool keyboard_dispatching;       /* Reject recursive keyboard notification and context destruction. */
    FVM_KeyboardState keyboard;      /* Context-local native snapshot; no managed roots or serialized state. */
    unsigned long gesture_event_mask; /* EN: Host-declared gestures. RU: Жесты от хоста. */
    unsigned long max_touch_points; /* EN: Host-declared count. RU: Число от хоста. */
    FVM_MultitouchMode multitouch_mode; /* EN: Context request. RU: Запрос контекста. */
    unsigned long input_queue_epoch; /* Incremented when cancellation invalidates an entry batch. */
    bool pumping_input;              /* [GC:] Whether input delivery is already in progress. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_InputCallback input_callback; /* [GC:] input callback: stored callback used by the enclosing API. */
    void *input_userdata;             /* [GC:] Host data passed to input callbacks. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_ScriptFunction>
        script_functions;         /* [GC:] Named script function bytecode records. */
    unsigned int script_depth;    /* [GC:] Current nested script invocation depth. */
    FVM_Object *script_callee;    /* [GC:] Active script function identity for arguments.caller. */
    bool script_this_undefined;   /* The active script this cell holds Undefined rather than an object. */
    FVM_Object *script_this;      /* [GC:] Current object-valued implicit this, separate from call receiver. */
    unsigned int string_depth;    /* [GC:] Recursion guard for string coercion. */
    unsigned int primitive_depth; /* [GC:] Recursion guard for primitive coercion. */
    unsigned int resolve_depth;   /* Nested legacy resolver callbacks, including native functions. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::vector<FVM_Object *> joining_arrays; /* [GC:] Arrays currently being joined; prevents cycles. */
    /* [GC:] Работаем с выбранным режимом планирования сборки. */
    int gc_mode; /* Collector scheduling mode. */
    /* [GC:] Учитываем выделения для планирования следующего прохода сборки. */
    unsigned long gc_allocations; /* Allocations charged since the last collection. */
    FVM_GCBackground gc_background; /* [GC:] Owner's draft/result and native GC wake. */
    /* [GC:] Учитываем флаг активной сборки и предотвращаем повторный вход. */
    bool gc_collecting;     /* Whether collection is currently running. */
    bool gc_strings_traced; /* [GC:] Opt-in reclamation of unreachable context string buffers. */
    bool destroying;        /* [GC:] Whether context destruction is in progress. */
    /* [GC:] Учитываем фазу освобождения ресурсов сборщиком. */
    bool gc_releasing; /* Whether collector resource release is in progress. */
    /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
    FVM_GCRootFrame *gc_frames;        /* [GC:] Linked active collector root frames. */
    FVM_WeakObjectRef *gc_weak_objects; /* [GC:] Native weak edges cleared during the owner sweep. */
    /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
    unsigned int gc_native_depth;   /* Current native-call collector barrier depth. */
    FVM_ThisCell *script_this_cell; /* [GC:] Active and suspended typed this cells. */
    FVM_Object *pending_finalizer;  /* [GC:] Resolved finalizer whose user-code entry is not yet
                                      committed. */
    FVM_RasterCache *raster_cache;  /* Lazy bitmap cache with no managed heap references. */
    FVM_RasterCache *text_row_cache; /* Optional retained native text rasters across recordings. */
    FVM_RasterCache *text_halo_cache; /* Independent cache for lookahead coverage, if enabled. */
    struct FVM_RenderQueue *text_halo_queue; /* Context-owned worker for detached lookahead. */
    FVM_PreviewLayers *preview_layers; /* Borrowed only during an interactive preview render. */
    FVM_Object *avm1_camera;        /* [GC:] Explicitly pinned active host camera, null when unbound. */
    FVM_Object *avm1_microphone;    /* [GC:] Explicitly pinned host Microphone, null when unbound. */
    unsigned long microphone_enhanced_sequence; /* Owner request tickets / Номера запросов. */
    class FVM_VideoReadScope *video_read_scope; /* Borrowed while script extraction runs on the owner. */
    FVM_Stage3DHostState stage3d_host; /* EN: Owner plane policy, no GC edges / RU: Политика слоёв без GC-ссылок. */
    struct FVM_FREExtension *fre_extensions; /* Published AIR factories / Опубликованные фабрики AIR. */
