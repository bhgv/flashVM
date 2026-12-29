# Профили имён API AVM2 (R02/R09/R10/R11)

[English](AVM2_API_PROFILE.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) ·
[Урок C](../examples/embedding/avm2_api_profile/README.ru.md) ·
[Урок AS3](../examples/actionscript/swf10_api_profile/README.ru.md)

Player 10.0 и 10.1 используют SWF 10, Player 10.2 — SWF 11,
Player 10.3 — SWF 12 (FWS/CWS). Версия исходного контейнера и
запрошенный профиль нативных имён хранятся отдельно в каждом
проверенном плане AVM2, включая независимые фильмы и копии рабочих VM.
Выбор хранится в непрозрачном контексте без изменения ABI 4 и [FVM_Config](../include/flashvm/flashvm.h#L55).

[Контейнер SWF13 ZWS](SWF13_ZWS.ru.md) допускает прежнее подмножество
с профилем FP11.0, включая [ход вывода Socket](AVM2_OUTPUT_PROGRESS.ru.md); каталог ещё неполон.


## Интерфейс C

Подключите [flashvm/avm2_api_profile.h](../include/flashvm/avm2_api_profile.h).

| Запрошенный профиль | SWF 9 | SWF 10 | SWF 11 | SWF 12 | SWF 13 | SWF 14 | SWF 15 | SWF 16 | SWF 17 | SWF 18 | SWF 19 | SWF 20 | SWF 21 | SWF 22 | SWF 23 | SWF 24 | SWF 25 | SWF 26 | SWF 27 | SWF 28 | SWF 29 | SWF 30 | SWF 31 | SWF 32 | SWF 33 | SWF 34 | SWF 35 | SWF 36 | SWF 37 | SWF 38 | SWF 39 | SWF 40 | SWF 41 | SWF 42 | SWF 43 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| [`FVM_AVM2_API_AUTO`](../include/flashvm/avm2_api_profile.h#L16) (0) | 9 | 10.0 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 27 | 28 | 29 | 30 | 31 | 32 |
| [`FVM_AVM2_API_FP9`](../include/flashvm/avm2_api_profile.h#L17) (900) | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 |
| [`FVM_AVM2_API_FP10_0`](../include/flashvm/avm2_api_profile.h#L18) (1000) | 9 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 | 10.0 |
| [`FVM_AVM2_API_FP10_1`](../include/flashvm/avm2_api_profile.h#L19) (1001) | 9 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 | 10.1 |
| [`FVM_AVM2_API_FP10_2`](../include/flashvm/avm2_api_profile.h#L20) (1002) | 9 | 10.1 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 | 10.2 |
| [`FVM_AVM2_API_FP10_3`](../include/flashvm/avm2_api_profile.h#L21) (1003) | 9 | 10.1 | 10.2 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 | 10.3 |
| [`FVM_AVM2_API_FP11_0`](../include/flashvm/avm2_api_profile.h#L22) (1100) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 |
| [`FVM_AVM2_API_FP11_1`](../include/flashvm/avm2_api_profile.h#L23) (1101) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 | 11.1 |
| [`FVM_AVM2_API_FP11_2`](../include/flashvm/avm2_api_profile.h#L24) (1102) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 | 11.2 |
| [`FVM_AVM2_API_FP11_3`](../include/flashvm/avm2_api_profile.h#L25) (1103) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 | 11.3 |
| [`FVM_AVM2_API_FP11_4`](../include/flashvm/avm2_api_profile.h#L26) (1104) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 | 11.4 |
| [`FVM_AVM2_API_FP11_5`](../include/flashvm/avm2_api_profile.h#L27) (1105) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 | 11.5 |
| [`FVM_AVM2_API_FP11_6`](../include/flashvm/avm2_api_profile.h#L28) (1106) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 | 11.6 |
| [`FVM_AVM2_API_FP11_7`](../include/flashvm/avm2_api_profile.h#L29) (1107) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 | 11.7 |
| [`FVM_AVM2_API_FP11_8`](../include/flashvm/avm2_api_profile.h#L30) (1108) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 | 11.8 |
| [`FVM_AVM2_API_FP11_9`](../include/flashvm/avm2_api_profile.h#L31) (1109) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 | 11.9 |
| [`FVM_AVM2_API_FP12`](../include/flashvm/avm2_api_profile.h#L32) (1200) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 12 | 12 |
| [`FVM_AVM2_API_FP13`](../include/flashvm/avm2_api_profile.h#L33) (1300) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 |
| [`FVM_AVM2_API_FP14`](../include/flashvm/avm2_api_profile.h#L34) (1400) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 14 | 14 | 14 | 14 | 14 | 14 | 14 | 14 | 14 | 14 | 14 | 14 | 14 | 14 | 14 | 14 | 14 | 14 |
| [`FVM_AVM2_API_FP15`](../include/flashvm/avm2_api_profile.h#L35) (1500) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 15 | 15 | 15 | 15 | 15 | 15 | 15 | 15 | 15 | 15 | 15 | 15 | 15 | 15 | 15 | 15 | 15 |
| [`FVM_AVM2_API_FP16`](../include/flashvm/avm2_api_profile.h#L36) (1600) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 | 16 |
| [`FVM_AVM2_API_FP17`](../include/flashvm/avm2_api_profile.h#L37) (1700) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 17 | 17 | 17 | 17 | 17 | 17 | 17 | 17 | 17 | 17 | 17 | 17 | 17 | 17 | 17 |
| [`FVM_AVM2_API_FP18`](../include/flashvm/avm2_api_profile.h#L38) (1800) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 18 | 18 | 18 | 18 | 18 | 18 | 18 | 18 | 18 | 18 | 18 | 18 | 18 | 18 |
| [`FVM_AVM2_API_FP19`](../include/flashvm/avm2_api_profile.h#L39) (1900) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 19 | 19 | 19 | 19 | 19 | 19 | 19 | 19 | 19 | 19 | 19 | 19 | 19 |
| [`FVM_AVM2_API_FP20`](../include/flashvm/avm2_api_profile.h#L40) (2000) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 20 | 20 | 20 | 20 | 20 | 20 | 20 | 20 | 20 | 20 | 20 | 20 |
| [`FVM_AVM2_API_FP21`](../include/flashvm/avm2_api_profile.h#L41) (2100) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 21 | 21 | 21 | 21 | 21 | 21 | 21 | 21 | 21 | 21 | 21 |
| [`FVM_AVM2_API_FP22`](../include/flashvm/avm2_api_profile.h#L42) (2200) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 22 | 22 | 22 | 22 | 22 | 22 | 22 | 22 | 22 | 22 |
| [`FVM_AVM2_API_FP23`](../include/flashvm/avm2_api_profile.h#L43) (2300) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 23 | 23 | 23 | 23 | 23 | 23 | 23 | 23 | 23 |
| [`FVM_AVM2_API_FP24`](../include/flashvm/avm2_api_profile.h#L44) (2400) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 24 | 24 | 24 | 24 | 24 | 24 | 24 | 24 |
| [`FVM_AVM2_API_FP25`](../include/flashvm/avm2_api_profile.h#L45) (2500) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 25 | 25 | 25 | 25 | 25 | 25 | 25 |
| [`FVM_AVM2_API_FP26`](../include/flashvm/avm2_api_profile.h#L46) (2600) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 26 | 26 | 26 | 26 | 26 | 26 |
| [`FVM_AVM2_API_FP27`](../include/flashvm/avm2_api_profile.h#L47) (2700) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 27 | 27 | 27 | 27 | 27 | 27 |
| [`FVM_AVM2_API_FP28`](../include/flashvm/avm2_api_profile.h#L48) (2800) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 27 | 28 | 28 | 28 | 28 | 28 |
| [`FVM_AVM2_API_FP29`](../include/flashvm/avm2_api_profile.h#L49) (2900) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 27 | 28 | 29 | 29 | 29 | 29 |
| [`FVM_AVM2_API_FP30`](../include/flashvm/avm2_api_profile.h#L50) (3000) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 27 | 28 | 29 | 30 | 30 | 30 |
| [`FVM_AVM2_API_FP31`](../include/flashvm/avm2_api_profile.h#L51) (3100) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 27 | 28 | 29 | 30 | 31 | 31 |
| [`FVM_AVM2_API_FP32`](../include/flashvm/avm2_api_profile.h#L52) (3200) | 9 | 10.1 | 10.2 | 10.3 | 11.0 | 11.1 | 11.2 | 11.3 | 11.4 | 11.5 | 11.6 | 11.7 | 11.8 | 11.9 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 27 | 28 | 29 | 30 | 31 | 32 |

[SWF43 / FP32](SWF43_SUBSET.ru.md#targets).

[SWF42 / FP31](SWF42_SUBSET.ru.md#targets).

[SWF41 / FP30](SWF41_SUBSET.ru.md#targets).

[SWF40 / FP29](SWF40_SUBSET.ru.md#targets).

[SWF39 / FP28](SWF39_SUBSET.ru.md#targets).

[SWF38 / FP27](SWF38_SUBSET.ru.md#targets).

[SWF37 / FP26](SWF37_SUBSET.ru.md#targets).

[SWF36 / FP25](SWF36_SUBSET.ru.md#targets).

[SWF35 / FP24](SWF35_SUBSET.ru.md#targets).

[SWF34 / FP23](SWF34_SUBSET.ru.md#targets).

[SWF33 / FP22](SWF33_SUBSET.ru.md#targets).

[SWF32 / FP21](SWF32_SUBSET.ru.md#targets).

[SWF31 / FP20](SWF31_SUBSET.ru.md#targets).

[SWF30 / FP19](SWF30_SUBSET.ru.md#targets).

[SWF29 / FP18](SWF29_SUBSET.ru.md#targets).

[SWF28 / FP17](SWF28_SUBSET.ru.md#targets).

[SWF27 / FP16](SWF27_SUBSET.ru.md#targets).

[SWF26 / FP15](SWF26_SUBSET.ru.md#targets).

Новые уровни 11.1–32 являются границами допуска, не полными каталогами. Профиль FP11.4 открывает [COMPRESSED_ALPHA](AVM2_CONTEXT3D_TEXTURE_FORMAT.ru.md) и [StageVideo.attachCamera](AVM2_STAGE_VIDEO_ATTACH_CAMERA.ru.md). См. [подмножество SWF14–17](SWF17_SUBSET.ru.md) и [SWF18–20](SWF20_SUBSET.ru.md). [SWF21–24](SWF24_SUBSET.ru.md). См. [SWF25](SWF25_SUBSET.ru.md).

Профиль 10.1 дополняет каталог 10.0:
добавлены [TouchEvent](AVM2_TOUCH_EVENT.ru.md) и
[Multitouch / MultitouchInputMode](AVM2_MULTITOUCH.ru.md), а также
[классы событий жестов](AVM2_GESTURE_EVENTS.ru.md). Полный каталог 10.1 ещё не реализован. Для SWF 10 AUTO намеренно
сохраняет прежнее поведение. Реализованное подмножество 10.2 добавляет [MouseCursorData](AVM2_CURSOR_DATA.ru.md)
и [StageVideo](AVM2_STAGE_VIDEO.ru.md); 10.3 — [расширенный микрофон](AVM2_MICROPHONE_ENHANCED.ru.md).
Начальное подмножество 11.0 добавляет [OutputProgressEvent и Socket.bytesPending](AVM2_OUTPUT_PROGRESS.ru.md).

[MouseCursor и Mouse.cursor](AVM2_MOUSE_CURSOR.ru.md) входят в каталог 10.0;
члены supportsCursor / supportsNativeCursor версионируются отдельно.

- `fvm_context_set_avm2_api_profile(context, profile)`: вызывать в потоке
  владельца до появления канонического фильма, живого домена AVM2,
  активной задачи или импорта. Возвращает [FVM_OK](../include/flashvm/flashvm.h#L44) либо [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47).
  При ошибке прежний выбор сохранён.
- `fvm_context_get_avm2_api_profile(context, &profile)`: прочитать
  запрошенный выбор, а не эффективный уровень конкретного фильма.
  При нулевых аргументах ошибка без записи результата.

```c
FVM_AVM2ApiProfile profile;
FVM_Result status = fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_FP10_1);
if (status == FVM_OK)
{
    status = fvm_context_get_avm2_api_profile(context, &profile);
}
```

Единый фильтр используется до связывания статических имён ABC и при
разрешении динамических определений, включая getDefinitionByName и
ApplicationDomain.hasDefinition. Прежний допуск обобщённых имён Vector
применяется и при выборе каталога 9. Интерпретатор и JIT используют
один проверенный план и диспетчер C++98. При переносе копируется профиль
каждого плана; рабочая VM наследует выбор владельца для последующих
фильмов. У независимых контекстов свой выбор.

## Ограничения

Это допуск имён классов, обобщённых типов и селекторов, а не полная
историческая эмуляция API. Полные каталоги 10.0–11.0, версионность членов и опкодов, будущие SWF
и внешние межверсионные библиотеки остаются открытыми. Для SWF 11/12
допущено лишь прежнее проверяемое подмножество ABC и тегов AVM2;
новые теги и опкоды от одного номера версии не становятся доступными.
AVM1 не расширяется. SWF 13 и ZWS допускают прежнее подмножество и первые API FP11.0. Новые проверки
файловых, сетевых и браузерных разрешений не вводятся; за доступ и
возможности отвечает хост/Dis VFS. Статическое имя вне каталога
отклоняется с [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) до исполнения. При отсутствии динамического
имени сохранено прежнее поведение поиска.

## Проверка

ASC-раннер собирает статический пример SampleDataEvent и рефлективный
пример с поиском по строке с оптимизацией и без неё. Один ABC
упаковывается в SWF 9–12 (FWS и CWS) и проверяется во всех шести
профилях в обоих движках: 384 случая с учётом двух режимов ASC и двух
исходников. Смешанные планы проверяются в 192 сочетаниях, в том числе
при отказах замены фильма. Тесты смешанных планов и рабочих потоков проверяют
сохранение профиля после GC и требуют нативных входов без fallback при
наличии JIT.

Политика локального AVM2 — [fvm_context_set_avm2_local_sandbox](FVM_CONTEXT_SET_AVM2_LOCAL_SANDBOX.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_AUTO` | enum constant | [include/flashvm/avm2_api_profile.h:16](../include/flashvm/avm2_api_profile.h#L16) |
| `FVM_AVM2_API_FP10_0` | enum constant | [include/flashvm/avm2_api_profile.h:18](../include/flashvm/avm2_api_profile.h#L18) |
| `FVM_AVM2_API_FP10_1` | enum constant | [include/flashvm/avm2_api_profile.h:19](../include/flashvm/avm2_api_profile.h#L19) |
| `FVM_AVM2_API_FP10_2` | enum constant | [include/flashvm/avm2_api_profile.h:20](../include/flashvm/avm2_api_profile.h#L20) |
| `FVM_AVM2_API_FP10_3` | enum constant | [include/flashvm/avm2_api_profile.h:21](../include/flashvm/avm2_api_profile.h#L21) |
| `FVM_AVM2_API_FP11_0` | enum constant | [include/flashvm/avm2_api_profile.h:22](../include/flashvm/avm2_api_profile.h#L22) |
| `FVM_AVM2_API_FP11_1` | enum constant | [include/flashvm/avm2_api_profile.h:23](../include/flashvm/avm2_api_profile.h#L23) |
| `FVM_AVM2_API_FP11_2` | enum constant | [include/flashvm/avm2_api_profile.h:24](../include/flashvm/avm2_api_profile.h#L24) |
| `FVM_AVM2_API_FP11_3` | enum constant | [include/flashvm/avm2_api_profile.h:25](../include/flashvm/avm2_api_profile.h#L25) |
| `FVM_AVM2_API_FP11_4` | enum constant | [include/flashvm/avm2_api_profile.h:26](../include/flashvm/avm2_api_profile.h#L26) |
| `FVM_AVM2_API_FP11_5` | enum constant | [include/flashvm/avm2_api_profile.h:27](../include/flashvm/avm2_api_profile.h#L27) |
| `FVM_AVM2_API_FP11_6` | enum constant | [include/flashvm/avm2_api_profile.h:28](../include/flashvm/avm2_api_profile.h#L28) |
| `FVM_AVM2_API_FP11_7` | enum constant | [include/flashvm/avm2_api_profile.h:29](../include/flashvm/avm2_api_profile.h#L29) |
| `FVM_AVM2_API_FP11_8` | enum constant | [include/flashvm/avm2_api_profile.h:30](../include/flashvm/avm2_api_profile.h#L30) |
| `FVM_AVM2_API_FP11_9` | enum constant | [include/flashvm/avm2_api_profile.h:31](../include/flashvm/avm2_api_profile.h#L31) |
| `FVM_AVM2_API_FP12` | enum constant | [include/flashvm/avm2_api_profile.h:32](../include/flashvm/avm2_api_profile.h#L32) |
| `FVM_AVM2_API_FP13` | enum constant | [include/flashvm/avm2_api_profile.h:33](../include/flashvm/avm2_api_profile.h#L33) |
| `FVM_AVM2_API_FP14` | enum constant | [include/flashvm/avm2_api_profile.h:34](../include/flashvm/avm2_api_profile.h#L34) |
| `FVM_AVM2_API_FP15` | enum constant | [include/flashvm/avm2_api_profile.h:35](../include/flashvm/avm2_api_profile.h#L35) |
| `FVM_AVM2_API_FP16` | enum constant | [include/flashvm/avm2_api_profile.h:36](../include/flashvm/avm2_api_profile.h#L36) |
| `FVM_AVM2_API_FP17` | enum constant | [include/flashvm/avm2_api_profile.h:37](../include/flashvm/avm2_api_profile.h#L37) |
| `FVM_AVM2_API_FP18` | enum constant | [include/flashvm/avm2_api_profile.h:38](../include/flashvm/avm2_api_profile.h#L38) |
| `FVM_AVM2_API_FP19` | enum constant | [include/flashvm/avm2_api_profile.h:39](../include/flashvm/avm2_api_profile.h#L39) |
| `FVM_AVM2_API_FP20` | enum constant | [include/flashvm/avm2_api_profile.h:40](../include/flashvm/avm2_api_profile.h#L40) |
| `FVM_AVM2_API_FP21` | enum constant | [include/flashvm/avm2_api_profile.h:41](../include/flashvm/avm2_api_profile.h#L41) |
| `FVM_AVM2_API_FP22` | enum constant | [include/flashvm/avm2_api_profile.h:42](../include/flashvm/avm2_api_profile.h#L42) |
| `FVM_AVM2_API_FP23` | enum constant | [include/flashvm/avm2_api_profile.h:43](../include/flashvm/avm2_api_profile.h#L43) |
| `FVM_AVM2_API_FP24` | enum constant | [include/flashvm/avm2_api_profile.h:44](../include/flashvm/avm2_api_profile.h#L44) |
| `FVM_AVM2_API_FP25` | enum constant | [include/flashvm/avm2_api_profile.h:45](../include/flashvm/avm2_api_profile.h#L45) |
| `FVM_AVM2_API_FP26` | enum constant | [include/flashvm/avm2_api_profile.h:46](../include/flashvm/avm2_api_profile.h#L46) |
| `FVM_AVM2_API_FP27` | enum constant | [include/flashvm/avm2_api_profile.h:47](../include/flashvm/avm2_api_profile.h#L47) |
| `FVM_AVM2_API_FP28` | enum constant | [include/flashvm/avm2_api_profile.h:48](../include/flashvm/avm2_api_profile.h#L48) |
| `FVM_AVM2_API_FP29` | enum constant | [include/flashvm/avm2_api_profile.h:49](../include/flashvm/avm2_api_profile.h#L49) |
| `FVM_AVM2_API_FP30` | enum constant | [include/flashvm/avm2_api_profile.h:50](../include/flashvm/avm2_api_profile.h#L50) |
| `FVM_AVM2_API_FP31` | enum constant | [include/flashvm/avm2_api_profile.h:51](../include/flashvm/avm2_api_profile.h#L51) |
| `FVM_AVM2_API_FP32` | enum constant | [include/flashvm/avm2_api_profile.h:52](../include/flashvm/avm2_api_profile.h#L52) |
| `FVM_AVM2_API_FP9` | enum constant | [include/flashvm/avm2_api_profile.h:17](../include/flashvm/avm2_api_profile.h#L17) |
| `FVM_AVM2ApiProfile` | enum | [include/flashvm/avm2_api_profile.h:14](../include/flashvm/avm2_api_profile.h#L14) |
| `FVM_Config` | struct | [include/flashvm/flashvm.h:55](../include/flashvm/flashvm.h#L55) |
| `fvm_context_get_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:87](../include/flashvm/avm2_api_profile.h#L87) |
| `fvm_context_set_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:81](../include/flashvm/avm2_api_profile.h#L81) |
| `fvm_context_set_avm2_local_sandbox` | function | [include/flashvm/avm2_api_profile.h:71](../include/flashvm/avm2_api_profile.h#L71) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
