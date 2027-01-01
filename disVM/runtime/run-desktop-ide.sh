#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Run the installed Limbo/AS desktop over the local FlashVM StyxRPC daemon.
# RU: Запуск установленной IDE на Limbo/AS через локальный демон FlashVM StyxRPC.
set -eu
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
mode=--jit
document=
assets=$SCRIPT_DIR
# EN: Prefer a complete AS3 sibling even when copied without installer metadata.
# RU: Выбирать полный пакет AS3 даже после переноса без метаданных установки.
modern=$SCRIPT_DIR/../desktop-ide-as3
if [ ! -f "$SCRIPT_DIR/as2-only" ] && [ -s "$modern/desktop-view.swf" ] &&
    [ -s "$modern/desktop-ide.dis" ] && [ -s "$modern/desktop-paired.dis" ]; then
    assets=$modern
fi
document_mode=--document
capture=
window=--window
socket=
external=0
local_pair=0
renderer=
# EN: Inspect this installation without starting either VM or creating files.
# RU: Проверить драйвер этой установки без запуска пары VM и создания файлов.
player=${FLASHVM_STYX_PLAYER:-$SCRIPT_DIR/../flashvm/flashvm_styx_player}
if [ "$#" = 1 ] && [ "$1" = --list-renderers ]; then
    exec "$player" --list-renderers
fi
while [ "$#" -gt 0 ]; do
    case "$1" in
        --jit|--no-jit) mode=$1; shift ;;
        --document|--new) document_mode=$1; document=${2:?missing document path}; shift 2 ;;
        --as2) assets=$SCRIPT_DIR/../desktop-ide; shift ;;
        --as3) assets=$SCRIPT_DIR/../desktop-ide-as3; shift ;;
        --assets) assets=${2:?missing assets path}; shift 2 ;;
        --socket) socket=${2:?missing socket path}; external=1; shift 2 ;;
        --local-pair) local_pair=1; shift ;;
        --renderer)
            case "${2-}" in
                auto|cpu|gles3|gles3-software) ;;
                *) printf '%s\n' 'Expected --renderer auto|cpu|gles3|gles3-software' >&2; exit 2 ;;
            esac
            if [ -n "$renderer" ] && [ "$renderer" != "$2" ]; then
                printf '%s\n' 'Conflicting --renderer arguments.' >&2
                exit 2
            fi
            renderer=$2
            shift 2 ;;
        --capture) capture=${2:?missing capture path}; shift 2 ;;
        --headless) window=; shift ;;
        --help)
            printf '%s\n' 'Usage: run-desktop-ide.sh [--as2 | --as3] [--document PATH | --new PATH] [--jit|--no-jit] [--renderer auto|cpu|gles3|gles3-software] [--headless] [--capture PPM] [--socket PATH | --local-pair] [--assets DIRECTORY]' \
                'AS3 by default. Use --as2 for the legacy desktop. Run --list-renderers for driver details.' \
                'Set DISVM_EXECUTABLE and FLASHVM_STYX_PLAYER to select separate VM installations.'
            exit 0 ;;
        *) printf 'Unknown paired desktop option: %s\n' "$1" >&2; exit 2 ;;
    esac
done

# EN: Resolve an executable before entering the document's working directory.
# RU: Найти исполняемый файл до перехода в рабочую папку документа.
resolve_engine()
{
    engine=$1
    case "$engine" in
        /*) ;;
        */*) engine=$PWD/$engine ;;
        *) engine=$(command -v "$engine") || return 1 ;;
    esac
    if [ ! -f "$engine" ] || [ ! -x "$engine" ]; then
        return 1
    fi
    printf '%s\n' "$engine"
}

