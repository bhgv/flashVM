#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Start the installed paired IDE from build-menu entry 8.
# RU: Запустить установленную парную IDE из пункта 8 меню сборки.
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
destination=$root/out
if [ "${1-}" = --out ]; then
    destination=${2:?укажите каталог установки после --out}
    shift 2
fi
if [ "${1-}" = --help ]; then
    printf '%s\n' 'Usage: ./8.sh [--out DIR] [--as2 | --as3] [--document PATH | --new PATH] [--jit | --no-jit] [--renderer auto|cpu|gles3|gles3-software] [--headless] [--capture PPM] [--socket PATH]'
    printf '%s\n' 'AS3 by default / По умолчанию AS3. Для AS2 укажите --as2.'
    printf '%s\n' './8.sh --list-renderers   Check the 3D driver / Проверить драйвер 3D'
    exit 0
fi

case "$destination" in
    /*) ;;
    *) destination=$PWD/$destination ;;
esac
launcher=$destination/desktop-ide/run-desktop-ide.sh
if [ ! -f "$launcher" ]; then
    launcher=$destination/desktop-ide-as3/run-desktop-ide.sh
fi
if [ ! -f "$launcher" ]; then
    printf 'Готовый запуск пункта 8 ожидается в %s\n' "$launcher" >&2
    exit 1
fi
exec /bin/sh "$launcher" "$@"
