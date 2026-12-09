# Тестовые классы документа для SWF 9

[English](README.md) · [Профиль исполнения ABC](../../../doc/SWF_DOCUMENT_METADATA.md#контейнер-abc)

Эти SWF 9 собраны Apache Flex 4.16.1. [Main.as](demo/Main.as) выводит сообщение
из статического инициализатора, затем записывает `x` нативного корня и
читает координату и номер кадра из конструктора. [Fails.as](demo/Fails.as)
запускает документ с базой `Sprite` и завершается необработанным исключением.
[Тест](../../avm2_document_class.cpp) проверяет порядок инициализации,
идентичность корня, одну попытку на загрузку, циклы кадров, перезагрузку и
ошибку разрешения класса. Тест выбирает интерпретатор и JIT и проверяет
счётчики фактических входов.

Нужен Apache Flex SDK с файлом Flash Player 9 в
`$PLAYERGLOBAL_HOME/9.0/playerglobal.swc`. Команды выполняются из этого
каталога. Явная настройка `trace` сохраняет сообщения, а
`-compiler.compress=false` даёт Main в FWS. Fails использует штатный CWS.

```sh
export PLAYERGLOBAL_HOME="/path/to/sdk/frameworks/libs/player"
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=Main.swf demo/Main.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false \
  -static-link-runtime-shared-libraries=true -output=Fails.swf demo/Fails.as
```

При повторной сборке дата компиляции может измениться. Тест запускает оба
исходных файла и в памяти делает из Main две копии для проверки ошибки и
цикла таймлайна. Соберите `flashvm_tests_avm2_document_class` с
`FVM_BUILD_TESTS=ON`, затем выполните `ctest -R avm2_document_class --output-on-failure`
в каталоге сборки. Первый документ выводит `class initialized` и
`document ready 1 7`. Второй выводит `constructor started` и выбрасывает
`constructor failed`.
