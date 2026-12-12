/* Copyright (c) 2026 bhgv
 * EN: Compile against the native FlashVM Table extension.
 * RU: Компилировать для нативного расширения Table в FlashVM.
 */
package flashvm
{
    public dynamic class Table
    {
        /* EN: Declare construction of a native empty table.
         * RU: Объявить создание пустой нативной таблицы. */
        public function Table()
        {
        }


        /* EN: Declare creation of the local cursor over the current keys.
         * RU: Объявить создание локального курсора по текущим ключам. */
        public function iterator():Object
        {
            return null;
        }
    }
}
