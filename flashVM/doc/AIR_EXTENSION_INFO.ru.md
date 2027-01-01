# flash.external.ExtensionInfo · AIR 50/51

[English](AIR_EXTENSION_INFO.md) · [FRE](FRE_ADAPTER.ru.md) · [ANE](FVM_FRE_EXTENSION_DEFER_ANE.ru.md) · [AIR SDK](https://airsdk.dev/reference/actionscript/3.0/flash/external/ExtensionInfo.html)

Вызовите `ExtensionContext.getExtensionInfo(id)` в фильме AIR 50 или 51. Метод ищет точный идентификатор среди [регистраций текущей VM](FVM_FRE_EXTENSION_PUBLISH.ru.md). Нет регистрации — результат null. Неверный идентификатор вызывает ArgumentError. Сам запрос не запускает обработчики. Тип недоступен в SWF 44 и в Player.

~~~as3
import flash.external.ExtensionContext;
import flash.external.ExtensionInfo;
var info:ExtensionInfo = ExtensionContext.getExtensionInfo("org.demo");
if (info != null && (info.isLoaded || info.load())) {
    trace(info.extensionID, info.versionNumber, info.name);
    var ctx:ExtensionContext = ExtensionContext.createExtensionContext(info.extensionID, null);
    if (ctx != null) {
        ctx.dispose();
    }
}
~~~

| Поле только для чтения | Значение в FlashVM |
|---|---|
| extensionID | Идентификатор публикации |
| versionNumber | Проверенная строка версии ANE |
| name, description, copyright | Текст из XML или null |
| isLoaded | У текущей регистрации есть рабочая фабрика |
| isDynamic | Хост выбрал отложенную активацию |
| inAppDescriptor | false для явной регистрации хоста. Дескриптор приложения не разбирается |

В [XML](FVM_ANE_SELECT_PLATFORM.ru.md) допускается по одному полю name, description и copyright. Используется литерал либо первый непустой элемент text с xml:lang в порядке документа. Остальные записи тоже проверяются. Выбор по системной локали пока отсутствует. При регистрации сохраняются копии. Для регистрации FRE без ANE версия и тексты равны null. Изменение полей даёт ReferenceError.

[Реализация](../src/capi/fre_info.inc) сохраняет один объект на регистрацию. Повторный запрос возвращает тот же объект. Метод load() и его извлечённая ссылка используют ту же попытку запуска, что и loadExtension(id, null). После закрытия хостом старые метаданные доступны, isLoaded и load() возвращают false даже при повторной публикации ID. Для новой регистрации заново запросите сведения. Ссылок на освобождённые нативные данные у объекта нет.

[Тест AIR](../tests/fre_air_delayed.inc) проверяет тип, отражение свойств, запись, сборку мусора, повторный запуск и замену регистрации в интерпретаторе и JIT. [Тест ANE](../tests/ane/fre_binding.inc) обнуляет исходные байты, затем проверяет версию, имя, русский текст и авторство.
