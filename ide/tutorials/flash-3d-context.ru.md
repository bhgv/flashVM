# 3D во Flash 4. Первый кадр Stage3D

![Новая очистка затрагивает только задний буфер до следующего present](images/flash-3d-context.svg)

Слой Stage3D лежит под обычными объектами Shape. У каждого слоя свой контекст и свои буферы. Начнём со сплошного цвета, чтобы увидеть первый кадр ещё до работы с шейдерами и геометрией.

## 1. Подпишитесь до запроса

Возьмите класс документа SWF 13 на основе MovieClip, уже добавленный на главную сцену. Внутри package импортируйте flash.display.*, flash.display3D.* и flash.events.*. Добавьте в класс эти поля и методы. Когда stage станет доступна, один раз вызовите `start3D()`.

```as3
private var plane:Stage3D;
private function start3D():void {
    if (!stage.stage3Ds.length) {
        trace("no Stage3D plane");
        return;
    }
    plane = stage.stage3Ds[0];
    plane.addEventListener(Event.CONTEXT3D_CREATE, ready);
    plane.addEventListener(ErrorEvent.ERROR, failed);
    plane.requestContext3D(Context3DRenderMode.AUTO);
}
private function failed(e:ErrorEvent):void {
    trace("Stage3D", e.text);
}
```

Вызов ставит запрос в очередь. При встраивании в C владелец должен вызвать [fvm_stage_prepare_render](../../flashVM/doc/FVM_STAGE_PREPARE_RENDER.ru.md) вне обработчика. Держите под рукой обычный Shape для хоста без слоёв Stage3D и на случай ошибки создания контекста.

## 2. Разделите рисование и показ

```as3
private function ready(e:Event):void {
    var ctx:Context3D = plane.context3D;
    trace(ctx.driverInfo);
    ctx.configureBackBuffer(4, 3, 0, false);
    ctx.clear(1, 0, 0, 1);
    ctx.present();
    ctx.clear(0, 1, 0, 1);
}
```

Все двенадцать видимых пикселей остаются красными. Вторая очистка окрашивает рабочий буфер в зелёный. Чтобы увидеть зелёный, добавьте после неё второй `ctx.present()`. Для проверки на глаз замените в копии 4 и 3 на 320 и 240. Если область скрыта, проверьте plane.visible, положение слоя и непрозрачные объекты 2D поверх него.

Сравните вывод с запуском в режиме `Context3DRenderMode.SOFTWARE`. Даже если driverInfo изменится, порядок цветов сохранится. Очистка и показ кадра не увеличивают счётчик рисования треугольников. Чтобы увидеть изменение [gles_draws или cpu_draws](flash-3d-api-host.ru.md), дойдите до [первого шейдера](flash-3d-agal.ru.md).

## 3. Повторите проверку с хостом

Откройте [Stage3DMovie.as](../../flashVM/examples/actionscript/swf13_stage3d/Stage3DMovie.as) и выполните [настройку для SWF 13](../../flashVM/examples/actionscript/swf13_stage3d/README.ru.md). Задайте FVM_RUFFLE_ASC_ROOT по инструкции. В парном тесте хост проверяет красное и зелёное изображения между отдельными вызовами обработчика, а затем заменяет контекст. Сокращённый обработчик выше показывает первый кадр.

[Назад](flash-3d-mesh.ru.md) · [Дальше](flash-3d-buffers.ru.md) · [Справочник](flash-3d-api-pipeline.ru.md) · [English](flash-3d-context.md)
