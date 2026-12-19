# Copyright (c) 2026 bhgv
# EN: Save preferences in the same workspace that owns documents and recent files.
# RU: Сохранять настройки в рабочей области документов и списка недавних файлов.

AppearanceStore: con "/.flashvm-as3-appearance";

DesktopAppearance: adt {
    theme, size: int; # Accepted slate/ink and font size / принятые тема и кегль.
    pending: int; # Acknowledgement queued for the committed view / ответ для подтверждённого снимка.
    warning: string; # Write failure shown in the view / ошибка записи для показа.
};

readappearance(desktop: ref DesktopState, paired: int): ref DesktopAppearance
{
    value := ref DesktopAppearance(0, 0, paired, "");
    if (paired) {
        (status, data) := desktop.files->read(desktop.sys, AppearanceStore, 5);
        if (status == Idefileops->Ok) {
            (count, pieces) := desktop.sys->tokenize(data, " ");
            if (count == 2 && (hd pieces == "0" || hd pieces == "1")) {
                size := hd tl pieces;
                if (size == "0" || size == "12" || size == "16" || size == "20") {
                    value.theme = int hd pieces;
                    value.size = int size;
                }
            }
        }
    }
    return value;
}

# EN: Adopt the setting only after the workspace accepted the complete record.
# RU: Принять настройку после записи полной записи в рабочую область.
changeappearance(desktop: ref DesktopState, command: int)
{
    value := desktop.appearance;
    value.warning = "";
    value.pending = 1;
    theme := value.theme;
    size := value.size;
    case command {
    1 or 2 =>
        theme = command-1;
    3 =>
        size = 0;
    4 =>
        size = 12;
    5 =>
        size = 16;
    6 =>
        size = 20;
    * =>
        return;
    }
    if (theme == value.theme && size == value.size) {
        return;
    }
    if (desktop.files->write(desktop.sys, AppearanceStore, string theme + " " + string size) == Idefileops->Ok) {
        value.theme = theme;
        value.size = size;
    } else {
        value.warning = "Cannot save the desktop appearance in this workspace.";
    }
}

publishappearance(desktop: ref DesktopState)
{
    value := desktop.appearance;
    if (value.pending) {
        send(desktop.codec, desktop.output, Idedesktop->DesktopAppearanceView, desktop.view.ticket,
             value.theme, value.size, value.warning);
        value.pending = 0;
    }
}
