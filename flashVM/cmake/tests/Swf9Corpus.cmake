# Copyright (c) 2026 bhgv
# EN: Register the Flex-built SWF 9 playback corpus against checked-in traces.
# RU: Зарегистрировать корпус SWF 9 из Flex с проверкой по трассам репозитория.

set(FVM_SWF9_FIXTURES "" CACHE PATH "Directory with SWFs from build-graphics.sh and build-loader-bytes.sh")
if(NOT FVM_BUILD_TESTS OR NOT FVM_SWF9_FIXTURES)
    return()
endif()

set(swf9_traces "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/demo")
add_executable(flashvm_test_avm2_shared_object "${PROJECT_SOURCE_DIR}/tests/reference/avm2_shared_object.cpp")
target_link_libraries(flashvm_test_avm2_shared_object PRIVATE flashvm)
add_executable(flashvm_test_avm2_player9_sources "${PROJECT_SOURCE_DIR}/tests/reference/avm2_player9_sources.cpp")
target_link_libraries(flashvm_test_avm2_player9_sources PRIVATE flashvm)
target_include_directories(flashvm_test_avm2_player9_sources PRIVATE "${PROJECT_SOURCE_DIR}/ports")
add_executable(flashvm_test_avm2_player9_spectrum "${PROJECT_SOURCE_DIR}/tests/reference/avm2_player9_spectrum.cpp")
target_link_libraries(flashvm_test_avm2_player9_spectrum PRIVATE flashvm)
add_executable(flashvm_test_avm2_player9_audio "${PROJECT_SOURCE_DIR}/tests/reference/avm2_player9_audio.cpp")
target_link_libraries(flashvm_test_avm2_player9_audio PRIVATE flashvm)
add_executable(flashvm_test_avm2_player9_publish "${PROJECT_SOURCE_DIR}/tests/reference/avm2_player9_publish.cpp")
target_link_libraries(flashvm_test_avm2_player9_publish PRIVATE flashvm)
add_executable(flashvm_test_avm2_player9_remote_shared "${PROJECT_SOURCE_DIR}/tests/reference/avm2_player9_remote_shared.cpp")
target_link_libraries(flashvm_test_avm2_player9_remote_shared PRIVATE flashvm)
add_executable(flashvm_test_avm2_player9_tracks "${PROJECT_SOURCE_DIR}/tests/reference/avm2_player9_tracks.cpp")
target_link_libraries(flashvm_test_avm2_player9_tracks PRIVATE flashvm)
add_executable(flashvm_test_avm2_player9_fullscreen "${PROJECT_SOURCE_DIR}/tests/reference/avm2_player9_fullscreen.cpp")
target_link_libraries(flashvm_test_avm2_player9_fullscreen PRIVATE flashvm)
if(FVM_ENABLE_AGG OR FVM_ENABLE_CAIRO)
    add_executable(flashvm_test_avm2_player9_video_policy "${PROJECT_SOURCE_DIR}/tests/reference/avm2_player9_video_policy.cpp")
    target_link_libraries(flashvm_test_avm2_player9_video_policy PRIVATE flashvm)
