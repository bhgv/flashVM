# Урок: декодирование блока sampleData на C89

[English](README.md) · [Исходник](main.c) · [Справка функции](../../../doc/FVM_SOUND_SAMPLE_DATA_PCM.ru.md)

Автономный нативный хост может применять то же преобразование binary32, что и оба режима FlashVM, без VM и устройства. Два оригинальных big-endian слова 3E800000 и BE800000 кодируют +0,25 и -0,25. Запросить число кадров и необходимость следующего callback, затем декодировать в два принадлежащих вызывающему signed short. Без выделений и callback.

Из отделяемого компонента flashVM:

```sh
cmake -S . -B build-pcm -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON -DFVM_BUILD_TESTS=ON
cmake --build build-pcm --target flashvm_examples_embedding_sound_sample_data_main
ctest --test-dir build-pcm -R '^flashvm_examples_embedding_sound_sample_data_main$' -V
```

Ожидается: frames=1 left=8192 right=-8192 more=0. Ёмкость измеряется в short, а не байтах. При любом сбое возврат ненулевой. [Справка функции](../../../doc/FVM_SOUND_SAMPLE_DATA_PCM.ru.md) определяет endian, границы, владение и коды результата. Для настоящего воспроизведения нужен отдельный нативный транспорт, выбранный приложением.
