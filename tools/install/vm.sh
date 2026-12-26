# Copyright (c) 2026 bhgv
# EN: Package ordinary FlashVM builds and select the default paired executable.
# RU: Установка штатных сборок FlashVM и выбор парного плеера по умолчанию.


# EN: Install a player built in base into the selected variant. Point the common
# entry at that variant unless this profile lacks text and the entry already supports it.
# RU: Установить плеер из base в каталог варианта. Обновить общую ссылку, если
# только текущий вариант не поддерживает текст, а существующий плеер поддерживает.
install_styx_player() {
    local base=$1 destination=$2 variant=$3 profile=$4
    local link="$OUT/flashvm/flashvm_styx_player" current
    install_program "$base" flashvm_styx_player "$destination"
    if [[ -x "$link" ]] && grep -Eq '^[[:space:]]*NO_FONTS[[:space:]]*(#.*)?$' "$profile"; then
        current=$(readlink "$link") || current=
        case "$current" in
            /*) ;;
            *) current="$OUT/flashvm/$current" ;;
        esac
        if [[ -f "$(dirname -- "$current")/configured.defs" ]] &&
            grep -Eq '^[[:space:]]*FONTS[[:space:]]*(#.*)?$' "$(dirname -- "$current")/configured.defs"; then
            return 0
        fi
    fi
    ln -sfn "$variant/flashvm_styx_player" "$link"
}


# EN: Package the selected build directory and its configured presentation and font capabilities.
# RU: Установить сборку из указанного каталога со средствами вывода и шрифтами её профиля.
install_vm() {
    local base=${VM_BUILD:-$1} destination source profile graphics display variant file sdk_cache clutter_renderer
    profile=$(sed -n 's/^FVM_DEFS_FILE:FILEPATH=//p' "$base/CMakeCache.txt")
    [[ -f "$profile" ]] || fail "No configured FlashVM profile in $base"
    graphics=$(sed -n -E '/^(GRAPHICS_AGG|GRAPHICS_CAIRO|NO_GRAPHICS)[[:space:]]*$/p' "$profile" | head -1)
    display=$(sed -n -E '/^(HEADLESS|FB|GLES|OGL|DX|SDL[123])[[:space:]]*$/p' "$profile" | head -1)
    [[ -n "$graphics" && -n "$display" ]] || fail 'Missing raster/presentation profile keys'
    if grep -q '^FVM_BUILD_DESKTOP_FRONTEND:BOOL=ON$' "$base/CMakeCache.txt"; then
        display=SDL2
    elif grep -q '^FVM_EXAMPLE_SDL3_GPU:BOOL=ON$' "$base/CMakeCache.txt"; then
        display=SDL3_GPU
    elif grep -q '^FVM_EXAMPLE_CLUTTER3D:BOOL=ON$' "$base/CMakeCache.txt"; then
        display=CLUTTER3D
    elif grep -q '^FVM_EXAMPLE_LINUX_FB:BOOL=ON$' "$base/CMakeCache.txt"; then
        display=FB
    fi
    variant=$(printf '%s-%s' "${graphics#GRAPHICS_}" "$display" | tr '[:upper:]_' '[:lower:]-')
    if [[ "$display" == CLUTTER3D ]]; then
        clutter_renderer=$(sed -n 's/^FVM_CLUTTER3D_PACKAGE_RENDERER:INTERNAL=//p' "$base/CMakeCache.txt")
        case "$clutter_renderer" in
            glx | gles2) variant="$variant-$clutter_renderer" ;;
        esac
    fi
    if grep -q '^JIT[[:space:]]*$' "$profile"; then
        variant="$variant-jit"
    fi
    if grep -Eq '^[[:space:]]*NO_FONTS[[:space:]]*(#.*)?$' "$profile"; then
        variant="$variant-no-fonts"
    fi
    destination="$OUT/flashvm/$variant"
    source="$ROOT/flashVM"
    mkdir -p "$destination"
    install_program "$base" flashvm_reference_swf "$destination"
    # Retain an explicit action-only CLI in every package.
    file=$(program "$base" flashvm_reference_swf)
    if [[ "$file" == *.exe ]]; then
        copy_file "$file" "$destination/flashvm-console.exe" 755
    else
        copy_file "$file" "$destination/flashvm-console" 755
    fi
    if [[ "$display" == SDL2 ]]; then
        install_program "$base" flashvm_player "$destination"
        file=$(program "$base" flashvm_player)
        copy_file "$ROOT/flashVM/frontend/run-demo.sh" "$destination/run-demo.sh" 755
        copy_file "$ROOT/external/sdl2/LICENSE.txt" "$destination/LICENSES/SDL2.txt"
        sdk_cache="$BUILD/deps/sdl2/sdk"
        if [[ -d "$sdk_cache/licenses" ]]; then
            copy_tree "$sdk_cache/licenses" "$destination/LICENSES/desktop-sdk"
        fi
        if [[ -f "$sdk_cache/CAPABILITIES.txt" ]]; then
            copy_file "$sdk_cache/CAPABILITIES.txt" "$destination/BUILD-CAPABILITIES.txt"
        fi
        copy_file "$ROOT/tools/sdl2/run-packaged-demo.sh" "$OUT/flashvm/run-demo.sh" 755
    elif [[ "$display" == SDL3_GPU ]]; then
        install_program "$base" flashvm_example_sdl3_gpu "$destination"
        copy_file "$ROOT/external/sdl3/LICENSE.txt" "$destination/LICENSES/SDL3.txt"
    elif [[ "$display" == CLUTTER3D ]]; then
        install_program "$base" flashvm_example_clutter3d "$destination"
        install_program "$base" flashvm_example_clutter3d_layers "$destination"
        sdk_cache=$(sed -n 's/^FVM_CLUTTER3D_SDK:PATH=//p' "$base/CMakeCache.txt")
        if [[ -n "$sdk_cache" && -f "$sdk_cache/share/licenses/json-glib/COPYING" ]]; then
            copy_file "$sdk_cache/share/licenses/json-glib/COPYING" "$destination/LICENSES/JSON-GLib.txt"
        fi
    elif [[ "$display" == FB ]]; then
        install_program "$base" flashvm_example_linux_fb "$destination"
    fi
    # Keep the SWF runner available in console and demo-only packages.
    if [[ "$file" == *.exe ]]; then
        copy_file "$file" "$destination/flashvm.exe" 755
    else
        copy_file "$file" "$destination/flashvm" 755
    fi
    copy_tree "$ROOT/flashVM/include/flashvm" "$destination/include/flashvm"
    copy_file "$profile" "$destination/configured.defs"
    # EN: Keep the upstream license beside locally installed MEDIA builds.
    # RU: Сохранять лицензию upstream рядом с локально установленным MEDIA.
    if grep -Eq '^[[:space:]]*MEDIA[[:space:]]*(#.*)?$' "$profile" &&
        [[ -f "$ROOT/external/ffmpeg/upstream/COPYING.LGPLv2.1" ]]; then
        copy_file "$ROOT/external/ffmpeg/upstream/COPYING.LGPLv2.1" "$destination/LICENSES/FFmpeg-LGPL-2.1.txt"
    fi
    "${PYTHON:-python3}" "$ROOT/examples/firststeps/build-demo.py" "$destination"
    for example in constant arithmetic; do
        copy_file "$ROOT/examples/firststeps/$example.as" "$destination/$example.as"
    done
    "${PYTHON:-python3}" "$ROOT/flashVM/scripts/build_player_movies.py" --output "$base/generated-player"
    for example in animation_audio wheel_cursor frame_capture; do
        copy_tree "$base/generated-player/$example" "$destination/examples/player/$example"
    done
    copy_tree "$ROOT/examples/firststeps/video" "$destination/examples/video"
    if [[ -n "${FFMPEG:-}" ]] && command -v "$FFMPEG" >/dev/null 2>&1; then
        bash "$ROOT/examples/firststeps/video/build.sh" "$destination/examples/video"
    else
        printf '%s\n' 'No explicit FFMPEG encoder: video examples are supplied as source recipes.' >&2
    fi
    cat >"$destination/README-FIRSTSTEPS.md" <<EOF
# FlashVM: $graphics / $display

Console example: ./flashvm-console constant.swf   (expected trace: 123)
Console example: ./flashvm-console arithmetic.swf (expected trace: 42)
Windows: use flashvm.exe. The corresponding commented AS sources are alongside.

With display=SDL2, flashvm is the real native player: use ./run-demo.sh or
./flashvm examples/player/animation_audio/02-input-audio.swf. The separate
flashvm-console command is the bounded action-only runner.
The configured raster and presentation keys are $graphics / $display.
HEADLESS packages contain the console SWF runner. The SDL3_GPU, CLUTTER3D and FB variants
contain a native demo and the separate console SWF runner. Public headers are
provided for host embedding.

## Graphics, input and sound

With the optional native player installed, run:
./flashvm_player --no-jit --stats examples/player/animation_audio/02-input-audio.swf

Arrows move the blue box; Space stretches it; the pink marker follows the mouse;
clicks move the yellow marker. Click the window to give keyboard focus. The movie
also exercises PCM/ADPCM event sounds. 01 is animation/audio without required
input; 03 checks StopSounds. --mute allows visual/input checks without sound output.
The fully commented input_equivalent.as and audio-timeline.txt explain the actions.
wheel_cursor demonstrates wheel/cursor events; frame_capture demonstrates drawing.

## Video compatibility fixtures

examples/video contains genuine SWF6 Sorenson Spark video, including a video+MP3
variant. Current FlashVM does not implement DefineVideoStream/VideoFrame playback.
Read examples/video/README.md; a successful load or blank window is not video acceptance.
EOF
    case "$display" in
        SDL3_GPU)
            cat >>"$destination/README-FIRSTSTEPS.md" <<'EOF'

## SDL3 GPU

Run `./flashvm_example_sdl3_gpu` to move and scale a retained MovieClip.
Use `--smoke` to verify texture reuse and pixel blending on the selected GPU driver.
EOF
            ;;
        CLUTTER3D)
            cat >>"$destination/README-FIRSTSTEPS.md" <<'EOF'

## Clutter3D

Run `./flashvm_example_clutter3d_layers` for the retained MovieClip desktop,
or `./flashvm_example_clutter3d` for the native input demo. The host needs a
working display and the runtime dependencies of the selected Clutter/Cogl SDK.
[Clutter3D layers](https://github.com/bhgv/flashVM/blob/master/flashVM/examples/frontends/clutter3d/LAYERS.md)
EOF
            ;;
        FB)
            cat >>"$destination/README-FIRSTSTEPS.md" <<'EOF'

## Linux framebuffer

Run `./flashvm_example_linux_fb --fb /dev/fb0 --evdev /dev/input/eventN` on a
Linux console with access to the named devices. For mousedev use
`--mouse /dev/input/mouse0` or `--mouse /dev/mouse` if that node exists and
provides the supported three-byte stream. Select one input source.
[Linux framebuffer demo](https://github.com/bhgv/flashVM/blob/master/flashVM/examples/frontends/linux_fb/README.md)
EOF
            ;;
    esac

    libraries "$base" "$destination"
    notices "$destination" "$source"
    printf 'component=vm\nbuild=%s\nconfiguration=%s\n' "$base" "$CONFIG" >"$destination/PACKAGE.txt"
    if grep -q '^FVM_ENABLE_STYXRPC:BOOL=ON$' "$base/CMakeCache.txt"; then
        install_styx_player "$base" "$destination" "$variant" "$profile"
    fi
    printf 'Installed vm -> %s\n' "$destination"
}