endif()
if(TARGET flashvm_frontend_pointer)
    add_executable(flashvm_frontend_fullscreen "${PROJECT_SOURCE_DIR}/frontend/tests/fullscreen.c")
    target_link_libraries(flashvm_frontend_fullscreen PRIVATE flashvm_player_host)
    set_target_properties(flashvm_frontend_fullscreen PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
    add_test(NAME flashvm_frontend_fullscreen COMMAND flashvm_frontend_fullscreen
        "${FVM_SWF9_FIXTURES}/Player9Fullscreen-false.swf")
    set_tests_properties(flashvm_frontend_fullscreen PROPERTIES TIMEOUT 30)
endif()
add_custom_target(flashvm_swf9_corpus DEPENDS
    flashvm_tests_avm2_timeline flashvm_tests_avm2_scenes flashvm_tests_avm2_display_events
    flashvm_tests_avm2_input flashvm_tests_avm2_loader_stream flashvm_tests_avm2_loader_bytes
    flashvm_tests_avm2_sprite_drag
    flashvm_tests_avm2_tab_image flashvm_tests_avm2_focus_same_tab flashvm_tests_avm2_worker_domains
    flashvm_tests_avm2_byte_array flashvm_tests_avm2_amf flashvm_tests_avm2_regexp flashvm_tests_avm2_xml
    flashvm_tests_avm2_date flashvm_tests_avm2_timers flashvm_tests_avm2_stage_render
    flashvm_tests_avm2_simple_button flashvm_test_avm2_shared_object flashvm_tests_avm2_player9_host
    flashvm_test_avm2_player9_sources flashvm_test_avm2_player9_spectrum flashvm_test_avm2_player9_audio flashvm_test_avm2_player9_publish
    flashvm_test_avm2_player9_remote_shared flashvm_test_avm2_player9_tracks flashvm_test_avm2_player9_fullscreen)
foreach(optimized IN ITEMS false true)
    add_test(NAME "flashvm_swf9_Player9Fullscreen_${optimized}" COMMAND flashvm_test_avm2_player9_fullscreen
        "${FVM_SWF9_FIXTURES}/Player9Fullscreen-${optimized}.swf")
    set_tests_properties("flashvm_swf9_Player9Fullscreen_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME "flashvm_swf9_Player9Publication_${optimized}" COMMAND flashvm_test_avm2_player9_publish
        "${FVM_SWF9_FIXTURES}/Player9Publication-${optimized}.swf")
    set_tests_properties("flashvm_swf9_Player9Publication_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME "flashvm_swf9_Player9RemoteShared_${optimized}" COMMAND flashvm_test_avm2_player9_remote_shared
        "${FVM_SWF9_FIXTURES}/Player9RemoteShared-${optimized}.swf")
    set_tests_properties("flashvm_swf9_Player9RemoteShared_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME "flashvm_swf9_Player9Spectrum_${optimized}" COMMAND flashvm_test_avm2_player9_spectrum
        "${FVM_SWF9_FIXTURES}/Player9Spectrum-${optimized}.swf")
    set_tests_properties("flashvm_swf9_Player9Spectrum_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME "flashvm_swf9_Player9Audio_${optimized}" COMMAND flashvm_test_avm2_player9_audio
        "${FVM_SWF9_FIXTURES}/Player9Audio-${optimized}.swf")
    set_tests_properties("flashvm_swf9_Player9Audio_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME "flashvm_swf9_Player9Local_${optimized}" COMMAND flashvm_test_avm2_player9_sources
        --local "${FVM_SWF9_FIXTURES}/Player9Local-${optimized}.swf")
    add_test(NAME "flashvm_swf9_Player9HostPolicy_${optimized}" COMMAND flashvm_test_avm2_player9_sources
        --host-policy "${FVM_SWF9_FIXTURES}/Player9HostPolicy-${optimized}.swf")
    set_tests_properties("flashvm_swf9_Player9HostPolicy_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME "flashvm_swf9_Player9SystemCommands_${optimized}" COMMAND flashvm_test_avm2_player9_sources
        --system-commands "${FVM_SWF9_FIXTURES}/Player9SystemCommands-${optimized}.swf")
    set_tests_properties("flashvm_swf9_Player9SystemCommands_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME "flashvm_swf9_Player9MovieSecurity_${optimized}" COMMAND flashvm_test_avm2_player9_sources
        --movie-security "${FVM_SWF9_FIXTURES}/Player9MovieSecurity-${optimized}.swf")
    set_tests_properties("flashvm_swf9_Player9MovieSecurity_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    if(FVM_ENABLE_FONTS)
        add_test(NAME "flashvm_swf9_Player9MarkupImages_${optimized}" COMMAND flashvm_test_avm2_player9_sources
            --markup-images "${FVM_SWF9_FIXTURES}/Player9MovieSecurity-text-${optimized}.swf")
        set_tests_properties("flashvm_swf9_Player9MarkupImages_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
        if(FVM_ENABLE_AGG OR FVM_ENABLE_CAIRO)
            add_test(NAME "flashvm_swf9_MarkupLayout_${optimized}" COMMAND flashvm_test_avm2_player9_sources
                --markup-layout "${FVM_SWF9_FIXTURES}/MarkupLayout-${optimized}.swf"
                "${PROJECT_SOURCE_DIR}/tests/fixtures/geometry.ttf")
            set_tests_properties("flashvm_swf9_MarkupLayout_${optimized}" PROPERTIES LABELS "swf9-corpus;swf9-pixels" TIMEOUT 30)
        endif()
    endif()
    add_test(NAME "flashvm_swf9_Player9Remoting_${optimized}" COMMAND flashvm_test_avm2_player9_sources
        --rpc "${FVM_SWF9_FIXTURES}/Player9Remoting-${optimized}.swf")
    add_test(NAME "flashvm_swf9_Player9ForeignHits_${optimized}" COMMAND flashvm_test_avm2_player9_sources
        --scene "${FVM_SWF9_FIXTURES}/Player9DisplayContract-${optimized}.swf")
    set_tests_properties("flashvm_swf9_Player9Local_${optimized}" "flashvm_swf9_Player9Remoting_${optimized}"
        "flashvm_swf9_Player9ForeignHits_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    if(FVM_ENABLE_AGG OR FVM_ENABLE_CAIRO)
        add_test(NAME "flashvm_swf9_Player9SnapshotColor_${optimized}" COMMAND flashvm_test_avm2_player9_sources
            --snapshot-color "${FVM_SWF9_FIXTURES}/Player9SnapshotColor-text-${optimized}.swf")
        set_tests_properties("flashvm_swf9_Player9SnapshotColor_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
        add_test(NAME "flashvm_swf9_Player9BitmapLock_${optimized}" COMMAND flashvm_test_avm2_player9_sources
            --bitmap-lock "${FVM_SWF9_FIXTURES}/Player9DisplayContract-${optimized}.swf")
        add_test(NAME "flashvm_swf9_Player9Devices_${optimized}" COMMAND flashvm_test_avm2_player9_sources
            --devices "${FVM_SWF9_FIXTURES}/Player9Devices-${optimized}.swf")
        add_test(NAME "flashvm_swf9_Player9Stream_${optimized}" COMMAND flashvm_test_avm2_player9_sources
            --stream "${FVM_SWF9_FIXTURES}/Player9Stream-${optimized}.swf")
        add_test(NAME "flashvm_swf9_Player9StreamTracks_${optimized}" COMMAND flashvm_test_avm2_player9_tracks
            "${FVM_SWF9_FIXTURES}/Player9StreamTracks-${optimized}.swf")
        set_tests_properties("flashvm_swf9_Player9Devices_${optimized}" "flashvm_swf9_Player9Stream_${optimized}"
            "flashvm_swf9_Player9StreamTracks_${optimized}" "flashvm_swf9_Player9BitmapLock_${optimized}"
            PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    endif()
    add_test(NAME "flashvm_swf9_StageRender_${optimized}" COMMAND flashvm_tests_avm2_stage_render
        "${FVM_SWF9_FIXTURES}/StageRender-${optimized}.swf")
    set_tests_properties("flashvm_swf9_StageRender_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME "flashvm_swf9_StageFrameRate_${optimized}" COMMAND flashvm_tests_avm2_stage_render --clock
        "${FVM_SWF9_FIXTURES}/StageFrameRate-${optimized}.swf")
    set_tests_properties("flashvm_swf9_StageFrameRate_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME "flashvm_swf9_Player9ButtonMenu_${optimized}" COMMAND flashvm_tests_avm2_simple_button
        "${FVM_SWF9_FIXTURES}/Player9ButtonMenu-${optimized}.swf")
    set_tests_properties("flashvm_swf9_Player9ButtonMenu_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME "flashvm_swf9_Player9SharedObject_${optimized}" COMMAND flashvm_test_avm2_shared_object
        "${FVM_SWF9_FIXTURES}/Player9SharedObject-${optimized}.swf")
    set_tests_properties("flashvm_swf9_Player9SharedObject_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME "flashvm_swf9_Player9SharedObjectEncoding_${optimized}" COMMAND flashvm_test_avm2_shared_object
        --amf3 "${FVM_SWF9_FIXTURES}/Player9SharedObjectEncoding-${optimized}.swf")
    set_tests_properties("flashvm_swf9_Player9SharedObjectEncoding_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME "flashvm_swf9_Player9Capabilities_${optimized}" COMMAND flashvm_tests_avm2_player9_host
        --capabilities "${FVM_SWF9_FIXTURES}/Player9Capabilities-${optimized}.swf")
    add_test(NAME "flashvm_swf9_Player9Optional_${optimized}" COMMAND flashvm_tests_avm2_player9_host
        "${FVM_SWF9_FIXTURES}/Player9Optional-${optimized}.swf")
    add_test(NAME "flashvm_swf9_Player9Files_${optimized}" COMMAND flashvm_tests_avm2_player9_host
        --files "${FVM_SWF9_FIXTURES}/Player9Files-${optimized}.swf")
    set_tests_properties("flashvm_swf9_Player9Capabilities_${optimized}" "flashvm_swf9_Player9Optional_${optimized}"
        "flashvm_swf9_Player9Files_${optimized}"
        PROPERTIES LABELS swf9-corpus TIMEOUT 30)
endforeach()
if(FVM_ENABLE_IMAGE_CODECS)
    add_dependencies(flashvm_swf9_corpus flashvm_tests_image_codecs_avm2_stream)
endif()
if(FVM_ENABLE_AGG)
    add_dependencies(flashvm_swf9_corpus flashvm_tests_avm2_graphics)
    foreach(optimized IN ITEMS false true)
        add_test(NAME "flashvm_swf9_Graphics_${optimized}" COMMAND flashvm_tests_avm2_graphics
            "${FVM_SWF9_FIXTURES}/Graphics-${optimized}.swf")
        set_tests_properties("flashvm_swf9_Graphics_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    endforeach()
endif()
if(TARGET flashvm_test_avm2_player9_video_policy)
    add_dependencies(flashvm_swf9_corpus flashvm_test_avm2_player9_video_policy)
    foreach(optimized IN ITEMS false true)
        add_test(NAME "flashvm_swf9_Player9VideoPolicy_${optimized}" COMMAND flashvm_test_avm2_player9_video_policy
            "${FVM_SWF9_FIXTURES}/Player9VideoPolicy-${optimized}.swf")
        set_tests_properties("flashvm_swf9_Player9VideoPolicy_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    endforeach()
    if(TARGET flashvm_player AND (FVM_PLAYER_HTTP OR FVM_PLAYER_SOCKET_HTTP) AND NOT ANDROID
       AND NOT CMAKE_CROSSCOMPILING AND Python3_Interpreter_FOUND)
        add_executable(flashvm_frontend_video_policy "${PROJECT_SOURCE_DIR}/frontend/tests/video_policy.c")
        target_link_libraries(flashvm_frontend_video_policy PRIVATE flashvm_player_host)
        set_target_properties(flashvm_frontend_video_policy PROPERTIES
            C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
        if(FVM_PLAYER_SOCKET_HTTP)
            target_compile_definitions(flashvm_frontend_video_policy PRIVATE FVM_DESKTOP_SOCKET_HTTP)
            target_link_libraries(flashvm_frontend_video_policy PRIVATE flashvm_socket_transport)
        else()
            target_link_libraries(flashvm_frontend_video_policy PRIVATE flashvm_http_transport)
        endif()
        foreach(mode IN ITEMS interpreter jit)
            add_test(NAME "flashvm_http_video_policy_${mode}" COMMAND "${Python3_EXECUTABLE}"
                "${PROJECT_SOURCE_DIR}/frontend/tests/video_policy.py" $<TARGET_FILE:flashvm_frontend_video_policy> "--${mode}"
                "${FVM_SWF9_FIXTURES}/Player9VideoPolicy-false.swf"
                "${PROJECT_SOURCE_DIR}/tests/reference/player9_video.inc")
            set_tests_properties("flashvm_http_video_policy_${mode}" PROPERTIES TIMEOUT 40 SKIP_RETURN_CODE 77)
        endforeach()
    endif()
endif()
if(FVM_ENABLE_FONTS AND (FVM_ENABLE_AGG OR FVM_ENABLE_CAIRO))
    add_dependencies(flashvm_swf9_corpus flashvm_tests_avm2_text)
    add_executable(flashvm_test_avm2_text_composition "${PROJECT_SOURCE_DIR}/tests/reference/avm2_text_composition.cpp")
    add_dependencies(flashvm_swf9_corpus flashvm_test_avm2_text_composition)
    target_link_libraries(flashvm_test_avm2_text_composition PRIVATE flashvm)
    if(TARGET flashvm_player_host AND NOT ANDROID)
        target_compile_definitions(flashvm_test_avm2_text_composition PRIVATE FVM_TEST_SDL_COMPOSITION)
        target_link_libraries(flashvm_test_avm2_text_composition PRIVATE flashvm_player_host)
    endif()
    add_test(NAME flashvm_swf9_Text COMMAND flashvm_tests_avm2_text
        "${PROJECT_SOURCE_DIR}/tests/fixtures/geometry.ttf"
        "${FVM_SWF9_FIXTURES}/Text-true.swf" "${FVM_SWF9_FIXTURES}/Text-false.swf")
    set_tests_properties(flashvm_swf9_Text PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME flashvm_swf9_TextSelection COMMAND flashvm_tests_avm2_text --selection
        "${PROJECT_SOURCE_DIR}/tests/fixtures/geometry.ttf"
        "${FVM_SWF9_FIXTURES}/TextSelection-false.swf" "${FVM_SWF9_FIXTURES}/TextSelection-true.swf")
    set_tests_properties(flashvm_swf9_TextSelection PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    foreach(optimized IN ITEMS false true)
        if(EXISTS "${FVM_SWF9_FIXTURES}/Font-${optimized}.swf" AND
           EXISTS "${FVM_SWF9_FIXTURES}/FontLibrary-${optimized}.swf")
            add_test(NAME "flashvm_swf9_Player9FontLibrary_${optimized}" COMMAND flashvm_tests_avm2_text --registered-fonts
                "${PROJECT_SOURCE_DIR}/tests/fixtures/geometry.ttf"
                "${FVM_SWF9_FIXTURES}/Font-${optimized}.swf" "${FVM_SWF9_FIXTURES}/FontLibrary-${optimized}.swf")
            set_tests_properties("flashvm_swf9_Player9FontLibrary_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
        endif()
        add_test(NAME "flashvm_swf9_TextCharacters_${optimized}" COMMAND flashvm_tests_avm2_text --reference
            "${PROJECT_SOURCE_DIR}/tests/fixtures/geometry.ttf"
            "${FVM_SWF9_FIXTURES}/TextCharacters-${optimized}.swf" "${swf9_traces}/text-characters.txt")
        set_tests_properties("flashvm_swf9_TextCharacters_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
        add_test(NAME "flashvm_swf9_TextComposition_${optimized}" COMMAND flashvm_test_avm2_text_composition
            "${FVM_SWF9_FIXTURES}/TextComposition-${optimized}.swf" "${PROJECT_SOURCE_DIR}/tests/fixtures/geometry.ttf")
        set_tests_properties("flashvm_swf9_TextComposition_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
        if(TARGET flashvm_player_host AND NOT ANDROID)
            add_test(NAME "flashvm_swf9_SDLTextComposition_${optimized}" COMMAND flashvm_test_avm2_text_composition
                "${FVM_SWF9_FIXTURES}/TextComposition-${optimized}.swf" "${PROJECT_SOURCE_DIR}/tests/fixtures/geometry.ttf" --sdl)
            set_tests_properties("flashvm_swf9_SDLTextComposition_${optimized}" PROPERTIES TIMEOUT 30
                ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
        endif()
        add_test(NAME "flashvm_swf9_Player9TextField_${optimized}" COMMAND flashvm_tests_avm2_text --wheel
            "${PROJECT_SOURCE_DIR}/tests/fixtures/geometry.ttf"
            "${FVM_SWF9_FIXTURES}/Player9TextField-${optimized}.swf" "${swf9_traces}/player9-text-field.txt")
        set_tests_properties("flashvm_swf9_Player9TextField_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
        add_test(NAME "flashvm_swf9_Player9TextOptions_${optimized}" COMMAND flashvm_tests_avm2_text --reference
            "${PROJECT_SOURCE_DIR}/tests/fixtures/geometry.ttf"
            "${FVM_SWF9_FIXTURES}/Player9TextOptions-${optimized}.swf" "${swf9_traces}/player9-text-options.txt")
        set_tests_properties("flashvm_swf9_Player9TextOptions_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    endforeach()
endif()


# EN: Register both optimization variants of movie with its trace, tick count and playback mode.
# RU: Зарегистрировать обе сборки movie с заданными трассой, числом тактов и режимом проверки mode.
function(fvm_add_swf9_trace movie trace ticks mode)
    foreach(optimized IN ITEMS false true)
        set(test "flashvm_swf9_${movie}_${optimized}")
        add_test(NAME "${test}" COMMAND flashvm_tests_avm2_timeline "${mode}"
            "${FVM_SWF9_FIXTURES}/${movie}-${optimized}.swf" "${swf9_traces}/${trace}.txt" "${ticks}")
        set_tests_properties("${test}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    endforeach()
endfunction()

fvm_add_swf9_trace(Playhead-labelled playhead 6 --reference)
fvm_add_swf9_trace(BroadcastOrder broadcast-order 4 --reference)
fvm_add_swf9_trace(WrapPlayback-authored wrap-playback 4 --reference)
fvm_add_swf9_trace(SeekPlacement-authored seek-placement 5 --reference)
fvm_add_swf9_trace(NamedPlacement-authored named-placement-trace 4 --reference)
fvm_add_swf9_trace(RemovalReentry-authored removal-reentry 4 --reference)
fvm_add_swf9_trace(LateSeek-authored late-seek 2 --reference)
fvm_add_swf9_trace(LateSeek-chained late-seek-chained 2 --reference)
fvm_add_swf9_trace(DispatcherTarget dispatcher-target 1 --reference)
fvm_add_swf9_trace(EventSubclass event-subclass 1 --reference)
fvm_add_swf9_trace(EventAccessor event-accessor 1 --reference)
fvm_add_swf9_trace(FocusReentrant focus-reentrant 1 --reference)
fvm_add_swf9_trace(ArrayInheritance array-inheritance 2 --reference)
fvm_add_swf9_trace(SealedArray sealed-array 1 --reference)
fvm_add_swf9_trace(ArrayMutation array-mutations 1 --reference)
fvm_add_swf9_trace(PropertyEnumeration property-enumeration 1 --reference)
fvm_add_swf9_trace(PropertyReceiver property-receiver 1 --reference)
fvm_add_swf9_trace(PrototypeMembership prototype-membership 1 --reference)
fvm_add_swf9_trace(LexicalRef lexical-ref 1 --reference)
fvm_add_swf9_trace(ScaleGrid scale-grid 1 --reference)
if(FVM_ENABLE_AGG OR FVM_ENABLE_CAIRO)
    fvm_add_swf9_trace(ScaleGridPixels scale-grid-pixels 1 --reference)
    fvm_add_swf9_trace(Player9Viewport player9-viewport 1 --reference)
endif()
fvm_add_swf9_trace(Player9Definitions player9-definitions 1 --reference)
fvm_add_swf9_trace(DisplayOptions display-options 1 --reference)
fvm_add_swf9_trace(GeometryMethods geometry-methods 1 --reference)
fvm_add_swf9_trace(GeometryEdges geometry-edges 1 --reference)
fvm_add_swf9_trace(Transform transform 1 --reference)
fvm_add_swf9_trace(BitmapDissolve bitmap-dissolve 1 --reference)
fvm_add_swf9_trace(Player9Library player9-library 1 --reference)
fvm_add_swf9_trace(Player9ValueMembers player9-value-members 1 --reference)
fvm_add_swf9_trace(Player9SceneMembers player9-scene-members 1 --reference)
fvm_add_swf9_trace(Player9DisplayContract player9-display-contract 1 --reference)
fvm_add_swf9_trace(Palette palette-trace 1 --reference)
fvm_add_swf9_trace(Player9FilterMembers player9-filter-members 1 --reference)
fvm_add_swf9_trace(Player9PrimitiveMembers player9-primitive-members 1 --reference)
fvm_add_swf9_trace(Player9ClassLengths player9-class-lengths 1 --reference)
fvm_add_swf9_trace(Player9Constructors player9-constructors 1 --reference)
fvm_add_swf9_trace(Player9StageMembers player9-stage-members 1 --reference)
fvm_add_swf9_trace(Player9URLRequest player9-url-request 1 --reference)
fvm_add_swf9_trace(Player9TextFormat player9-text-format 1 --reference)
fvm_add_swf9_trace(Player9Host player9-host 1 --reference)
fvm_add_swf9_trace(Player9Services player9-services 36 --service-reference)
fvm_add_swf9_trace(Player9XMLTree player9-xml-tree 1 --reference)
fvm_add_swf9_trace(Player9DataInterfaces player9-data-interfaces 1 --reference)
fvm_add_swf9_trace(Player9MediaAMF-text player9-media-amf 1 --reference)
fvm_add_swf9_trace(VideoSizing video-sizing 1 --reference)
fvm_add_swf9_trace(Player9Proxy player9-proxy 1 --reference)
fvm_add_swf9_trace(E4XNamespace e4x-namespace 1 --reference)
fvm_add_swf9_trace(E4XSettings e4x-settings 1 --reference)
fvm_add_swf9_trace(E4XTreeEdit e4x-tree-edit 1 --reference)
fvm_add_swf9_trace(E4XSelection e4x-selection 1 --reference)
fvm_add_swf9_trace(E4XOrigin e4x-origin 1 --reference)
fvm_add_swf9_trace(E4XBinding e4x-binding 1 --reference)
fvm_add_swf9_trace(E4XPrototype e4x-prototype 1 --reference)
fvm_add_swf9_trace(E4XNamespaceSet e4x-set 1 --reference)
fvm_add_swf9_trace(E4XListMembers e4x-list-members 1 --reference)
fvm_add_swf9_trace(RuntimeGlobal runtime-global 1 --reference)
fvm_add_swf9_trace(LoaderDomain loader-domain 4 --reference)
fvm_add_swf9_trace(SharedLoaderDomain shared-loader-domain 4 --reference)
# EN: Each shared-domain fixture decodes both embedded SWFs in ActionScript in each engine.
# RU: Каждый тест общего домена декодирует оба вложенных SWF в ActionScript в каждом движке.
set_tests_properties(flashvm_swf9_SharedLoaderDomain_false flashvm_swf9_SharedLoaderDomain_true
    PROPERTIES TIMEOUT 120)
if(FVM_ENABLE_IMAGE_CODECS)
    fvm_add_swf9_trace(LoaderMetadata loader-metadata 5 --reference)
else()
    fvm_add_swf9_trace(LoaderMetadata loader-metadata-no-images 5 --reference)
endif()


# EN: Pass both builds of movie to its dedicated test executable player.
# RU: Передать обе сборки movie отдельной тестовой программе player.
function(fvm_add_swf9_pair movie player)
    add_test(NAME "flashvm_swf9_${movie}" COMMAND "${player}"
        "${FVM_SWF9_FIXTURES}/${movie}-true.swf" "${FVM_SWF9_FIXTURES}/${movie}-false.swf")
    set_tests_properties("flashvm_swf9_${movie}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
endfunction()

fvm_add_swf9_pair(Timeline flashvm_tests_avm2_timeline)
fvm_add_swf9_pair(Scenes flashvm_tests_avm2_scenes)
fvm_add_swf9_pair(Events flashvm_tests_avm2_display_events)
fvm_add_swf9_pair(SpriteDrag flashvm_tests_avm2_sprite_drag)
fvm_add_swf9_pair(FocusSameTab flashvm_tests_avm2_focus_same_tab)
fvm_add_swf9_pair(LoaderBytes flashvm_tests_avm2_loader_bytes)
fvm_add_swf9_pair(ByteArray flashvm_tests_avm2_byte_array)
fvm_add_swf9_pair(AMF flashvm_tests_avm2_amf)
fvm_add_swf9_pair(Xml flashvm_tests_avm2_xml)
fvm_add_swf9_pair(RegExp flashvm_tests_avm2_regexp)
fvm_add_swf9_pair(Date flashvm_tests_avm2_date)
set_tests_properties(flashvm_swf9_Date PROPERTIES ENVIRONMENT "TZ=UTC0")
if(UNIX)
    add_test(NAME flashvm_swf9_DateDST COMMAND flashvm_tests_avm2_date
        "${FVM_SWF9_FIXTURES}/Date-true.swf" "${FVM_SWF9_FIXTURES}/Date-false.swf")
    set_tests_properties(flashvm_swf9_DateDST PROPERTIES LABELS swf9-corpus TIMEOUT 30
        ENVIRONMENT "TZ=EST5EDT,M3.2.0/2,M11.1.0/2")
endif()
fvm_add_swf9_pair(Timers flashvm_tests_avm2_timers)
if(FVM_ENABLE_AGG OR FVM_ENABLE_CAIRO)
    add_dependencies(flashvm_swf9_corpus flashvm_tests_avm2_bitmaps flashvm_tests_avm2_display_order)
    fvm_add_swf9_pair(Bitmaps flashvm_tests_avm2_bitmaps)
    fvm_add_swf9_pair(Order flashvm_tests_avm2_display_order)
    add_test(NAME flashvm_swf9_Filters COMMAND flashvm_tests_avm2_bitmaps --filters
        "${FVM_SWF9_FIXTURES}/Filters-true.swf" "${FVM_SWF9_FIXTURES}/Filters-false.swf")
    set_tests_properties(flashvm_swf9_Filters PROPERTIES LABELS swf9-corpus TIMEOUT 30)
endif()
add_test(NAME flashvm_swf9_Input COMMAND flashvm_tests_avm2_input "${FVM_SWF9_FIXTURES}")
set_tests_properties(flashvm_swf9_Input PROPERTIES LABELS swf9-corpus TIMEOUT 30)
foreach(optimized IN ITEMS false true)
    add_test(NAME "flashvm_swf9_WorkerDomains_${optimized}" COMMAND flashvm_tests_avm2_worker_domains
        "${FVM_SWF9_FIXTURES}/WorkerDomains-${optimized}.swf"
        "${FVM_SWF9_FIXTURES}/WorkerDomainBase-${optimized}.swf"
        "${FVM_SWF9_FIXTURES}/WorkerDomainDerived-${optimized}.swf"
        "${swf9_traces}/worker-domains.txt")
    set_tests_properties("flashvm_swf9_WorkerDomains_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME "flashvm_swf9_WorkerReturnedPlans_${optimized}" COMMAND flashvm_tests_avm2_worker_domains
        "${FVM_SWF9_FIXTURES}/WorkerReturnedPlans-${optimized}.swf" "${swf9_traces}/worker-returned-plans.txt")
    set_tests_properties("flashvm_swf9_WorkerReturnedPlans_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    add_test(NAME "flashvm_swf9_WorkerLifetime_${optimized}" COMMAND flashvm_tests_avm2_worker_domains
        "${FVM_SWF9_FIXTURES}/WorkerLifetime-${optimized}.swf"
        "${FVM_SWF9_FIXTURES}/WorkerLifetimeBranch-${optimized}.swf"
        "${FVM_SWF9_FIXTURES}/WorkerLifetimeLeaf-${optimized}.swf"
        "${swf9_traces}/worker-lifetime.txt")
    set_tests_properties("flashvm_swf9_WorkerLifetime_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    if(FVM_ENABLE_IMAGE_CODECS)
        add_test(NAME "flashvm_swf9_StreamPNG_${optimized}" COMMAND flashvm_tests_avm2_tab_image --stream-png
            "${FVM_SWF9_FIXTURES}/LoaderImage-${optimized}.swf")
        set_tests_properties("flashvm_swf9_StreamPNG_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
        add_test(NAME "flashvm_swf9_StreamGIFJPEG_${optimized}" COMMAND flashvm_tests_image_codecs_avm2_stream
            "${FVM_SWF9_FIXTURES}/LoaderCodec-${optimized}.swf")
        set_tests_properties("flashvm_swf9_StreamGIFJPEG_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 30)
    endif()
    add_test(NAME "flashvm_swf9_TabImage_${optimized}" COMMAND flashvm_tests_avm2_tab_image
        "${FVM_SWF9_FIXTURES}/Tab-${optimized}.swf" "${FVM_SWF9_FIXTURES}/LoaderImage-${optimized}.swf")
    add_test(NAME "flashvm_swf9_LoaderStream_${optimized}" COMMAND flashvm_tests_avm2_loader_stream
        "${FVM_SWF9_FIXTURES}/LoaderStream-${optimized}.swf" "${FVM_SWF9_FIXTURES}/BytesChild-${optimized}.swf")
    set_tests_properties("flashvm_swf9_TabImage_${optimized}" "flashvm_swf9_LoaderStream_${optimized}"
        PROPERTIES LABELS swf9-corpus TIMEOUT 30)
endforeach()
