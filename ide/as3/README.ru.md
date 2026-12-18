# Интерфейс Dis IDE на AS3

[English](README.md)

`DesktopView.as` — начальный экран для поэтапного переноса интерфейса.
Он рисует фон и панель в SWF 9. Редактор, окна и обработчики ввода пока
работают в [интерфейсе AS2](../as2/). Оба варианта используют один загрузчик
`desktop-paired.dis` и комплект модулей Limbo.

Из корня репозитория укажите каталог установленного DesktopIDE, Flex SDK
и каталог `PLAYERGLOBAL_HOME`, содержащий `9.0/playerglobal.swc`.
Подготовьте новый каталог ресурсов для AS3. Пропустите исходный SWF и его
таблицу символов SWD при копировании.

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

"$as2/run-desktop-ide.sh"                   # Полная IDE на AS2
"$as2/run-desktop-ide.sh" --assets "$as3"   # Начальный экран AS3
```
