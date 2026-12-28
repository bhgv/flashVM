# modelio_step_profile_enabled

[Русский](modelio_step_profile_enabled.ru.md) · [ModelIO](../README.md) · [Header](../include/modelio/step.h)

```c
int modelio_step_profile_enabled(modelio_step_profile profile);
```

Link `modelio_step`, not the C-only probe library. Pass one enum value
`MODELIO_STEP_AP203`, `MODELIO_STEP_AP203E2`, `MODELIO_STEP_AP214` or
`MODELIO_STEP_AP242`. Returns 1 if that native profile was linked at build
time, otherwise 0 (including invalid values). No allocation, state change,
filesystem, blocking or registry initialization. Thread-safe capability query
for a profile returned by [modelio_step_probe](modelio_step_probe.md). If 0,
[modelio_step_transcode](modelio_step_transcode.md) rejects that profile.
