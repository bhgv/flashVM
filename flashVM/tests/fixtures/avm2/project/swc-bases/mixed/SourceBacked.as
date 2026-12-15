// Copyright (c) 2026 bhgv
// EN: Link this binary class against the project's source implementation of AuthorBase.
// RU: Связать двоичный класс с реализацией AuthorBase из исходников проекта.
package mixed
{
    public class SourceBacked extends AuthorBase
    {
        // EN: Invoke the inherited method and read the authored protected slot.
        // RU: Вызвать унаследованный метод и прочитать защищённое поле из исходника.
        public function doubled():Number
        {
            return this.value() + this.bias;
        }
    }
}
