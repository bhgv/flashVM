# Интерфейс Dis IDE на AS3

[English](README.md)

`DesktopView.as3` — начальный экран для поэтапного переноса интерфейса.
Он рисует фон и панель в SWF 9. Редактор, окна и обработчики ввода пока
работают в [интерфейсе AS2](../as2/). Оба варианта используют один загрузчик
`desktop-paired.dis` и комплект модулей Limbo.

Соберите DisVM со штатным сервисом компиляции. Служебный модуль
`desktop-as3-build.dis` появится рядом с `disvm`. Сервис компилирует
AS3 в ABC через FIR и связывает фильм через SWL. План `DesktopView.swlp`
задаёт один кадр при 24 кадрах/с. SWL создаёт сцену размером 1000 × 600.

Из корня репозитория укажите каталог установленного DesktopIDE. В новый
каталог ресурсов скопируйте всё за исключением исходного SWF и его
таблицы символов SWD.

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

"$as2/run-desktop-ide.sh"                   # Полная IDE на AS2
"$as2/run-desktop-ide.sh" --assets "$as3"   # Начальный экран AS3
```
