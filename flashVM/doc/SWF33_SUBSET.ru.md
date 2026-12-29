# SWF33 и Flash Player 22 (R34)

[English](SWF33_SUBSET.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) ·
[SWF32](SWF32_SUBSET.ru.md) · [Профили API](AVM2_API_PROFILE.ru.md)

<a id="targets"></a>
## v0.2846 — SWF32–33, память GPU и восстановление Loader

AUTO выбирает FP22 (2200) для SWF33. В SWL 0.3.46, компиляторе C99 на
Coco/R, плеере и селекторе IDE Dis доступны точные цели SWF32 и SWF33.
Матрица охватывает 33 750 сочетаний независимых планов. В обоих режимах
проверены 252 фильма компилятора и 71/50 файлов линкера с ZWS и без него.
[Тест общей ByteArray](../tests/avm2_shared_byte_array.cpp) вызывает из
гостя Loader.loadBytes для SWF18, 31, 32 и 33. Он меняет общий заголовок
после постановки в очередь, запускает GC, загружает усечённый фильм,
проверяет пустое содержимое и восстанавливает тот же Loader.

[Сверка SDK](PLAYERGLOBAL_FP20_30.csv) · [источник SDK](https://github.com/nexussays/playerglobal)
· [скрипт](../scripts/check_playerglobal_delta.py).
В локальных каталогах 20.0–30.0 должен лежать playerglobal.swc.
Для регистрации `flashvm_playerglobal_delta_late` включите тесты и задайте
`-DFVM_PLAYERGLOBAL_LATE_ROOT=/path/to/playerglobal` или выполните

```sh
python3 -B flashVM/scripts/check_playerglobal_delta.py --series 20-30 --root /path/to/playerglobal --members build/flashvm_player9_members
```

Для FP22 найдено 56 добавлений и 11 удалений. В flash.* добавлены два
метода AVSegmentedSource, getPeriodInfoWithTagsAcrossIndexes и
removeByVirtualTimeWithReplacement. Остальные изменения в com.adobe.tvsdk.
Сверены имена, виды, публичные пространства имён и доступные скалярные
литералы. Сигнатуры и поведение требуют отдельных проверок. Остаются
AVLoader, потоковые сервисы и сверка с историческим плагином.
HTMLLoader AIR и установщики рассматриваются отдельно.
