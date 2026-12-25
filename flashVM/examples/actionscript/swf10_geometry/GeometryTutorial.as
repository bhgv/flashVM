// Copyright (c) 2026 bhgv
// EN: A numeric SWF 10 tutorial, using shared native AVM2 geometry operations.
// RU: Числовой урок SWF 10 с общими нативными операциями геометрии AVM2.
package // EN: Default document namespace. / RU: Пространство имён документа по умолчанию.
{ // EN: Begin package. / RU: Начало пакета.
    import flash.display.MovieClip; // EN: Document base. / RU: Базовый класс документа.
    import flash.geom.Matrix3D; // EN: Transform and component API. / RU: Матрица и компоненты.
    import flash.geom.Orientation3D; // EN: Component style names. / RU: Имена стилей ориентации.
    import flash.geom.PerspectiveProjection; // EN: Standalone camera. / RU: Отдельная камера.
    import flash.geom.Utils3D; // EN: Homogeneous point projection. / RU: Однородная проекция точек.
    import flash.geom.Vector3D; // EN: Coordinates and rotation axes. / RU: Координаты и оси вращения.


    // EN: Document constructor runs once on the first frame; see AVM2_SWF10_GEOMETRY.md.
    // RU: Конструктор документа выполняется в первом кадре; см. AVM2_SWF10_GEOMETRY.ru.md.
    public class GeometryTutorial extends MovieClip
    { // EN: Begin document class. / RU: Начало класса документа.


        // EN: Compose, recover and project an original point, then trace observable results.
        // RU: Составить, восстановить и спроецировать исходную точку, вывести результат.
        public function GeometryTutorial()
        { // EN: Begin frame initialization. / RU: Начало инициализации кадра.
            super(); // EN: Initialize MovieClip. / RU: Инициализировать MovieClip.
            var transform:Matrix3D = new Matrix3D(); // EN: Identity, owned by this scope. / RU: Единичная матрица.
            transform.appendScale(2, 3, 1); // EN: Scale the plane in object axes. / RU: Масштабировать плоскость по осям.
            transform.appendTranslation(10, -5, 2); // EN: Offset in world coordinates. / RU: Сместить в мировых координатах.
            var point:Vector3D = new Vector3D(1.25, 2.5, 3); // EN: Original point. / RU: Исходная точка.
            var world:Vector3D = transform.transformVector(point); // EN: Fresh transformed point. / RU: Новая преобразованная точка.
            trace("world", world.x, world.y, world.z); // EN: 12.5 2.5 5. / RU: Проверить координаты 12.5 2.5 5.
            var parts:Vector.<Vector3D> = transform.decompose(Orientation3D.QUATERNION); // EN: Three copied parts. / RU: Три копии компонент.
            var restored:Matrix3D = new Matrix3D(); // EN: Independent destination. / RU: Независимый приёмник.
            trace("restore", restored.recompose(parts, Orientation3D.QUATERNION), restored.determinant); // EN: true 6. / RU: Успех и определитель 6.
            var camera:PerspectiveProjection = new PerspectiveProjection(); // EN: Independent numeric camera. / RU: Отдельная числовая камера.
            camera.focalLength = 100; // EN: Set focal distance in pixels. / RU: Задать расстояние в пикселях.
            var projected:Vector3D = Utils3D.projectVector(camera.toMatrix3D(), world); // EN: Divide by depth. / RU: Разделить на глубину.
            trace("screen", projected.x, projected.y, projected.w); // EN: 250 50 5. / RU: Экранные координаты и глубина.
            var previous:Matrix3D = restored.clone(); // EN: Copy before inversion. / RU: Копия перед обращением.
            if (restored.invert()) // EN: Guard against singular transforms. / RU: Проверить вырождение.
            { // EN: Begin success branch. / RU: Начало ветки успеха.
                var local:Vector3D = restored.transformVector(world); // EN: Recover original point. / RU: Восстановить точку.
                trace("local", local.x, Math.round(local.y * 1000) / 1000, local.z); // EN: Round tiny float noise. / RU: Округлить погрешность.
            } // EN: End inverse branch. / RU: Конец ветки обращения.
            else // EN: Failure leaves matrix unchanged. / RU: При отказе матрица неизменна.
            { // EN: Begin error branch. / RU: Начало ветки ошибки.
                trace("singular", previous.determinant); // EN: Report instead of aborting. / RU: Сообщить об ошибке.
            } // EN: End error branch. / RU: Конец ветки ошибки.
        } // EN: Local objects are collected by the VM when unreachable. / RU: Недостижимые объекты освобождает GC.
    } // EN: End document. / RU: Конец документа.
} // EN: End package. / RU: Конец пакета.
