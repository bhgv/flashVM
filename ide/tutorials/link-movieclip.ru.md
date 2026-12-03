# Задать ID для attachMovie

[English](link-movieclip.md) · [Все уроки](README.ru.md)

Выберите MovieClip во вкладке **Library** и откройте поле **ID**.

![Значение поля ID передаётся первым аргументом attachMovie](images/link-movieclip.svg)

1. Введите свободный ID, например `BadgeLink`, и нажмите Enter. Регистр букв учитывается.
2. В скрипте кадра наберите `var badge = this.attachMovie("BadgeLink", "badge", this.getNextHighestDepth());`.
3. Запустите **Test** или экспортируйте SWF. Новый экземпляр получит имя `badge` и выполнит собственный скрипт.

[Добавить код к кадру](edit-frame-as2.ru.md) · [Справка по ID MovieClip](../MOVIECLIP-AUTHORING.ru.md)
