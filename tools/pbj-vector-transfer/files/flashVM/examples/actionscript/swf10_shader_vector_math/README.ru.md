# Векторные операции PBJ (SWF 10)

[English](README.md) · [API плана](../../../doc/PBJ_FLOAT_PLAN.ru.md) · [Туториал C](../../embedding/pbj_vector/README.ru.md)

[ShaderVectorMathMovie.as](ShaderVectorMathMovie.as) собирает пять векторных шейдеров: длина (3,4,0) в одну ячейку, нормализация, скалярное произведение и расстояние с размножением по выбранным каналам, векторное произведение с самоперестановкой. Нормализация нулевого вектора явно отклоняется и сохраняет предыдущий результат.

Используйте запуск ASC для SWF 10 из [ShaderJob](../swf10_shader_job/README.ru.md) с этим исходником. Сравните [трассу](ShaderVectorMathMovie.trace.txt) в интерпретаторе и настоящем JIT.
