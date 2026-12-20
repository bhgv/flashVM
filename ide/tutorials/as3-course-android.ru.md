# Учебный APK на Android

![ProgressDemo.swf → APK · arm64 → adb](images/as3-course-android.svg)

Сначала проверьте ProgressDemo на компьютере. Под Android ARM64 собирается нативный хост FlashVM/SDL2. Упаковщик проекта добавляет готовый ProgressDemo.swf в APK параметром `--course-movie`. Подготовьте NDK, JDK и Build Tools по инструкции Android-плеера. Для локального теста используйте отдельное тестовое хранилище ключей.

Установите APK через `adb install -r ПУТЬ.apk`. В меню выберите as3-course.swf и режим Interpreter. Тапайте по тёмной области, проверьте пять шагов и сброс, нажмите Home и вернитесь, закройте фильм через Back. Повторите в режиме JIT. При сбое соберите logcat и запишите модель телефона, ABI и режим.

**Практика.** Поменяйте цвет полоски, пересоберите SWF и APK с тем же тестовым ключом, затем проверьте обновление. Учебный APK предназначен для локального теста. Публикация потребует отдельной конфигурации приложения и выпуска.

[AS3 course](../as3/course/README.ru.md) · [Справка](../../flashVM/frontend/android/README.md) · [`ProgressDemo.as3`](../as3/course/ProgressDemo.as3)
