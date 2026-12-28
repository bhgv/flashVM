# modelio_step_profile_enabled

[English](modelio_step_profile_enabled.md) · [ModelIO](../README.ru.md) · [Заголовок](../include/modelio/step.h)

```c
int modelio_step_profile_enabled(modelio_step_profile profile);
```

Цель `modelio_step`, не автономная C-проверка. `profile` — `MODELIO_STEP_AP203`,
`MODELIO_STEP_AP203E2`, `MODELIO_STEP_AP214` либо `MODELIO_STEP_AP242`.
Возврат 1, если нативный профиль включён в сборку, иначе 0 (включая неверное
значение). Не выделяет память, не меняет состояние, не открывает файлы,
не блокирует и не инициализирует реестр. Независимый от потоков запрос для
профиля из [modelio_step_probe](modelio_step_probe.ru.md); при 0
[modelio_step_transcode](modelio_step_transcode.ru.md) отклоняет профиль.
