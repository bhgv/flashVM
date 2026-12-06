# TextFormat

[English](../en/TextFormat.md)

Объект формата задаёт шрифт, оформление символов и параметры абзацев. Один формат можно применять к нескольким полям. Для существующего текста используется [setTextFormat](TextField.setTextFormat.md), для последующего ввода — [setNewTextFormat](TextField.setNewTextFormat.md).

![Формат существующего и будущего текста](../images/text-format.svg)

## Синтаксис

```actionscript
new TextFormat([font], [size], [color], [bold], [italic], [underline],
               [url], [target], [align], [leftMargin], [rightMargin],
               [indent], [leading]);
```

## Параметры конструктора

Все тринадцать аргументов необязательны. У пропущенного параметра начальное значение `null`. Для отдельного свойства `kerning` FlashVM устанавливает `false`. При применении формата значение `null` сохраняет прежнюю настройку текстового поля.

- [font](TextFormat.font.md) — Имя семейства, зарегистрированного или встроенного в текущий контекст.
- [size](TextFormat.size.md) — Размер шрифта в пикселях. FlashVM принимает значения от 1 до 4096.
- [color](TextFormat.color.md) — Целое число RGB от `0x000000` до `0xFFFFFF`, без альфа-канала.
- [bold](TextFormat.bold.md), [italic](TextFormat.italic.md), [underline](TextFormat.underline.md) — Логические значения. Первые два выбирают зарегистрированное начертание. Подчёркивание рисуется отдельно.
- [url](TextFormat.url.md), [target](TextFormat.target.md) — Адрес ссылки и целевое окно в классическом Flash. FlashVM хранит оба свойства. Применение активной ссылки к однородному формату поля сообщает, что операция не поддерживается.
- [align](TextFormat.align.md) — `"left"`, `"center"` или `"right"`. Значение `"justify"` появилось во Flash Player 8 и зависит от профиля текста FlashVM.
- [leftMargin](TextFormat.leftMargin.md), [rightMargin](TextFormat.rightMargin.md), [indent](TextFormat.indent.md) — Отступы абзаца и первой строки в пикселях.
- [leading](TextFormat.leading.md) — Добавочное расстояние в пикселях между базовыми линиями. Итоговый шаг должен быть положительным.

## Результат и ошибки

Возвращается изменяемый объект формата. Поле копирует применённые настройки. Чтобы более позднее изменение формата отразилось на тексте, примените его снова. Отсутствие нужного начертания может привести к ошибке при измерении или применении. Перед выбором размеров поля можно [измерить текст](TextFormat.getTextExtent.md).

## Доступность

- Flash Player 6–8 в диапазоне справочника AVM1. Во Flash Player 8 появились `kerning`, `letterSpacing` и выравнивание по ширине.
- FlashVM с текстовой библиотекой и зарегистрированным либо встроенным шрифтом. Текущая реализация доступна в автономном и парном плеере. DisVM необязательна. [Текстовая библиотека FlashVM](../../../flashVM/doc/STANDARD_TEXT.ru.md)
- У `flash.text.TextFormat` для AS3 отдельное объявление в профиле редактирования IDE.

## Пример

Запустите сцену в SWF с зарегистрированным шрифтом. Код создаёт поле, задаёт синий цвет и размер 18 пикселей, затем измеряет ширину текста.

```actionscript
var label = this.createTextField("titleField", 1, 16, 20, 320, 55);
label.text = "Documentation";
var style = new TextFormat();
style.size = 18;
style.color = 0x174C69;
label.setTextFormat(style);
trace(style.getTextExtent(label.text).width);
```

Сцена покажет оформленную надпись. В Trace появится её ширина в пикселях с учётом шейпинга.

[Работа с текстом в учебнике Learning ActionScript 2.0 in Flash](https://open-flash.github.io/mirrors/learning-as2.pdf#page=393)
