// Copyright (c) 2026 bhgv
// EN: Start the paired live-cell case from an imported SWC function.
// RU: Запустить парную проверку живых ячеек из функции SWC.
package bridge
{
    public function startCells():Number
    {
        var movie:StaticCellMovie = new StaticCellMovie();
        return movie.x;
    }
}