disvm=${DISVM_EXECUTABLE:-$SCRIPT_DIR/../disvm-runtime/disvm}
disvm=$(resolve_engine "$disvm") || {
    printf '%s\n' 'Install DisVM beside DesktopIDE or set DISVM_EXECUTABLE.' >&2
    exit 2
}
if [ "$external" = 1 ]; then
    if [ "$local_pair" = 1 ]; then
        printf '%s\n' 'Select either an existing socket or a local pair.' >&2
        exit 2
    fi
    case "$socket" in /*) ;; *) socket=$PWD/$socket ;; esac
    if [ -n "$capture" ] || [ -z "$window" ] || [ -n "$renderer" ]; then
        printf '%s\n' 'Set --renderer, --capture or window mode on the already running FlashVM daemon.' >&2
        exit 2
    fi
else
    player=$(resolve_engine "$player") || {
        printf '%s\n' 'Install the FlashVM Styx player beside DesktopIDE or set FLASHVM_STYX_PLAYER.' >&2
        exit 2
    }
fi
if [ -n "$capture" ]; then
    case "$capture" in /*) ;; *) capture=$PWD/$capture ;; esac
fi
assets=$(CDPATH= cd -- "$assets" && pwd -P)
if [ -n "$document" ]; then
    case "$document" in
        /*) ;;
        *) document=$PWD/$document ;;
    esac
    workspace=$(CDPATH= cd -- "$(dirname -- "$document")" && pwd -P)
    document=/$(basename -- "$document")
    cd -- "$workspace"
fi
FVM_IDE_DIS_EXECUTABLE=$disvm
export FVM_IDE_DIS_EXECUTABLE
# EN: Share private report storage with the two VM processes.
# RU: Передать обоим процессам VM путь к закрытому хранилищу отчётов.
state_root=${XDG_STATE_HOME:-${HOME:+$HOME/.local/state}}
if [ -z "${FVM_IDE_CRASH_DIR:-}" ] && [ -n "$state_root" ]; then
    case "$state_root" in
        /*) FVM_IDE_CRASH_DIR=$state_root/flashvm/ide-crash ;;
    esac
fi
case "${FVM_IDE_CRASH_DIR:-}" in
    /*)
        if (umask 077; mkdir -p -- "$FVM_IDE_CRASH_DIR"); then
            export FVM_IDE_CRASH_DIR
        else
            unset FVM_IDE_CRASH_DIR
        fi
        ;;
    *) unset FVM_IDE_CRASH_DIR ;;
esac

# EN: Save a process loss even when no VM could collect script frames.
# RU: Сохранить сведения о завершении, даже когда VM не успела собрать стек.
record_process_exit()
{
    case "$2" in
        129|130|143) return ;;
    esac
    if [ -z "${FVM_IDE_CRASH_DIR:-}" ] || [ "$2" -le 128 ]; then
        return
    fi
    if report=$(mktemp "$FVM_IDE_CRASH_DIR/.exit.XXXXXXXX"); then
        if printf '%s: terminated by signal %s\nReport time: %s\n' \
            "$1" "$(($2 - 128))" "$(date -u '+%Y-%m-%d %H:%M:%S UTC')" > "$report"; then
            mv -f -- "$report" "$FVM_IDE_CRASH_DIR/exit.txt" || rm -f -- "$report"
        else
            rm -f -- "$report"
        fi
    fi
}

# EN: Replace this process with the selected Dis program and VFS mount.
# RU: Заменить процесс программой Dis с выбранным монтированием.
run_dis()
{
    if [ -n "$document" ]; then
        set -- "$document_mode" "$document"
    else
        set --
    fi
    exec "$disvm" --styx-mount-unix "$socket" \
        --at /rpc --assets "$assets" "$@" -- --native-spawn "$mode" "$assets/desktop-paired.dis"
}
if [ "$external" = 1 ]; then
    run_dis
fi

# EN: Start the packaged peer over a private inherited stream with the same assets and workspace.
# RU: Запустить плеер пакета через унаследованный частный поток с теми же ресурсами и рабочей папкой.
run_pair()
{
    set -- "$mode" ${window:+"$window"}
    if [ -n "$renderer" ]; then
        set -- "$@" --renderer "$renderer"
    fi
    if [ -f "$assets/desktop-view.swd" ]; then
        set -- "$@" --symbols "$assets/desktop-view.swd"
    fi
    if [ -n "$capture" ]; then
        set -- "$@" --capture "$capture"
    fi
    set -- "$@" -- --at /rpc --assets "$assets"
    if [ -n "$document" ]; then
        set -- "$@" "$document_mode" "$document"
    fi
    FVM_IDE_HISTORY=1 exec "$disvm" --styx-local-pair "$player" "$@" -- --native-spawn "$mode" "$assets/desktop-paired.dis"
}
if [ "$local_pair" = 1 ]; then
    run_pair
fi

session=$(mktemp -d "${XDG_RUNTIME_DIR:-${TMPDIR:-/tmp}}/flashvm.XXXXXXXX")
socket=$session/styx
FVM_IDE_SNAPSHOT_SESSION=$session
export FVM_IDE_SNAPSHOT_SESSION
if [ -n "$capture" ]; then
    set -- --capture "$session/final.ppm"
fi
if [ -f "$assets/desktop-view.swd" ]; then
    set -- --symbols "$assets/desktop-view.swd" "$@"
fi
if [ -n "$renderer" ]; then
    set -- "$@" --renderer "$renderer"
fi
daemon=
client=
reaped_dis=
dis_status=0


# EN: Resolve frames for the fatal exit of a launcher-owned VM while its
# binary is still installed. A raw report remains available on any failure.
# RU: Расшифровать кадры аварийного процесса, пока установлен его бинарник.
# При ошибке исходный отчёт остаётся доступен.
symbolize_engine()
{
    case "$4" in
        134|139)
            if [ -n "$2" ] && [ -n "${FVM_IDE_CRASH_DIR:-}" ]; then
                "$player" --symbolize-ide-crash "$1" "$2" "$3" >/dev/null 2>&1 || :
            fi
            ;;
    esac
}

# EN: Check that the Linux PID still names a live child of this launcher.
# RU: Проверить, что PID в Linux всё ещё принадлежит живому дочернему процессу.
engine_running()
{
    [ -n "$1" ] && IFS= read -r engine_stat 2>/dev/null <"/proc/$1/stat" || return 1
    fields=${engine_stat##*) }
    case "$fields" in
        Z\ *|X\ *) return 1 ;;
    esac
    parent=${fields#* }
    [ "${parent%% *}" = "$$" ]
}


# EN: Stop both owned engines together. Give them time to close the shared
# session, then reap either engine that stayed alive without losing the
# initiating crash report.
# RU: Остановить оба дочерних процесса одновременно. Дать им закрыть общую
# сессию, затем завершить и дождаться зависших, сохранив исходный отчёт о сбое.
clean()
{
    trap '' INT TERM HUP USR2
    for pid in "$client" "$daemon"; do
        if engine_running "$pid"; then
            kill -TERM "$pid" 2>/dev/null || :
        fi
    done
    attempt=0
    while [ "$attempt" -lt 40 ]; do
        if ! engine_running "$client" && ! engine_running "$daemon"; then
            break
        fi
        attempt=$((attempt + 1))
        sleep 0.05
    done
    if [ -n "$client" ]; then
        if engine_running "$client"; then
            kill -KILL "$client" 2>/dev/null || :
        fi
        wait "$client" 2>/dev/null || :
    fi
    if [ -n "$daemon" ]; then
        forced=0
        if engine_running "$daemon" && kill -KILL "$daemon" 2>/dev/null; then
            forced=1
        fi
        daemon_status=0
        wait "$daemon" 2>/dev/null || daemon_status=$?
        if [ "$forced" -eq 0 ]; then
            record_process_exit FlashVM "$daemon_status"
            symbolize_engine flashvm "$daemon" "$player" "$daemon_status"
        fi
    fi
    symbolize_engine disvm "$reaped_dis" "$disvm" "$dis_status"
    if [ -f "$session/player.log" ]; then
        cat "$session/player.log"
    fi
    rm -f -- "$session/player.log" "$session/final.ppm" "$session"/snapshot.* "$socket"
    rmdir "$session"
}
# EN: Forward a terminal snapshot request only after each child has armed diagnostics.
# RU: Передать запрос снимка только после подключения диагностики дочерним процессом.
request_snapshot()
{
    snapshot_interrupted=1
    for target in "$daemon" "$client"; do
        if [ -n "$target" ] && [ -f "$session/snapshot.$target" ]; then
            kill -USR2 "$target" 2>/dev/null || :
        fi
    done
}
snapshot_interrupted=0
trap request_snapshot USR2
trap clean 0
trap 'exit 130' INT
trap 'exit 143' TERM HUP
FVM_IDE_HISTORY=1 "$player" --daemon "$socket" "$mode" ${window:+"$window"} "$@" >"$session/player.log" &
daemon=$!
attempt=0
while ! grep -Fqx "styx listening $socket" "$session/player.log"; do
    if ! kill -0 "$daemon" 2>/dev/null || [ "$attempt" -eq 200 ]; then
        printf '%s\n' 'FlashVM did not announce its local Styx socket.' >&2
        exit 1
    fi
    attempt=$((attempt + 1))
    sleep 0.025
done
run_dis &
client=$!
if [ -n "${FVM_IDE_CRASH_DIR:-}" ]; then
    printf 'IDE thread snapshot: kill -USR2 %s\n' "$$" >&2
fi
while :; do
    snapshot_interrupted=0
    status=0
    wait "$client" || status=$?
    if [ "$snapshot_interrupted" -eq 0 ]; then
        break
    fi
done
record_process_exit DisVM "$status"
reaped_dis=$client
dis_status=$status
client=
# The player completes capture and tears down the session on disconnect.
if [ -n "$capture" ] && [ "$status" -eq 0 ]; then
    attempt=0
    while [ ! -f "$session/final.ppm" ] && kill -0 "$daemon" 2>/dev/null && [ "$attempt" -lt 200 ]; do
        attempt=$((attempt + 1))
        sleep 0.025
    done
    if [ ! -f "$session/final.ppm" ]; then
        printf '%s\n' 'FlashVM did not write the final capture.' >&2
        status=1
    else
        mv -f -- "$session/final.ppm" "$capture" || status=$?
    fi
fi
exit "$status"
