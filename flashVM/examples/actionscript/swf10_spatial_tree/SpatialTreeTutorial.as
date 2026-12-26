// Copyright (c) 2026 bhgv
// EN: Build a mixed 2D/spatial MovieClip tree and query coordinate systems.
// RU: Построить смешанное дерево MovieClip 2D/3D и запросить системы координат.
package // EN: Document class is in the public package. / RU: Класс документа в открытом пакете.
{ // EN: Begin package. / RU: Начало пакета.
    import flash.display.MovieClip; // EN: Native parent/child hierarchy. / RU: Нативное дерево родителей.
    import flash.geom.Matrix; // EN: Affine transform for the return to 2D. / RU: Матрица возврата в 2D.
    import flash.geom.Matrix3D; // EN: Homogeneous spatial pose. / RU: Однородная пространственная поза.
    import flash.geom.Vector3D; // EN: Copied translation vector. / RU: Копия вектора переноса.
    import flash.geom.Transform; // EN: Typed view of a live clip. / RU: Типизированное представление клипа.


    // EN: Run once on frame 1 in the SWF 10 profile.
    // RU: Выполнить один раз в первом кадре профиля SWF 10.
    public class SpatialTreeTutorial extends MovieClip
    { // EN: Begin document class. / RU: Начало класса документа.


        // EN: Compose, inspect and clear a pose, reporting live identity.
        // RU: Составить, прочитать и удалить позу, проверить живую идентичность.
        public function SpatialTreeTutorial()
        { // EN: Begin frame initialization. / RU: Начало инициализации.
            super(); // EN: Initialize native document timeline. / RU: Инициализировать таймлайн документа.
            var group:MovieClip = new MovieClip(); // EN: Managed transform group. / RU: Управляемая группа.
            var item:MovieClip = new MovieClip(); // EN: Managed leaf object. / RU: Управляемый потомок.
            addChild(group); // EN: Document retains the group. / RU: Документ удерживает группу.
            group.addChild(item); // EN: Group retains its child. / RU: Группа удерживает потомка.
            item.x = 5; // EN: Child's local X in pixels. / RU: Локальная координата X потомка в пикселях.
            item.y = 7; // EN: Child's local Y in pixels. / RU: Локальная координата Y потомка.
            var pose:Matrix3D = new Matrix3D(); // EN: Start at identity. / RU: Начать с единичной матрицы.
            pose.appendTranslation(50, 20, 100); // EN: Compose world/parent offset. / RU: Перенос в координатах родителя.
            var view:Transform = group.transform; // EN: Native bound view retains group. / RU: Связанное представление держит группу.
            view.matrix3D = pose; // EN: Bind this exact matrix and synchronize XY. / RU: Привязка матрицы и синхронизация XY.
            pose.appendTranslation(30, 0, 0); // EN: Editing the attached matrix moves the clip. / RU: Правка привязанной матрицы перемещает клип.
            trace("group", view.matrix3D.position); // EN: 80,20,100 from the live matrix. / RU: 80,20,100 из живой матрицы.
            trace("same", view.matrix3D === pose); // EN: No copy on access. / RU: Чтение без копии.
            var copy:Matrix3D = pose.clone(); // EN: Independent copy, suitable for another clip. / RU: Независимая копия для другого клипа.
            copy.identity(); // EN: This does not move group. / RU: Не перемещает группу.
            trace("clone", view.matrix3D.position.x, copy.position.x);
            group.x = 90; // EN: Scalar assignment updates the existing pose. / RU: Запись скаляра обновляет существующую позу.
            group.z = 110; // EN: Change depth without replacing the matrix. / RU: Изменить глубину без замены матрицы.
            trace("scalar", pose.position, view.matrix3D === pose);
            var relative:Matrix3D = item.transform.getRelativeMatrix3D(this); // EN: Source in document coordinates. / RU: Потомок в координатах документа.
            if (relative != null) // EN: A spatial ancestor makes this query available. / RU: Запрос доступен при пространственном предке.
            { // EN: Begin successful query. / RU: Начало удачного запроса.
                var point:Vector3D = relative.position; // EN: Fresh local-to-document translation. / RU: Новый перенос в координатах документа.
                trace("item", point.x, point.y, point.z); // EN: Expect 95,27,110. / RU: Ожидается 95,27,110.
            } // EN: End spatial branch. / RU: Конец пространственной ветки.
            else // EN: A wholly affine chain cannot provide a spatial query. / RU: Цепочка 2D не даёт пространственный запрос.
            { // EN: Report instead of dereferencing null. / RU: Сообщить вместо разыменования null.
                trace("no spatial ancestor"); // EN: Unexpected in this lesson. / RU: Неожиданно в данном уроке.
            } // EN: End fallback. / RU: Конец обработки отсутствия.
            view.matrix = new Matrix(1, 0, 0, 1, 10, 20); // EN: Atomically replace pose with a 2D transform. / RU: Атомарно заменить позу на 2D.
            pose.identity(); // EN: Detached after replacement. / RU: Отвязана после замены.
            trace("flat", view.matrix3D == null, group.x, group.y); // EN: true,10,20. / RU: true,10,20.
            group.z = 0; // EN: Promote the affine XY transform to 3D without moving the group. / RU: Перевести текущую affine XY в 3D без смещения группы.
            trace("promoted", view.matrix3D.position); // EN: Expect (10,20,0). / RU: Ожидается (10,20,0).
            view.matrix3D = null; // EN: Reset to an identity affine and remove the spatial pose. / RU: Вернуть единичную affine и удалить позу.
            trace("reset", view.matrix3D == null, group.x, group.y); // EN: Expect true,0,0. / RU: Ожидается true,0,0.
            group.removeChild(item); // EN: Clear the native parent edge. / RU: Удалить нативную связь с родителем.
            removeChild(group); // EN: Detach the group. GC releases unreachable objects. / RU: Отсоединить группу. GC освободит недостижимое.
        } // EN: Local managed values may now be collected. / RU: Локальные управляемые значения могут быть собраны.
    } // EN: End document class. / RU: Конец класса документа.
} // EN: End package. / RU: Конец пакета.
