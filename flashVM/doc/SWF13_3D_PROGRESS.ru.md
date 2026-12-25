# Ход работ по SWF 10–24

[English](SWF13_3D_PROGRESS.md) · [Роадмап R01–R25](SWF13_3D_ROADMAP.ru.md)

## 0.2494 — первый аудит и допуск версий

База: master 2fc97b47e8679bb49da50e1f94a81cd20dce3b7f.

| Серия | Статус | Доказательства / остаток |
| --- | --- | --- |
| R01 | В работе | Первая сборка Linux x86-64 Release с player-jit выявила устаревшие вызовы декодера фигур в тестах после добавления аргумента версии SWF. Передаётся исходная версия SWF 8, чтобы сохранить тесты зарезервированных битов. Полный baseline, другие ABI и физические устройства ещё требуют проверки. |
| R02 | В работе | SWF 10 с AVM2 допускает прежний проверяемый профиль ABC и тегов без обязательного флага winding в Shape4. Допуск AVM1 сохранён. Будущие версии контейнера отклоняются до распаковки. Версионные каталоги Player 10.0/10.1, ограничения API домена и межверсионные библиотеки остаются открытыми. |
| R03–R25 | Открыты | См. роадмап. Полная совместимость SWF 10, SWF 13, Stage3D и Player 13 не заявляется. |

[Парсер SWF](../src/swf/parser.cpp) разделяет допуск AVM1 и AVM2.
Проверка ABC и тегов сохраняется: одна смена номера заголовка не означает
поддержку новых возможностей. [Тест ABC](../tests/avm2_abc.cpp) проверяет
SWF 9 и 10 в FWS/CWS, отдельный фильм, замену, неверный ABC и лимит
инструкций. [Скалярный тест](../tests/avm2_scalar.cpp) проверяет по 86
значений trace для каждой версии, неверные методы, неподдерживаемые будущие
версии и статистику входов JIT. На Linux x86-64 он прошёл в интерпретаторе
и реальном машинном коде JIT без fallback.
[Тест AVM1](../tests/swf_movieclip_timeline.cpp) подтверждает сохранение
запрета обычного SWF 10 с AVM1.

Воспроизведение из корня репозитория (CMake и Ninja):

```sh
cmake -S flashVM -B build-r02 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-r02 --parallel 8 --target \
  flashvm_tests_avm2_scalar flashvm_tests_avm2_abc \
  flashvm_tests_swf_movieclip_timeline flashvm_tests_swf_bitmap_allocation \
  flashvm_tests_swf_shape4_errors
ctest --test-dir build-r02 -R '^flashvm_tests_(avm2_scalar|avm2_abc|swf_movieclip_timeline|swf_bitmap_allocation|swf_shape4_errors)$' --output-on-failure
```

Все пять выбранных тестов прошли. Дополнительно собраны и успешно
пройдены все 30 изменённых тестовых программ, включая четыре из
первого прогона (31 уникальная программа с учётом AVM1 timeline).
Обнаружены устаревшие якоря документации из предшествующих изменений;
не связанное с этой серией массовое обновление оставлено отдельной задачей. Эта headless-сборка не включает кодеки
изображений, медиа и шрифты; она не заменяет проверку физических устройств/GPU.
