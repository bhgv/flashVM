# 2. Читаем описание ANE

[English](fre-c-package.md) · [Курс](fre-c-start.ru.md) · [API](fre-c-api-context.ru.md)

![Дескриптор и два файла выбранной платформы внутри META-INF/ANE](images/fre-c-package.svg)

Перед переносом расширения AIR выясните его идентификатор, платформу и имя точки входа. Одного имени файла для этого мало. Этот опыт можно выполнить отдельно от программы на C, которую начнём в третьем уроке.

## Найдите файлы архива

В архиве ZIP32 прочитайте `META-INF/ANE/extension.xml` через [fvm_ane_read_descriptor](../../flashVM/doc/FVM_ANE_READ_DESCRIPTOR.ru.md). Для распакованного описания достаточно отдельного буфера на 256 КиБ. Передайте дальше фактическое число записанных байтов. Читатель не дописывает завершающий ноль.

```xml
<extension xmlns="http://ns.adobe.com/air/extension/51.0">
  <id>org.flashvm.meter</id>
  <versionNumber>1.0</versionNumber>
  <platforms>
    <platform name="Linux-x86-64">
      <applicationDeployment>
        <nativeLibrary>meter.so</nativeLibrary>
        <initializer>init_meter</initializer>
      </applicationDeployment>
    </platform>
  </platforms>
</extension>
```

В этом примере файлы платформы лежат по путям `META-INF/ANE/Linux-x86-64/library.swf` и `META-INF/ANE/Linux-x86-64/meter.so`. Имя `init_meter` обозначает экспорт предполагаемой библиотеки. В следующих уроках передадим локальный инициализатор напрямую, поэтому внешняя библиотека не понадобится.

## Выберите платформу

Функция принимает байты XML, их точное количество и место для результата. Если проверяете строковый литерал в массиве C, передайте `sizeof(xml_array) - 1`. Результат ссылается на участки этого массива. Пока читаете поля, сохраняйте массив и его содержимое.

```c
#include "flashvm/ane.h"

FVM_Result inspect(const char *xml, size_t length, FVM_ANEInfo *out)
{
    static const char platform[] = "Linux-x86-64";
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out->struct_size = sizeof(*out);
    return fvm_ane_select_platform(xml, length,
        platform, sizeof(platform) - 1, out);
}
```

Прежде чем читать `out->native_library`, проверьте `FVM_OK`. Имя занимает восемь байтов. При выводе и сравнении учитывайте длину, поскольку завершающего нуля в срезе нет. Попробуйте `linux-x86-64`. При отсутствии такой платформы [fvm_ane_select_platform](../../flashVM/doc/FVM_ANE_SELECT_PLATFORM.ru.md) вернёт `FVM_NOT_FOUND`. Регистр важен, даже `default` нужно запрашивать явно.

Для проверки содержимого передайте независимо заданные ожидаемые идентификатор и платформу в [fvm_ane_read_library](../../flashVM/doc/FVM_ANE_READ_LIBRARY.ru.md). За один вызов выберите `FVM_ANE_ACTIONSCRIPT` или `FVM_ANE_NATIVE`. Размер распакованного файла ограничен 64 МиБ. Проверка CRC и формата не устанавливает авторство и не даёт разрешения на исполнение.

## Проверьте разбор

В каталоге сборки из первого урока запустите [проверки метаданных](../../flashVM/tests/ane_metadata.c). Они охватывают точный выбор платформы, ошибки XML и пропуски полей. Код выхода 0 означает успех.

```sh
cmake --build . --target flashvm_tests_ane_metadata
./flashvm_tests_ane_metadata
```

[Назад](fre-c-start.ru.md) · [Дальше](fre-c-counter.ru.md)
