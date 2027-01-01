# StyxTerminal.previewMotionGLB

[English](STYX_TERMINAL_PREVIEW_MOTION_GLB.md)

```as3
var port:* = StyxTerminal;
var clip:* = port.previewMotionGLB(bitmap, payload, 0);
```

В корневом фильме парной IDE используйте flashvm.StyxTerminal при FVM_BUILD_MODELIO=ON. Передайте действующий BitmapData своего контекста, payload с Base64 полного доверенного GLB 2.0 и целый номер клипа с нуля. Условия доступа совпадают с [previewModelGLB](STYX_TERMINAL_PREVIEW_MODEL_GLB.ru.md). Метод работает синхронно без чтения файлов и изменения сетки. Ограничения описаны в [ModelIO](../../common/modelio/doc/modelio_gltf_decode_motion.ru.md).

Первые три числа массива задают число клипов, суставов и ключей. Далее следуют пары имени и номера родителя по порядку палитры. У каждого ключа указано время в секундах от первого ключа и семь чисел на сустав, локальные XYZ и кватернион XYZW. Неподдерживаемые данные, неверный индекс или нехватка бюджета декодера дают ноль. Лимиты ВМ могут прервать вызов. Для [просмотрщика](../../ide/tutorials/viewer-motion.ru.md) нужны совпадение имён с учётом регистра, родителей, порядка костей, осей и масштаба.

[IDE](../../ide/tests/check_viewer_motion.py) `--glb --sample red-fox --format glb --next-glb`
