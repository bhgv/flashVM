# Частный снимок присваивания ShaderFilter (SWF 10)

[English](README.md) · [API](../../../doc/AVM2_SWF10_SHADER_FILTER.ru.md) · [Растровый туториал](../swf10_shader_filter_apply/README.ru.md)

[ShaderFilterSnapshotMovie.as](ShaderFilterSnapshotMovie.as) проверяет, что filter.shader всё ещё возвращает публичный Shader, а исполнитель использует снятые частные программу, массивы численных параметров и привязки изображений. Измените живой uniform, байткод и привязку второго изображения. Изменение влияет на фильтр лишь после повторного присваивания shader. Первый вызов передаёт меньший sourceRect с нулевым origin и дробные координаты назначения; источник остаётся целым, назначение приводится к int AS3.

Используйте запуск ASC для SWF 10 из [ShaderJob](../swf10_shader_job/README.ru.md) с этим исходником. Сравните [трассу](ShaderFilterSnapshotMovie.trace.txt) в интерпретаторе и настоящем JIT.
