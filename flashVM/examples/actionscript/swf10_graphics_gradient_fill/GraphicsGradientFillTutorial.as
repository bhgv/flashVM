/* Copyright (c) 2026 bhgv
 * EN: Draw one retained gradient, then edit its live input arrays.
 * RU: Нарисовать сохраняемый градиент, затем изменить живые входные массивы.
 */
package // EN: Document class namespace. / RU: Пространство класса документа.
{
    import flash.display.MovieClip;             // EN/RU: Stage root. / Корень сцены.
    import flash.display.GraphicsGradientFill;  // EN/RU: Gradient data. / Данные градиента.
    import flash.display.GraphicsPath;          // EN/RU: Path data. / Данные пути.
    import flash.display.GraphicsEndFill;       // EN/RU: Fill delimiter. / Завершение заливки.
    import flash.display.IGraphicsData;         // EN/RU: Typed list marker. / Маркер списка.
    import flash.geom.Matrix;                   // EN/RU: Local affine transform. / Локальная матрица.

    // EN: The document constructor runs on the first frame.
    // RU: Конструктор документа выполняется в первом кадре.
    public class GraphicsGradientFillTutorial extends MovieClip
    {
        public function GraphicsGradientFillTutorial() // EN/RU: Movie startup. / Запуск ролика.
        {
            super(); // EN/RU: Initialize the native clip. / Инициализировать нативный клип.

            // EN: Parallel color, opacity and position arrays stay live in the record.
            // RU: Параллельные массивы цвета, alpha и позиции остаются живыми в записи.
            var colors:Array = [0xff0000, 0x0000ff]; // EN/RU: Red to blue. / Красный–синий.
            var alphas:Array = [1, 1]; // EN/RU: Opaque ends. / Непрозрачные края.
            var ratios:Array = [0, 255]; // EN/RU: Ramp endpoints. / Границы градиента.
            var matrix:Matrix = new Matrix(); // EN/RU: Allocate affine Matrix. / Создать Matrix.
            matrix.createGradientBox(80, 40); // EN/RU: Fit in 80×40 pixels. / Вписать в 80×40 пикселей.
            var fill:GraphicsGradientFill = new GraphicsGradientFill("linear", colors, alphas,
                ratios, matrix); // EN/RU: Keep the original references. / Удерживать исходные ссылки.
            var path:GraphicsPath = new GraphicsPath(); // EN/RU: Empty path. / Пустой путь.
            path.moveTo(0, 0); // EN/RU: Start at origin. / Начало в нуле.
            path.lineTo(80, 0); // EN/RU: Top edge. / Верхняя сторона.
            path.lineTo(80, 40); // EN/RU: Right edge. / Правая сторона.
            path.lineTo(0, 40); // EN/RU: Bottom edge. / Нижняя сторона.
            path.lineTo(0, 0); // EN/RU: Close the rectangle. / Замкнуть прямоугольник.
            var list:Vector.<IGraphicsData> = new Vector.<IGraphicsData>(); // EN/RU: Exact list type. / Точный тип списка.
            list.push(fill, path, new GraphicsEndFill()); // EN/RU: Select, draw, end. / Выбрать, рисовать, завершить.
            graphics.drawGraphicsData(list); // EN/RU: Atomically publish copied paint. / Атомарно опубликовать копию стиля.
            colors[0] = 0x00ff00; // EN/RU: Only future batches observe this. / Видно только будущим пакетам.
            matrix.tx = 20; // EN/RU: Move future gradient origin. / Сдвинуть начало будущего градиента.
            trace("live", fill.colors[0], fill.matrix.tx); // EN/RU: Verify live references. / Проверить живые ссылки.
            trace("coverage", hitTestPoint(10, 10, true), hitTestPoint(90, 10, true)); // EN/RU: Inside/outside. / Внутри/снаружи.
        } // EN/RU: End first-frame setup. / Конец настройки первого кадра.
    } // EN/RU: End document class. / Конец класса документа.
} // EN/RU: End package. / Конец пространства имён.
