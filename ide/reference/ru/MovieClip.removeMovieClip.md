# MovieClip.removeMovieClip

[English](../en/MovieClip.removeMovieClip.md)

Отсоединяет клип от списка отображения родителя и останавливает его. Используйте для удаления клипов, созданных скриптом.

## Синтаксис

```actionscript
clip.removeMovieClip():Void
```

## Результат и ошибки

Без возвращаемого значения. Ссылки по текущему имени и глубине удаляются у родителя, если указывают на этот объект. Другие ссылки скрипта могут удерживать клип. Нативный метод FlashVM принимает и глубины таймлайна. Сценарий кадра затем может разместить экземпляр снова.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Проверьте результат в Output. В журнале появится `undefined`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.removeMovieClip();
trace(_root.getInstanceAtDepth(10));
```

[MovieClip](MovieClip.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [MovieClip.createEmptyMovieClip](MovieClip.createEmptyMovieClip.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_REMOVAL_ATOMICITY.md) · [Реализация](../../../flashVM/src/standard/movieclip_remove.cpp#L13) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#removeMovieClip%28%29)
