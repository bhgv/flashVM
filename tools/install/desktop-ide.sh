# Copyright (c) 2026 bhgv
# EN: Install the bytecode and resources for the ordinary VM packages.
# RU: Установить байткод и ресурсы приложения для штатных пакетов VM.


# EN: Install compiled modules and resources into destination for one presentation.
# The sibling VM packages are independently replaceable and own their binaries.
# RU: Установить модули из base и ресурсы одного представления в destination.
# Исполняемые файлы находятся в соседних, независимо обновляемых пакетах VM.
install_desktop_ide() {
    local base=$1 destination=$2 presentation=$3 module
    [[ -f "$base/desktop-paired.dis" ]] || fail "Missing DesktopIDE entry module: $base/desktop-paired.dis"
    for module in "$base"/*.dis "$base"/*.sbl; do
        copy_file "$module" "$destination/$(basename -- "$module")"
    done
    copy_tree "$base/shell" "$destination/shell"
    if [[ -d "$base/widgets" ]]; then
        for module in "$base/widgets"/*.swf; do
            copy_file "$module" "$destination/widgets/$(basename -- "$module")"
        done
    fi
    copy_file "$base/fonts/default.ttf" "$destination/fonts/default.ttf"
    copy_file "$ROOT/ide/assets/fonts/OFL.txt" "$destination/fonts/OFL.txt"
    copy_file "$ROOT/ide/assets/fonts/SOURCE.json" "$destination/fonts/SOURCE.json"
    copy_file "$ROOT/ide/assets/fonts/OFL.txt" "$destination/LICENSES/Noto-OFL.txt"
    "${PYTHON:-python3}" "$ROOT/ide/build_desktop_help.py" "$destination/help" --install "$base/help-volumes"
    copy_file "$ROOT/disVM/runtime/run-desktop-ide.sh" "$destination/run-desktop-ide.sh" 755
    copy_file "$ROOT/ide/DESKTOP-PAIRED.md" "$destination/DESKTOP-PAIRED.md"
    copy_file "$ROOT/ide/DESKTOP-PAIRED.ru.md" "$destination/DESKTOP-PAIRED.ru.md"
    copy_file "$ROOT/ide/ENTRYPOINTS.md" "$destination/ENTRYPOINTS.md"
    copy_file "$ROOT/ide/assets/desktop-v0.1719.png" "$destination/assets/desktop-v0.1719.png"
    copy_file "$ROOT/ide/assets/desktop-v0.1677.png" "$destination/DESKTOP-CLIPBOARD.png"
    copy_tree "$ROOT/ide/dis/app" "$destination/source/app"
    if [[ -d "$base/paired-terminal" ]]; then
        copy_tree "$base/paired-terminal" "$destination/examples/paired-terminal"
    fi
    copy_tree "$ROOT/ide/dis/examples/graphical-editor" "$destination/examples/graphical-editor"
    copy_file "$ROOT/compiler/as2/view/README.md" "$destination/docs/as2/VIEW.md"
    copy_file "$ROOT/compiler/as2/view/README.ru.md" "$destination/docs/as2/VIEW.ru.md"
    copy_file "$ROOT/fir/v1/doc/AS_PROPERTIES.md" "$destination/docs/fir/AS_PROPERTIES.md"
    copy_file "$ROOT/fir/v1/doc/AS_PROPERTIES.ru.md" "$destination/docs/fir/AS_PROPERTIES.ru.md"
    for module in "$ROOT/ide/dis/"*.md; do
        copy_file "$module" "$destination/docs/dis/$(basename -- "$module")"
    done
    if [[ "$presentation" == as3 ]]; then
        copy_tree "$ROOT/ide/as3" "$destination/source/as3"
        copy_tree "$ROOT/ide/as3/models" "$destination/models"
        "${PYTHON:-python3}" "$ROOT/ide/as3/models/generate_rigs.py" "$destination/models" --high
        "${PYTHON:-python3}" "$ROOT/ide/build_glb_example.py" "$destination/models/planet.glb"
        "${PYTHON:-python3}" "$ROOT/ide/build_ply_example.py" "$destination/models/balloon.ply"
        printf '%s\n' '# DesktopIDE AS3' './run-desktop-ide.sh --document /path/to/scene.svg' \
            'Use --no-jit to run both interpreters. Install the FlashVM and DisVM packages alongside this directory.' \
            'Pass --as2 to start the sibling AS2 presentation.' >"$destination/README-FIRSTSTEPS.md"
        copy_file "$base/desktop-view-as3.swf" "$destination/desktop-view.swf"
        # EN/RU: Retire any sidecar left by a previous AS2 package copy / убрать прежние символы AS2.
        rm -f -- "$destination/desktop-view.swd"
    else
        copy_tree "$ROOT/ide/as2" "$destination/source/as"
        copy_file "$ROOT/ide/DESKTOP-PAIRED.md" "$destination/README-FIRSTSTEPS.md"
        copy_file "$base/desktop-view.swf" "$destination/desktop-view.swf"
        copy_file "$base/desktop-view.swd" "$destination/desktop-view.swd"
    fi
}
