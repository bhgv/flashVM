# ActionScript 3 с нуля на FlashVM

[English](README.md) · [Руководство IDE](../README.ru.md) · [Первые шаги](../../../README-FIRSTSTEPS.md)

Если вы никогда не писали на AS3, начните с одной строчки в журнале.
По ходу курса соберёте интерактивную шкалу и доведёте её от исходника
до окна на компьютере и учебного APK. Проходите уроки по порядку.
После каждого упражнения сверьте результат с описанным поведением.
В IDE они находятся в **Справка → Уроки → Курс ActionScript 3**.

| Урок | Пример | Справка |
| --- | --- | --- |
| [Первый запуск](../../tutorials/as3-course-first.ru.md) | — | [Подробнее](../README.ru.md) |
| [Переменные и условия](../../tutorials/as3-course-values.ru.md) | [`Hello.as3`](Hello.as3) | [Подробнее](../../../compiler/as3/README.ru.md) |
| [Функции и циклы](../../tutorials/as3-course-functions.ru.md) | [`Steps.as3`](Steps.as3) | [Подробнее](../../COMPILER-SERVICE.ru.md) |
| [Классы и события](../../tutorials/as3-course-objects.ru.md) | [`ProgressDemo.as3`](ProgressDemo.as3) | [Подробнее](../../dis/examples/as3-inheritance/README.ru.md) |
| [Отладка](../../tutorials/as3-course-debug.ru.md) | [`ProgressDemo.as3`](ProgressDemo.as3) | [Подробнее](../README.ru.md) |
| [Настольная сборка](../../tutorials/as3-course-desktop.ru.md) | [`build.b`](build.b) | [Подробнее](../../../flashVM/README.ru.md) |
| [APK и проверка телефона](../../tutorials/as3-course-android.ru.md) | [`ProgressDemo.as3`](ProgressDemo.as3) | [Подробнее](../../../flashVM/frontend/android/README.md) |
| [Итоговый проект](../../tutorials/as3-course-practice.ru.md) | — | [Подробнее](../../../flashVM/doc/SWF9_COMPLETION.ru.md) |

Откройте в IDE `model/nextStep.as3` вместе с `ProgressDemo.as3`. [Исходник модели](model/nextStep.as3)

## Собрать примеры в Linux

Сначала соберите парную IDE со штатным компилятором по
[инструкции первого запуска](../../../README-FIRSTSTEPS.md).
Команды ниже выполняются из корня репозитория после
`./build-workspace.sh --projects desktop-ide` со стандартными путями.
Они копируют исходники в новый каталог. Там появятся три новых SWF.

```sh
runtime="$(pwd)/build/workspace/disvm-runtime"
course="$(mktemp -d)"
cp ide/as3/course/*.as3 "$runtime"/*.dis "$course/"
cp -R ide/as3/course/model "$course/"
"$runtime/own-limbo/limbo_dis" -I"$runtime/include/limbo" \
  -o "$course/course.dis" "$PWD/ide/as3/course/build.b"
(cd "$course" && "$runtime/disvm" --native-spawn --no-jit course.dis)
printf '%s\n' "$course"
```

Команда `--no-jit` выше выбирает режим DisVM на этапе сборки. Режим
проигрывания указывается отдельно в FlashVM. Для настольного прогона используйте
SDL-плеер из сборки. Например, запустите
`build/workspace/vm/frontend/flashvm_player --no-jit "$course/ProgressDemo.swf"`.
Повторите в режиме `--jit`. Для учебных текстовых примеров проще смотреть
`trace` под Test Movie в IDE. Hello выводит 32.5, Steps выводит 2, затем около 0.6667.

В Windows и macOS используйте нативный плеер для соответствующей ОС, если
он доступен. Инструкции приведены в [описании сборок плеера](../../../flashVM/doc/PLAYER_TEST_BUILDS.ru.md).
У примеров единый формат SWF. Локальные прогоны этого курса выполнены в Linux.

## Упаковать тот же SWF на Android

Выполните [инструкцию Android ARM64](../../../flashVM/frontend/android/README.md)
до сборки библиотеки через NDK и подготовки тестовой подписи. К приведённой
там команде `build_apk.py` добавьте `--course-movie "$course/ProgressDemo.swf"`.
Выберите отдельное имя APK. После установки через ADB меню покажет
`as3-course.swf` в двух режимах. Для обновлений используйте тот же тестовый
ключ. Проверки устройства перечислены в уроке Android.

## Справка после итогового проекта

- Возьмите пример, где [класс документа переопределяет метод базового класса](../../dis/examples/as3-inheritance/README.ru.md). Сначала предскажите результат вызова через базовый тип. Затем добавьте вторую реализацию интерфейса и подставьте её в тот же вызывающий код.
- Чтобы перенести часть сценария из конструктора на таймлайн, откройте [пример плана SWLP](../../../flashVM/tests/fixtures/avm2/project/StatefulDocument.swlp) и прочтите раздел о проектах. Номер кадра в `addFrameScript` отсчитывается от нуля, а в `gotoAndStop(1)` от единицы. [Сервис компилятора](../../COMPILER-SERVICE.ru.md#проекты-as3)
- Проверьте стоимость перерисовки по счётчикам плеера с `--stats`. На одном и том же SWF сравните интерпретатор и JIT, число кадров и задержку ввода. Начните с удаления лишней работы из обработчиков кадров. Затем изучите рабочие потоки проекта и правила владения данными. [Асинхронные задачи FlashVM](../../../flashVM/doc/ASINC_RUN.ru.md)
