# Интерфейс Dis IDE на AS3

[English](README.md) · [Дорожная карта переноса](ROADMAP.ru.md)

`DesktopView.as3` рисует оболочку рабочего стола и левую панель
в SWF 9. Класс `ToolbarButton.as3` рисует и подсвечивает кнопки
**Files**, **Build** и **Help**. Щелчок открывает или переключает меню.
Повторный щелчок и щелчок по фону закрывают меню. Для подписей используется
шрифт из каталога ресурсов DesktopIDE.

В меню **Files** работают **Open**, **Close** и **Quit**. AS3 передаёт команды
с подтверждённым номером снимка через штатный канал и показывает диалог пути,
когда Limbo возвращает запрос. Можно ввести путь, подтвердить его или
отменить диалог. При открытии обычного окна AS3 рисует его из подтверждённого
снимка. Щелчок по окну переключает фокус, перетаскивание заголовка
перемещает окно. Активное окно показывает исходник, полученный в
отдельной задаче через штатный канал редактора с проверкой поколения
и ревизии. В [варианте AS2](../as2/) доступен полный редактор. Оба варианта
загружает один `desktop-paired.dis`.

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
