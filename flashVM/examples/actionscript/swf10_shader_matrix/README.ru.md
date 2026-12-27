# Матричные параметры и ShaderJob

[English](README.md) · [План C90](../../../doc/PBJ_FLOAT_PLAN.ru.md) · [Туториал C](../../embedding/pbj_matrix/README.ru.md)

[ShaderMatrixMovie.as](ShaderMatrixMovie.as) формирует PBJ версии 1 прямо в ByteArray, передаёт matrix2x2 по столбцам и вектор, исполняет оба направления произведения в ShaderJob. Также проверяются матрицы по умолчанию и формы matrix3x3/4x4. Короткий массив матрицы дополняется нулями; нечисловая ячейка при отказе сохраняет прежний результат. Скомпилируйте и выполните [ASC-стендом из исходников](../../../tests/fixtures/avm2/swf10/run_asc_trace.py) с версией SWF 10; он сравнивает [трассу](ShaderMatrixMovie.trace.txt) в интерпретаторе и нативном JIT. Историческая точность GPU и асинхронность не заявлены.
