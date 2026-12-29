# SWF30 и Flash Player 19 (R31)

[English](SWF30_SUBSET.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) ·
[SWF29](SWF29_SUBSET.ru.md) · [Профили API](AVM2_API_PROFILE.ru.md)

<a id="targets"></a>
## v0.2843 — SWF30 и методы коллекций FP19

AUTO выбирает FP19 (1900) для SWF30. Явный [профиль FP19](../include/flashvm/avm2_api_profile.h) сохраняет ограничения SWF29. Нативный компилятор AS3, мост Limbo и SWL 0.3.43 поддерживают точную цель. На этом этапе SWF31+ отклоняется. Матрица контейнеров охватывает 23 232 сочетания. Оба режима воспроизводят 216 файлов FWS/CWS/ZWS компилятора.

| Метод | Действие |
| --- | --- |
| `insertAt(index:int, element:T):void` | Вставляет перед указанной позицией, возвращает undefined. Array принимает любое значение, Vector приводит к типу элемента. |
| `removeAt(index:int):T` | Удаляет и возвращает элемент. Пропуск Array даёт undefined. При удалении за пределами Vector возникает RangeError 1125. |

```actionscript
var a:Array = [10, 30];
a.insertAt(-1, 20);           // [10, 20, 30]
var last:* = a.removeAt(-1);  // 30
var v:Vector.<int> = new Vector.<int>();
v.insertAt(0, 12.75);         // сохраняется 12
v.fixed = true;               // теперь removeAt(0) вызывает 1126
```

[Array](../src/avm2/array_members.cpp) использует существующую транзакцию разреженного splice. [Vector](../src/avm2/vector_splice.cpp) учитывает работу до сдвига хвоста и сверяет длину и fixed после приведения типов, в том числе при повторном входе через valueOf. Отрицательные индексы считаются с конца. FlashVM ограничивает позицию вставки ближайшим краем, а удаление за границами Array оставляет массив прежним. Крайние индексы требуют независимой проверки по Player. Для знакового переноса Array не поддерживаются длина и рост сверх 2 147 483 647. Прежнее правило fixed у Vector.splice действует отдельно.

Гостевые тесты проверяют открытые вызовы и AS3, наличие и арность методов, ошибки 1006/1063/1069/1125/1126, разницу между пропуском и явным undefined, циклы ссылок при GC и семь специализаций Vector. Проверены оба порядка корня, три профиля и интерпретатор/нативный JIT. Остались историческая диагностика ошибок GPU и полная проверка совместимости.

[Array](https://airsdk.dev/reference/actionscript/3.0/Array.html) · [Vector](https://airsdk.dev/reference/actionscript/3.0/Vector.html) · [SDK](PLAYERGLOBAL_FP13_20.csv) · [ABC](../tests/avm2_collection_edit.cpp)
