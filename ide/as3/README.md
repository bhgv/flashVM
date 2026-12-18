# Dis IDE AS3 presentation

[Русский](README.ru.md)

`DesktopView.as3` starts the incremental presentation port. It draws a
background and a panel in SWF 9. The editor, windows and input handlers
remain in the [AS2 presentation](../as2/). Both launch modes use the same
`desktop-paired.dis` bootstrap and Limbo modules.

Build DisVM with the native compiler service. The build places
`desktop-as3-build.dis` beside `disvm`. The service compiles AS3 to ABC
through FIR and links the movie with SWL. The `DesktopView.swlp` plan
specifies one frame at 24 fps. SWL sets the stage to 1000 × 600.

From the repository root, set the installed DesktopIDE directory. Copy its
assets into a new directory, skipping the original movie and its SWD symbols.

```sh
./build-workspace.sh --projects disvm-runtime --no-install --no-player
as2=/path/to/desktop-ide
as3=/path/to/new/desktop-ide-as3
disvm="$PWD/build/workspace/disvm-runtime/disvm"

mkdir -p "$as3"
for asset in "$as2"/*; do
    case "${asset##*/}" in
        desktop-view.swf|desktop-view.swd) continue ;;
    esac
    cp -a "$asset" "$as3/"
done
python3 ide/build_as3_view.py "$as3/desktop-view.swf" --disvm "$disvm"

"$as2/run-desktop-ide.sh"                   # Full AS2 IDE
"$as2/run-desktop-ide.sh" --assets "$as3"   # AS3 preview
```
