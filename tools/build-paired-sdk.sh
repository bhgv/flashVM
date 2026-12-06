# Copyright (c) 2026 bhgv
# EN: Build the hosted Styx SDKs shared by ordinary FlashVM and DisVM.
# RU: Собрать хостовые SDK Styx, общие для штатных FlashVM и DisVM.


# EN: Configure source in its build directory using CMake 3.10 syntax.
# RU: Настроить исходники в каталоге сборки в синтаксисе CMake 3.10.
configure_paired_project() {
    local source=$1 directory=$2
    shift 2
    mkdir -p "$directory" && (cd "$directory" && "$cmake" "$source" "$@")
}


# EN: Install the hosted RPC libraries into the caller's styx_sdk prefix.
# RU: Установить хостовые библиотеки RPC в заданный вызывающим styx_sdk.
build_flashvm_styx_sdk() {
    local build component source
    local options=()
    for component in styx libunibus styxrpc; do
        build="$build_root/paired-$component"
        source="$ROOT/lib/$component"
        options=()
        if [[ "$component" == styxrpc ]]; then
            options+=(-DSTYXRPC_HOSTED=ON)
        fi
        configure_paired_project "$source" "$build" "-DCMAKE_BUILD_TYPE=$config" -DBUILD_TESTING=OFF \
            "-DCMAKE_PREFIX_PATH=$styx_sdk" "-DCMAKE_INSTALL_PREFIX=$styx_sdk" "${options[@]}"
        "$cmake" --build "$build" --config "$config" --target install -- "-j$jobs"
    done
}


# EN: Build the ordinary DisVM terminal and VFS link dependencies.
# RU: Собрать зависимости терминала и VFS для штатного DisVM.
build_disvm_styx_sdk() {
    configure_paired_project "$ROOT/disVM/native" "$build_root/paired-native" "-DCMAKE_BUILD_TYPE=$config" \
        "-DINFERNO_HOST_SUPPORT=$ROOT/tools/limbo-bootstrap" "-DINFERNO_VFS_SUPPORT=$ROOT"
    "$cmake" --build "$build_root/paired-native" --config "$config" --target terminal-ordered-files -- "-j$jobs"
}
