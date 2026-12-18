# Dis IDE AS3 presentation

[Русский](README.ru.md)

`DesktopView.as` starts the incremental presentation port. It draws a
background and a panel in SWF 9. The editor, windows and input handlers
remain in the [AS2 presentation](../as2/). Both launch modes use the same
`desktop-paired.dis` bootstrap and Limbo modules.

From the repository root, set the installed DesktopIDE directory, the Flex SDK,
and `PLAYERGLOBAL_HOME` containing `9.0/playerglobal.swc`. Use a new directory
for AS3 assets. Skip the original movie and its SWD symbols when copying assets.

```sh
as2=/path/to/desktop-ide
as3=/path/to/new/desktop-ide-as3
export FLEX_HOME=/path/to/flex-sdk
export PLAYERGLOBAL_HOME=/path/to/playerglobal

mkdir -p "$as3"
for asset in "$as2"/*; do
    case "${asset##*/}" in
        desktop-view.swf|desktop-view.swd) continue ;;
    esac
    cp -a "$asset" "$as3/"
done
python3 ide/build_as3_view.py "$as3/desktop-view.swf" --mxmlc "$FLEX_HOME/bin/mxmlc"

"$as2/run-desktop-ide.sh"                   # Full AS2 IDE
"$as2/run-desktop-ide.sh" --assets "$as3"   # AS3 preview
```
