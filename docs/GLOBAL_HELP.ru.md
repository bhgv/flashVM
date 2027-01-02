# Глобальная справка проекта

**0.3189 · R55.** [Нативный сигнал FRE](../flashVM/doc/FVM_FRE_EXTENSION_STATUS_NOTIFY.ru.md) и [счётчик очередей](../flashVM/doc/FVM_FRE_EXTENSION_STATUS_PENDING.ru.md) для событийного хоста.

**0.3188 · GC.** [Удаление автоматических снимков](../flashVM/doc/GC_BACKGROUND.ru.md#удаление-автоматических-снимков-03188): отменённые снимки и метаданные результатов без мусора освобождаются в нативных потоках.

**0.3187 · GC.** [Ручная перемаркировка после колбэков](../flashVM/doc/GC_BACKGROUND.ru.md#ручная-перемаркировка-после-колбэков-03187): первичный и повторные обходы в потоке GC.

**0.3186 · GC.** [Полный ручной обход снимка](../flashVM/doc/GC_BACKGROUND.ru.md#ручной-обход-снимка-03186): маркировка в отдельном потоке с сигналом завершения.

**0.3184 · 3D-примеры.** [Императорский пингвин](../ide/as3/models/README.ru.md#пингвин-03184): авторский вертикальный риг, ходьба/нырок, сетка и движения в одной папке, повторная нативная загрузка GLB/glTF и GC.

**0.3183 · GC.** [Сигнал завершения ручной сборки](../flashVM/doc/GC_BACKGROUND.ru.md#ручное-освобождение-03183): полная сборка ждёт физического освобождения в нативном потоке, автоматическая не ждёт.

**0.3181 · R55.** [Ширина по прямым направляющим](../flashVM/doc/CAD_CADSWEEPSECTIONS.ru.md): линейчатая геометрия, расширение и сужение, открытые оболочки.

**0.3180 · Отладчик DisVM.** [Готовность кадра и уведомления](../disVM/runtime/debugger/debug-events.ru.md): единый срок активного кадра, прерывание остановкой, без опроса в простое.

**0.3179 · GC.** [Потери корней регистраций и аренд](../flashVM/doc/GC_BACKGROUND.ru.md), [отмена таймеров](../flashVM/doc/TIMERS.ru.md): фоновая сборка по фактическому удалению, без начисления за обычный интервал.

**0.3178 · R55.** [Протяжка по направляющей и опорной поверхности](../flashVM/doc/CAD_CADSWEEPSECTIONS.ru.md): вторая линия с двумя способами сопоставления, контакт, репер по ребру исходной поверхности. [CAD.edgePath](../flashVM/doc/CAD_CADEDGEPATH.ru.md) сохраняет геометрию ребра и представление на поверхности.

**0.3148 · Событийный обмен и GC.** [Сроки адаптивных каналов](../lib/styxrpc/MESSAGE_LANES.ru.md), [сборка по потерям ссылок](../flashVM/doc/GC_BACKGROUND.ru.md) и [уведомления отладчика DisVM](../disVM/runtime/debugger/debug-events.ru.md).

**0.3147 · Регистровый JIT x64.** [Вложенные циклы](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md) выполняются машинными порциями внутри обычных методов AVM2. Договор машинного участка и распределитель пригодны для следующих портов.

**0.3145 · IDE.** [Маски каталога](../ide/as3/FILE_DIALOG.ru.md) компилируются один раз на снимок. Подходящие записи из открытого курсора VFS DisVM сразу попадают в AVL-дерево.

**0.3144 · R55.** [Объекты расширений и независимые контексты](../flashVM/doc/NATIVE_EXTENSION_OBJECTS.ru.md). Общий слой Object/lease для V1/V2, встроенных обработчиков и прокси. Импорт `flashvm.Extensions`; 30 операций объекта CAD.

**0.3143 · IDE.** [Проводник](../ide/as3/FILE_DIALOG.ru.md) получает каталог целиком. Уведомления о файловых изменениях идут от DisVM через StyxRPC.

**0.3142 · IDE.** [Фланец CAD](../ide/as3/models/README.ru.md). Авторская CAD-деталь, построенная через нативное расширение и сохранённая в текстовый OBJ.

**0.3141 · R55.** [Точные профили и размещение](../flashVM/doc/CAD_MODULE.ru.md). Окружности, эллипсы, дуги, полиномиальные Безье, составные контуры, плоские отверстия и независимые преобразования.

**0.3140 · R55.** [Модуль точной геометрии CAD](../flashVM/doc/CAD_MODULE.ru.md). Необязательный OCCT из external; BRep, протяжки, переходы, смещения поверхностей, булевы операции, скругления, фаски, гладкая сетка.

**0.3139 · R55.** [Модули стека с состоянием](../flashVM/doc/NATIVE_MODULE_STACK.ru.md). Локальные экспорты V2, состояние открытия и отзыв; совместимость V1.

**v0.3138 · Оконный ввод, GC и x64.** Поток GC строит таблицы объектов из опубликованных страниц. Нативный ввод откладывает автоматический захват и приёмку. Регистровый JIT может открыть область видимости прямо из локального регистра. [GC](../flashVM/doc/GC_BACKGROUND.ru.md) · [Роадмап](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md) · [Замеры](../ide/as3/MEASURE.ru.md).

**0.3137 · IDE.** [Полные сборки при смене клипа](../ide/as3/FILE_DIALOG.ru.md). Парный тест просмотрщика умеет проверять оба прохода GC и показывать число живых объектов и объём памяти строк.

**0.3136 · R55.** [Создание экземпляра класса AS3](../flashVM/doc/FRENEWOBJECT.ru.md). Вызов конструктора публичного класса из расширения с передачей аргументов и перехватом исключений.

**0.3135 · R55.** [Публичные члены класса ABC](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). Расширение AIR вызывает метод, читает типизированное поле и обращается к геттеру и сеттеру одного экземпляра AS3.

**v0.3134 · Возврат из вызова x64 и порядок объектов.** Результат свойства может выйти прямо из регистрового вызова. Поиск индекса потомка использует готовый порядок объектов мыши. [Дорожная карта](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md) · [Тест вкладок](../ide/as3/MEASURE.ru.md).

**0.3133 · 3D.** [Скелетный GLB без декодеров изображений](../flashVM/doc/STYX_TERMINAL_PREVIEW_MODEL_GLB.ru.md). Сетка и анимация доступны и в сборке без декодеров карт.

**0.3132 · IDE.** [Береговой краб и паук-скакун](../ide/as3/models/README.ru.md). Две восьминогие модели с ходьбой и защитной позой. Просмотрщик запускает сборку до и после разбора движения из сохранённого файла.

**0.3131 · IDE.** [Движения DirectX X](../ide/tutorials/viewer-motion.ru.md). Проигрывайте матричные ключи из текстовых AnimationSet на готовом скелете. Переключайте клипы одного файла кнопкой «Клип+».

**0.3130 · R55.** [Исключения AVM2](../flashVM/doc/FREGETOBJECTPROPERTY.ru.md). Расширение может прочитать брошенный Error или создать встроенную ошибку со строкой UTF-8 и знаковым 32-битным кодом.

**0.3129 · R55.** [Вызов ActionScript из расширения](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). Синхронный вызов AIR может выполнить явно переданное замыкание ABC на объекте из аргументов. Действует общий лимит инструкций скрипта.

**0.3128 · R55.** [Операции с Vector в расширениях](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). Копируйте и объединяйте типизированные векторы. Дополняйте и переставляйте числа с проверкой всех аргументов до первой записи.

**0.3127 · R55.** [Типизированные векторы в расширениях](../flashVM/doc/FRENEWOBJECT.ru.md). Выделяйте буферы вершин в обработчике, заполняйте по индексам и передавайте в Matrix3D.

**0.3126 · R55.** [Matrix3D для расширений](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). Преобразуйте точки и массивы вершин, передавайте типизированные компоненты и меняйте позу связанного MovieClip.

**v0.3125 · Вычисляемые получатели x64.** Связаны чтение и вызов через полученный объект, а также подготовка локальных аргументов с обычным вызовом. [Дорожная карта](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md) · [Замеры вкладок](../ide/as3/MEASURE.ru.md).

**0.3124 · IDE.** [Жук-олень и скорпион](../ide/as3/models/README.ru.md). Проверьте ходьбу на шести и восьми ногах. Переключитесь на защитную позу кнопкой «Клип+».

**0.3123 · IDE.** [Анимация Inter-Quake Export](../ide/tutorials/viewer-motion.ru.md). Открывайте отдельные движения IQE и переключайте клипы одного снимка кнопкой «Клип+».

**0.3122 · R55.** [Пространственные векторы в расширениях](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). FRE и AVM2 используют одну реализацию 13 числовых методов Vector3D.

**0.3121 · R55.** [Date в нативных расширениях](../flashVM/doc/FRENEWOBJECT.ru.md). Расширение может создать Date, читать и менять местные поля и поля UTC, передавать даты через AMF0 и AMF3.

**0.3120 · IDE.** [Манта и бисса](../ide/as3/models/README.ru.md). Открывайте автономные модели glTF, воспроизводите встроенные движения или подключайте оба клипа к совместимой сетке SMD.

**0.3119 · R55.** [AMF0 для нативных расширений](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). При ByteArray.objectEncoding 0 можно читать и записывать отдельные записи с проверкой бюджета и сохранением позиции при отказе.

**v0.3118 · Поиск вкладки и карточки.** Раскладка запоминает номер документа по самому контролу. [Замеры вкладок](../ide/as3/MEASURE.ru.md).

**0.3117 · IDE.** [Смена сеток и анимаций](../ide/tutorials/viewer-3d.ru.md). Дочитывание отменённых ответов каталога, сброс нативной сетки, полная сборка старых поз и повторное использование крупных блоков DisVM.

**0.3116 · Числовые ключи Array и MouseDown.** AVM2 читает простой числовой индекс без преобразования в строку. x64 объединяет чтение и сравнение, а закрытое меню вкладки пропускает обращение к фокусу. [Регистровый JIT](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md) · [Замеры вкладок](../ide/as3/MEASURE.ru.md).

**0.3115 · R55.** [Создание объектов результата в FRE](../flashVM/doc/FRESETOBJECTPROPERTY.ru.md). Добавляйте поля в создавшем объект обработчике. Ссылки переживают сборку мусора и круговой обмен данными AMF3.

**0.3114 · R55.** [Чтение и запись AMF3 из FRE](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). Для локальных ByteArray используется существующий кодек данных. Каждая запись завершается целиком без вызовов гостя.

**0.3113 · R55.** [Сведения о расширении AIR и его активация](../flashVM/doc/AIR_EXTENSION_INFO.ru.md). Восемь полей ExtensionInfo доступны для чтения. После закрытия load() старого объекта не запускает одноимённую новую регистрацию.

**0.3112 · R55.** [Исключения ExtensionContext.call в AS3](../flashVM/doc/FVM_FRE_EXTENSION_PUBLISH.ru.md). Прямой и сохранённый вызовы дают ArgumentError для отсутствующего имени и Error после dispose или при неверном токене результата. Коды C API сохранены.

**0.3111 · R55.** [Отложенная активация ANE](../flashVM/doc/FVM_FRE_EXTENSION_DEFER_ANE.ru.md). В AIR 50 и 51 вызов loadExtension(id, null) запускает доверенную регистрацию не более одного раза.

**0.3110 · Длинные графы вызовов x64.** Числа и позиция ABC сохраняются между машинными порциями. Повторный вход в тело цикла использует тот же граф. [Регистровый JIT](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md) · [Замеры вкладок](../ide/as3/MEASURE.ru.md).

**0.3109 · IDE.** [Движения Acclaim AMC для SMD и GLB](../ide/tutorials/viewer-motion.ru.md). Полные дорожки XYZ в общем диалоге файлов. Генератор записывает два отдельных клипа AMC для каждого рига.

**0.3108 · IDE.** [Полярная сова и летучая лисица](../ide/as3/models/README.ru.md). Два авторских рига для сравнения запаздывания конца крыла в прямом полёте и вираже.

**0.3107 · R55.** [Доставка событий AIR при воспроизведении](../flashVM/doc/FVM_FRE_EXTENSION_PUBLISH.ru.md). После успешного продвижения fvm_advance доставляет до одного уведомления с чередованием экземпляров AS3 и расширений.

**0.3106 · R55.** [Создание и завершение ExtensionContext в AIR](../flashVM/doc/FVM_FRE_EXTENSION_PUBLISH.ru.md). Хост явно публикует ID только в своей VM и задаёт число одновременных экземпляров AS3.

**0.3105 · R55.** [FlashVM и DisVM в двух процессах](../flashVM/doc/G8_LOCAL_BRIDGE.ru.md). Метка flashvm-g8-local выбирает 90 локальных проверок CTest. В набор входят вызовы в обе стороны, каналы, VFS, запуск и срок жизни модулей.

**0.3104 · R55.** [Общее свойство actionScriptData для AS3 и FRE](../flashVM/doc/FVM_FRE_CONTEXT_OBJECT.ru.md). Обычное и вычисляемое имя дают доступ к тому же значению контекста, что и функции FRE. Ошибка записи сохраняет прежнее значение.

**0.3103 · Вызовы через ветвления x64.** Числовые вызовы до и после схождения ветвей выполняются в одном регистровом участке. [Регистровый JIT](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md) · [Замеры вкладок](../ide/as3/MEASURE.ru.md).

**0.3102 · IDE.** [Несколько клипов GLB для модели SMD](../ide/tutorials/viewer-motion.ru.md). Откройте «Движение…» один раз. Команда «Клип+» переключает клипы файла без повторной передачи из VFS.

**0.3101 · R55.** [Срок жизни экспортированных функций C и DisVM](../flashVM/doc/NATIVE_API.ru.md). После отзыва группы брокер удаляет её цели, включая закрытые методы DisVM. При отказе записи сохраняются. Повторный экспорт отозванной функции отклоняется.

**0.3100 · R55.** [Отзыв экспортированных функций FRE при закрытии контекста](../flashVM/doc/FVM_FRE_CONTEXT_DISPOSE.ru.md). После возврата кучи закрытие контекста удаляет из брокера его диспетчер и именованные функции. Другие контексты продолжают работать.

**0.3099 · R55.** [Вызовы AS3 и события на одном объекте FRE](../flashVM/doc/FVM_FRE_CONTEXT_OBJECT.ru.md). Хост может передать гостю EventDispatcher с методом call(name, ...) или отдельную отзываемую Function.

**0.3098 · R55.** [Связь ANE с зарегистрированным расширением FRE](../flashVM/doc/FVM_FRE_EXTENSION_OPEN_ANE.ru.md). До входа в инициализатор проверяются пара SWF и нативного образа, платформа и регистрация хоста.

**0.3097 · R17.** [Кубическое движение GLB](../flashVM/doc/STYX_TERMINAL_PREVIEW_MOTION_GLB.ru.md). ModelIO и просмотрщик AS3 сохраняют производные при объединении шкал времени. Нырок использует кубические каналы переноса и вращения.

**0.3096 · IDE.** [Косатка и акула-молот](../ide/as3/models/README.ru.md). Сравните вертикальную и боковую работу хвоста в двух движениях swim и dive.

**0.3095 · R55.** [Отрисовка BitmapData из расширения](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). Можно задать матрицу, цвет, смешивание, обрезку и сглаживание. Пиксели обрабатывает тот же код, что в AVM2.

**0.3094 · IDE.** [Воспроизведение из открытого GLB](../ide/tutorials/viewer-motion.ru.md). Кнопки «Пуск» и «Клип+» используют уже полученный GLB со скелетом. «Движение…» читает файл заново.

**0.3093 · x64 и MouseDown.** Зависимые вызовы через присваивания и сравнения. Проверка типа служебных объектов без временных строк. [Регистровый JIT](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md) · [Замеры вкладок](../ide/as3/MEASURE.ru.md).

**0.3092 · IDE.** [Диагностика задержек при воспроизведении](../ide/tutorials/viewer-motion.ru.md). Парный тест записывает последний этап и номер клипа. При длительном ожидании можно сохранить снимок всего тестового окна.

**0.3091 · R55.** [Тип Matrix в адаптере FRE](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). Создание, чтение и запись шести коэффициентов. Для одиннадцати методов доступны расчёты композиции и прямоугольников AVM2 и встроенное аффинное преобразование.

**0.3090 · R17.** [Независимые шкалы анимации GLB](../flashVM/doc/STYX_TERMINAL_PREVIEW_MOTION_GLB.ru.md). Объединение до 256 разных меток сохраняет начальные паузы. У каждой кости можно независимо задать STEP и LINEAR для переноса и поворота.

**0.3089 · R55.** [Свойства геометрии в FRE](../flashVM/doc/FREGETOBJECTPROPERTY.ru.md). Чтение Point.length и BitmapData.rect. Чтение и запись краёв, углов и размера прямоугольника с одновременным обновлением координат.

**0.3088 · R17.** [Встроенные движения GLB](../flashVM/doc/STYX_TERMINAL_PREVIEW_MOTION_GLB.ru.md). Повторный выбор того же GLB через «Движение» включает следующий клип. В семи моделях со скелетом теперь по два клипа.

**0.3087 · R55.** [Методы Point и Rectangle в FRE](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). Шесть методов точки и четырнадцать методов прямоугольника. Вычисление границ и нормализация общие с AVM2.

**0.3086 · x64 и ввод.** Цепочки числовых вызовов в машинном блоке и сокращение выделений при обработке ввода. [Регистровый JIT](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md) · [Замеры вкладок](../ide/as3/MEASURE.ru.md).

**0.3085 · IDE.** [Рыжая лиса и прыгающий заяц](../ide/as3/models/README.ru.md). Пять четвероногих в SMD и GLB со скелетом. У каждого два отдельных движения в BVH, SMD и MD5Anim.

**0.3084 · R17.** [Отрисовка предпросмотра на CPU](../flashVM/doc/AVM2_BITMAPDATA_DRAW_MODEL_3D.ru.md). Для упакованных треугольников действуют те же правила отсечения, вывода пикселей и учёта работы, что и для индексного пути.

**0.3083 · R17.** [Анимация GLB в IDE](../flashVM/doc/STYX_TERMINAL_PREVIEW_MODEL_GLB.ru.md). Общий диалог открывает сетку со скелетом и встроенными цветами. Подключайте отдельное движение BVH, SMD или MD5Anim и используйте прямую и обратную кинематику.

**0.3082 · R17.** [Скелеты GLB в ModelIO](../common/modelio/doc/modelio_gltf_decode_skin.ru.md). Один вызов читает исходную иерархию, взвешенную сетку и срез карты цвета. Статический импорт сохраняет прежние проверки.

**0.3081 · R55.** [Свойства ColorTransform в FRE](../flashVM/doc/FREGETOBJECTPROPERTY.ru.md). Локальное расширение может читать и менять восемь полей RGBA и упакованный цвет, объединять преобразования через concat и применять их к BitmapData.

**0.3080 · IDE.** [Клипы MD5Anim для скелетов SMD](../ide/tutorials/viewer-motion.ru.md). Общий диалог «Движение…» открывает разреженные дорожки версии 10. Генератор добавляет бассета и по два клипа MD5Anim для каждого из шести скелетов.

**0.3079 · R55.** [BitmapData.colorTransform из FRE](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). Расширение может создать локальный ColorTransform и применить его к области растра тем же кодом, что и AVM2.

**0.3078 · x64.** Числовые методы с циклами и ранними возвратами в машинном участке вызывающего. [Дорожная карта](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md) · [Замеры вкладок](../ide/as3/MEASURE.ru.md).

**0.3077 · 3D.** [Общие точки соседних треугольников SMD](../flashVM/doc/AVM2_BITMAPDATA_SET_SMD_SKIN_3D.ru.md). При совпадении координат и весов поза и программная проекция рассчитываются один раз. Цвета и нормали граней сохраняются отдельно.

**0.3076 · IDE.** [Сортировка каталога за один нативный вызов](../ide/as3/FILE_DIALOG.ru.md). Общий диалог сортирует небольшие выборки по любому столбцу. Для больших каталогов сохраняется отбор через кучу.

**0.3075 · IDE.** [Передача моделей в UTF-8](../ide/as3/FILE_DIALOG.ru.md). Для больших текстовых моделей служба формирует обычные записи из байтов VFS без полного перекодирования в Limbo.

**0.3074 · R55.** [Индексация строк AVM2 и большие модели](../flashVM/doc/STRING_ENCODING_STORAGE.ru.md). Поиск и срезы работают с исходными байтами. Общий диалог IDE загружает SMD из 109 728 треугольников и воспроизводит отдельные движения BVH и SMD.

**0.3073 · IDE.** [Поток записей в общий просмотрщик](../ide/as3/FILE_DIALOG.ru.md). Одна сборка снимка, наблюдаемый прогресс и операции над ASCII с длиной; приёмка высокополигональной модели и автоматический bulk остаются открытыми.

**0.3072 · x64.** [Встраивание числовых методов и передача результата в Graphics](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md). [Проверка вкладок в трёх режимах](../ide/as3/MEASURE.ru.md).

**0.3071 · IDE.** [Ускорение общего файлового диалога и загрузки моделей](../ide/as3/FILE_DIALOG.ru.md). Нативное сопоставление масок, расчёт UTC без перебора лет, сохранение строк, объединение набора за 120 мс и наблюдаемый ход передачи.

**0.3070 · x64.** [Цепочки присваиваний и переходы после чтения свойства](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md). [Обновление границ по изменениям, глубины клипов и время выбора вкладок](../ide/as3/MEASURE.ru.md).

**0.3069 · R17/ModelIO.** [Нативная геометрия SMD](../flashVM/doc/AVM2_BITMAPDATA_SET_SMD_SKIN_3D.ru.md). Разобрать прямо в сохранённую сетку с весами без объектов AS на каждую вершину.

**0.3068 · R54.** [Дополнительные каналы UniBus по объёму](../lib/styxrpc/MESSAGE_LANES.ru.md). Адаптивный выбор по байтам, очереди, возрасту и RTT. Существующий [64-битный поток байтов](../lib/styxrpc/BULK_CONTROL.ru.md) предназначен для больших логических передач; обычный Channel и чтение моделей IDE ещё должны автоматически выбирать этот путь. Не фиксировать 16 МиБ как предел логической передачи; память, буферы в полёте, адресное пространство и ресурсы назначения — отдельные условия допуска.

**0.3067 · IDE.** [Движения SMD](../ide/tutorials/viewer-motion.ru.md). Подключение отдельных SMD 1 с движением скелета в исходных единицах модели, условные 30 Гц; генератор примеров создаёт SMD наряду с BVH.

**0.3066 · x64.** [Сравнения в регистрах и прямое чтение свойств](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md). [Дерево границ, переключение редакторов и задержки мыши](../ide/as3/MEASURE.ru.md).

**0.3065 · IDE.** [Передача крупных моделей через VFS](../ide/as3/FILE_DIALOG.ru.md). Укрупнённые порции чтения и счётная передача через локальный канал. Обычный обмен редактора не меняется.

**0.3064 · IDE.** [Цельные сетки животных и детальная женская модель из исходников](../ide/as3/models/README.ru.md). По два BVH-клипа на риг, стресс-вариант 109728 треугольников и отдельные GLB с текстурой и скелетом.

**0.3063 · IDE.** [Отдельные BVH-движения](../ide/tutorials/viewer-motion.ru.md). Совместимость рига, время, поиск кадра и циклическое воспроизведение; конвертация BIP открыта.

**0.3062 · x64.** [Сравнения и переходы без стека AVM2](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md) и [разбор задержек от щелчка до захвата кадра](../ide/as3/MEASURE.ru.md).

**0.3061 · IDE.** [Большие файлы кода и моделей](../ide/as3/FILE_DIALOG.ru.md). Общая файловая служба сверяет байты UTF-8 и кодирует двоичные модели блоками, если их поддерживает DisVM.

**0.3060 · R27/R30.** [Пределы буфера Context3D](../flashVM/doc/AVM2_CONTEXT3D_BUFFER_LIMITS.ru.md). Начиная со SWF26 можно независимо ограничить каждую сторону при настройке буфера и изменении масштаба.

**0.3059 · IDE.** [Сохранение сценария кадра после отладки](../ide/as3/MEASURE.ru.md). Тест SDL теперь выбирает «Сохранить» в меню «Файлы» и сверяет изменённый код AS1 или AS3 вместе с двумя другими сценариями.

**0.3058 · R17.** [Повторный показ модели без пересчёта проекции](../flashVM/doc/MODEL_TEXTURE.ru.md). Просмотрщик AS3 пропускает проверенный расчёт для неизменной позы. Добавлены отдельные проверки автоматического выбора и аппаратного вывода.

**0.3057 · x64.** [Переход из цикла в Graphics](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md) и [замеры вкладок](../ide/as3/MEASURE.ru.md). В [Steps.as3](../ide/DEBUGGER.ru.md) шаг со строки 26 при total = 3 ведёт сразу на 29.

**0.3056 · R04–R05.** [Проективная растеризация от SWF 10 до 43](../flashVM/doc/AVM2_SPATIAL_RENDER.ru.md). Собственный компилятор собирает три сцены с камерой для каждой версии в диапазоне. SWF 9 должен отклонить GraphicsPathCommand до trace.

**0.3055 · R55.** [Генерация текстур Перлина через FRE](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). AS3 и нативные вызовы используют одинаковые сдвиги октав и один общий градиент на три канала в режиме серого.

**0.3054 · R55.** [Продолжение BitmapData.pixelDissolve из нативного расширения](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). AS3 и FRE обходят пиксели в одном порядке. Следующему вызову можно передать возвращённое состояние.

**0.3053 · R55.** [Генерация шума в растре через FRE](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). Нативный вызов использует общий со скриптами генератор пикселей и публикует только готовое изображение.

**0.3052 · IDE.** [Проверка обеих полос прокрутки и отметок редактора](../ide/as3/MEASURE.ru.md). Тест SDL отслеживает область исходника над кнопками «Пуск» и «Отладка» и после копирования продолжает ввод без лишней перерисовки.

**0.3051 · R04–R05.** [Сборка фильмов с растрами и фильтрами](../flashVM/doc/AVM2_BITMAP_TIMER.ru.md). Нативный компилятор разбирает неявный this, функции пакета и объекты в блоках. Фильмы проверяются в обоих режимах VM.

**0.3050 · x64.** [Регистровый JIT и Graphics](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md). Как передать вычисленные координаты в Graphics и когда доступ через shape.graphics требует исходного обработчика.

**0.3049 · R17.** [Одна проверка проекции для прямого вывода](../flashVM/doc/MODEL_TEXTURE.ru.md). Просмотрщик AS3 проецирует общие вершины по одному разу. При совпадении параметров вывод в текстуру GLES использует результат проверки.

**0.3048 · R55.** [Замена каналов BitmapData из расширений](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). Нативные массивы и AS3 используют общий снимок после отсечения, сложение цветов и округление альфы Flash.

**0.3047 · R55.** [Пересечение пикселей в FRE](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). AS3 и нативные обработчики используют общую проверку альфы в области пересечения для точек, прямоугольников и пар растров.

**0.3046 · IDE.** [Проверка прокрутки при Ctrl+O и Esc](../ide/DESKTOP-PAIRED.ru.md). Тест AS3 проверяет общий диалог и видимый верх сцены, а после закрытия повторно проверяет открывшуюся часть сцены.

**0.3045 · R17.** [Анимированный каркас в GLES3](../flashVM/doc/MODEL_TEXTURE.ru.md). При смене заливки и каркаса сохраняются сетка и текущие матрицы костей.

**0.3044 · IDE.** [Глобальная справка из оглавления уроков](../ide/GLOBAL-HELP-FORMATS.ru.md). Ридер AS3 находит оглавление по ключу из поставки. Совпадения в заголовках появляются до завершения полнотекстового поиска.

**0.3043 · R55.** [Сравнение изображений в нативном расширении](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). AS3 и FRE используют общий алгоритм. Совпадающие блоки пропускаются без поканальных вычислений. Растр результата нужен только при отличиях пикселей.

**0.3042 · R23 / R47.** [Переносимые 32-битные границы](../flashVM/doc/AVM2_BYTE_ARRAY_ATOMIC_LENGTH.ru.md). CAS в ByteArray, выбор непосредственных операндов AMD64 и адаптеры StyxRPC используют общие числовые границы, включая сборки C++98 без макросов C99.

**0.3041 · R04–R05.** [Сборка проецируемых сеток из AS3](../flashVM/doc/AVM2_SPATIAL_RENDER.ru.md). Штатный компилятор распознаёт графические классы SWF 10 и преобразования Vector. CTest сверяет маску и отсечение текстурированных треугольников у камеры при прямом выводе и повторе записи.

**0.3040 · R17.** [Частичное обновление интерфейса вокруг 3D](../flashVM/doc/MODEL_TEXTURE.ru.md). SDL показывает каждую новую позу модели и передаёт в текстуры только изменившиеся полосы двух слоёв рабочего стола.

**0.3039.** [Скелет, IK и деформация GLES3](../ide/tutorials/viewer-3d-rig.ru.md) и [вычисление координат Graphics в XMM](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md). Обновите FlashVM и desktop-view-as3.swf вместе.

**0.3038 · R49–R51.** [Сборка и запуск исходников AIR](../flashVM/doc/AIR_RUNTIME.ru.md). Компилятор AS3 и тестовый проигрыватель поддерживают явный выбор AIR SWF 44, 50 и 51. Пример для AIR 51 редактирует двоичный пакет и проверяет его текстовое представление.

**0.3037 · R49–R51.** [Явная сборка AIR в SWL 0.3.57](../flashVM/doc/AIR_RUNTIME.ru.md). ABC 46.16 со сценой и ресурсами SWC или без них можно связать в AIR SWF 44, 50 и 51. Диапазон Player сохранён от 9 до 43.

**0.3036 · R45.** [Сборка примера для SWF 9–43](../flashVM/doc/SWF43_SUBSET.ru.md). Сцену можно настраивать для всех версий Player, доступных компилятору AS3. Проверка сверяет версию в заголовке и трассу пикселей с оптимизацией и без неё.

**0.3035 · R55.** [BitmapData.threshold для нативных расширений](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md). ActionScript и FRE сравнивают пиксели по маске одним алгоритмом. Перекрывающиеся области обрабатываются без копии пикселей. Клонирование модели учитывает память точек и граней скелетной сетки.

**0.3034 · R17.** [Пределы счётчиков и барьеры в C++98](../flashVM/doc/MODEL_TEXTURE.ru.md). Ожидание на GPU и насыщение счётчиков работают без несовместимых макросов SDK.

**0.3033 · R54.** [Смена фильтра ввода DisVM](../flashVM/doc/STYX_RPC_PLAYER_INPUT.ru.md). Выбор клавиатуры, мыши и касаний в пределах разрешённых при запуске устройств с учётом паузы и возобновления.

**0.3032 · R17.** [Прямой вывод SDL в просмотрщике AS3](../flashVM/doc/MODEL_TEXTURE.ru.md). Общий контекст EGL выводит сетку между рабочим столом и перекрывающими элементами.

**0.3031 · R17.** [Вывод в текстуру хоста GLES3](../flashVM/doc/MODEL_TEXTURE.ru.md). Прямое рисование без чтения пикселей и копирования цветового буфера.

**0.3030.** [Аргументы Graphics в JIT x64](../flashVM/doc/REGISTER_JIT_ROADMAP.ru.md), [позы SMD](../ide/tutorials/viewer-3d-rig.ru.md) и [навигация во время поиска](../ide/as3/FILE_DIALOG.ru.md). Обновляйте FlashVM, desktop-ide.dis и desktop-view-as3.swf вместе.

**0.3029 · R55.** [Поиск границ цвета в BitmapData через FRE](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md#bitmapdata). Метод getColorBoundsRect возвращает независимый Rectangle.

**0.3028 · R54.** [Фильтр клавиатуры, мыши и касаний DisVM](../flashVM/doc/STYX_RPC_PLAYER_INPUT.ru.md#фильтр-ввода-disvm).

**0.3027 · R17.** [Открытие текстового STL через ModelIO](../ide/tutorials/viewer-3d-stl.ru.md). Общая сетка CPU и GLES, текст остаётся доступен для копирования.

**0.3025 · R17.** [Камера 3D в IDE](../ide/tutorials/viewer-3d.ru.md). Один вывод за проход ввода при вращении, сдвиге, масштабировании и смене позы. Физический GPU и прямая композиция SDL остаются открыты.

**0.3024 · R55.** [Обмен пикселями BitmapData и ByteArray через FRE](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md#bitmapdata). getPixels и setPixels используют общий с AVM2 код ARGB.

**0.3023 · R55.** [Каналы BitmapData через FRE](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md#bitmapdata). Методы copyChannel и merge используют общий с ActionScript обход без временного растра.

**0.3022 · R17.** [Освещение вершин GLB и PLY на CPU и GLES](../flashVM/doc/STYX_TERMINAL_PREVIEW_GLB.ru.md). Текстуры и анимация GLB остаются открыты.

[Точки останова и пошаговая отладка Steps.as3](../ide/DEBUGGER.ru.md#пример-stepsas3)

[Общий диалог файлов](../ide/as3/FILE_DIALOG.ru.md) — история папок и выбор вида с клавиатуры.

**0.3018 · R17.** [Буфер глубины GLES3 по требованию и повторное использование индексов рёбер](../flashVM/doc/AVM2_BITMAPDATA_DRAW_MODEL_3D.ru.md).

**0.3017 · R55.** [Point и Rectangle](../flashVM/doc/FRENEWOBJECT.ru.md) для [fillRect и copyPixels](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md#bitmapdata) с отсечением, альфа-маской и перекрытием.

[Цветные модели PLY в IDE](../ide/tutorials/viewer-3d-ply.ru.md)

[Общие проекции вершин для CPU и GLES](../flashVM/doc/AVM2_BITMAPDATA_DRAW_MODEL_3D.ru.md)

Кодировки ByteArray из расширений через [FRECallObjectMethod](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md#bytearray)

Сжатие ByteArray из расширений через [FRECallObjectMethod](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md#bytearray)

[Двоичный STL в IDE](../ide/tutorials/viewer-3d-stl.ru.md)

**0.3010 · R17.** [Цвета GLB в просмотрщике и миниатюрах](../flashVM/doc/STYX_TERMINAL_PREVIEW_GLB.ru.md)

[Операции с BitmapData из расширения FRE](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md#bitmapdata)

[Проверка 3D-драйвера IDE](../flashVM/doc/STYX_RPC_PLAYER.ru.md#mesh-renderer)

[Миниатюры изображений и моделей](../ide/as3/FILE_DIALOG.ru.md)

[Доступ FRE к пикселям BitmapData](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md)

[GLB в IDE через StyxTerminal.previewGLB](../flashVM/doc/STYX_TERMINAL_PREVIEW_GLB.ru.md)

[Общий файловый диалог IDE и плеера](../ide/as3/FILE_DIALOG.ru.md)

[BitmapData.drawModelWire3D](../flashVM/doc/AVM2_BITMAPDATA_DRAW_MODEL_WIRE_3D.ru.md)

[Прямой вывод 3D в общую текстуру GLES3](../flashVM/doc/MODEL_TEXTURE.ru.md)

[FRECallObjectMethod · 22 метода ByteArray, включая числа, UTF-8 и перенос диапазонов](../flashVM/doc/FRECALLOBJECTMETHOD.ru.md)

[Нативный импорт GLB](../flashVM/doc/FVM_BITMAP_SET_MODEL_GLB.ru.md)

[ModelIO · Объединение GLB-сцены](../common/modelio/doc/modelio_gltf_decode_scene_geometry.ru.md)

[R55 · Именованные конструкторы Object/Array/ByteArray/BitmapData FRE](../flashVM/doc/FRENEWOBJECT.ru.md) · [ModelIO · Преобразование статических экземпляров GLB](../common/modelio/doc/modelio_gltf_bake_mesh.ru.md).

[BitmapData.drawMesh3D](../flashVM/doc/AVM2_BITMAPDATA_DRAW_MESH_3D.ru.md) · [fvm_stage3d_mesh_renderer_info](../flashVM/doc/FVM_STAGE3D_MESH_RENDERER_INFO.ru.md)

[FREAcquireByteArray](../flashVM/doc/FREACQUIREBYTEARRAY.ru.md) · [FREReleaseByteArray](../flashVM/doc/FRERELEASEBYTEARRAY.ru.md)

[FREAcquireBitmapData](../flashVM/doc/FREACQUIREBITMAPDATA.ru.md) · [FREAcquireBitmapData2](../flashVM/doc/FREACQUIREBITMAPDATA2.ru.md) · [FREInvalidateBitmapDataRect](../flashVM/doc/FREINVALIDATEBITMAPDATARECT.ru.md) · [FREReleaseBitmapData](../flashVM/doc/FRERELEASEBITMAPDATA.ru.md)

[FREGetArrayLength](../flashVM/doc/FREGETARRAYLENGTH.ru.md) · [FREGetArrayElementAt](../flashVM/doc/FREGETARRAYELEMENTAT.ru.md) · [FRESetArrayLength](../flashVM/doc/FRESETARRAYLENGTH.ru.md) · [FRESetArrayElementAt](../flashVM/doc/FRESETARRAYELEMENTAT.ru.md)

[FREGetObjectProperty](../flashVM/doc/FREGETOBJECTPROPERTY.ru.md) · [FRESetObjectProperty](../flashVM/doc/FRESETOBJECTPROPERTY.ru.md)

[R17 · Выбор GPU/CPU при запуске](../flashVM/doc/STAGE3D_RUNTIME_RENDERERS.ru.md) · [Просмотр 3D](../ide/tutorials/viewer-3d.ru.md).

[R55 · Точные целые числа в FRE](../flashVM/doc/FRE_ADAPTER.ru.md#integers).

[R55 · Асинхронные события FRE в AVM2](../flashVM/doc/FRE_ADAPTER.ru.md#status).

[R55 · Сохранение значений ActionScript между вызовами FRE](../flashVM/doc/FRE_ADAPTER.ru.md#script-data).

[R55 · Обработчики FRE и отзыв функций](../flashVM/doc/FRE_ADAPTER.ru.md) · [C89](../flashVM/tests/fre_example.c).

[Поверхность GLB и пять карт PBR](../common/modelio/doc/modelio_gltf_decode_surface.ru.md). Сетка принадлежит вызывающему, встроенные изображения заимствуют исходный GLB. Поддержан TEXCOORD_0. Декодирование пикселей и отображение остаются открытыми.

[R55 · Библиотеки ANE для выбранной платформы](../flashVM/doc/FVM_ANE_READ_LIBRARY.ru.md).

[R55: Выбор метаданных платформы ANE](../flashVM/doc/FVM_ANE_SELECT_PLATFORM.ru.md).

[R55: Чтение XML-дескриптора ANE](../flashVM/doc/FVM_ANE_READ_DESCRIPTOR.ru.md).

[Заимствованный срез встроенного изображения GLB](../common/modelio/doc/modelio_gltf_view_image.ru.md) — Объявленный тип PNG/JPEG и ограниченный диапазон BIN, без открытия URI и декодирования пикселей.

[R16: привязка атрибутов AS3](../flashVM/doc/AVM2_CONTEXT3D_SET_VERTEX_BUFFER.ru.md).

[R16: атрибуты вершин и вызов AGAL](../flashVM/doc/GRAPHICS_VERTEX.ru.md).

[R16: выбор программы и константы AS3](../flashVM/doc/AVM2_STAGE3D_PROGRAMS.ru.md).

[R16: привязка программы и банки констант](../flashVM/doc/FVM_GRAPHICS_PROGRAM_BIND.ru.md).

[Программы AS3 (R14)](../flashVM/doc/AVM2_STAGE3D_PROGRAMS.ru.md).


[Нативные программы AGAL1 (R14/R15)](../flashVM/doc/GRAPHICS_PROGRAM.ru.md) · [Пример C90](../flashVM/examples/embedding/graphics_program/README.ru.md).


[Таблица нативного C API v1 (R55)](../flashVM/doc/NATIVE_API.ru.md) · [Туториал C89](../flashVM/examples/extending/native_api/README.ru.md).

[Бинарный текст Base64/hex: общий C API (R53)](../flashVM/doc/BINARY_TEXT.ru.md) · [Туториал C90](../flashVM/examples/embedding/binary_text/README.ru.md).

[Импорт raw ATF DXT/ETC1/PVRTC1/ETC2 RGB и альфы](../flashVM/doc/GRAPHICS_ATF.ru.md). [Независимое декодирование и публикация ATF](../flashVM/doc/FVM_GRAPHICS_ATF_IMAGE_DECODE.ru.md). [Ограниченная фоновая очередь ATF](../flashVM/doc/FVM_GRAPHICS_ATF_QUEUE_CREATE.ru.md). [AS3: sync/async загрузка COMPRESSED и textureReady](../flashVM/doc/AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.ru.md). [Кодировки текстур](../flashVM/doc/FVM_GRAPHICS_TEXTURE_CREATE_ENCODED.ru.md). [Хранилище текстур RGBA8](../flashVM/doc/GRAPHICS_TEXTURE.ru.md). [Эталонный сэмплер RGBA8](../flashVM/doc/GRAPHICS_SAMPLER.ru.md). [AGAL tex и слоты](../flashVM/doc/GRAPHICS_AGAL_TEXTURE.ru.md). [Нативный вывод в текстуру](../flashVM/doc/GRAPHICS_RENDER_TEXTURE.ru.md). [Нативные диапазоны mip ATF](../flashVM/doc/FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE_AT.ru.md).

[Выбор графических провайдеров](../flashVM/doc/GRAPHICS_BACKEND_CHOICES.ru.md).
[ModelIO и обмен 3D-моделями](../common/modelio/README.ru.md) ([архитектура, STEP и план AS-просмотрщика](../common/modelio/doc/ARCHITECTURE.ru.md)). [STEPcode: сборка по умолчанию, схемы на C и нативный обмен](../external/stepcode/README.ru.md). [API и туториал OBJ](../common/modelio/doc/OBJ.ru.md). [Триангуляция OBJ](../common/modelio/doc/modelio_obj_triangulate.ru.md). [PLY: чтение и запись многоугольников/точек, UV вершин/углов, нормали/RGBA граней и явные рёбра](../common/modelio/doc/PLY.ru.md). [Материалы MTL: чтение, запись, типизированные опции карт и поиск](../common/modelio/doc/MTL.ru.md). [Контейнер GLB 2.0: чтение/запись и пример](../common/modelio/doc/GLB.ru.md). [Извлечение примитива glTF](../common/modelio/doc/GLTF.ru.md). [Экспорт сетки GLB](../common/modelio/doc/modelio_gltf_encode_mesh.ru.md). [Метаданные статической GLB-сцены](../common/modelio/doc/modelio_gltf_decode_scene.ru.md).
[Графические зависимости из исходников](../external/graphics/README.ru.md).

[Графическое устройство: C ABI R12](../flashVM/doc/GRAPHICS_DEVICE.ru.md) · [Пример](../flashVM/examples/embedding/graphics_device/README.ru.md). [Эталонная multisampling](../flashVM/doc/GRAPHICS_MULTISAMPLE.ru.md).
[Пакет команд графического устройства](../flashVM/doc/FVM_GRAPHICS_DEVICE_SUBMIT.ru.md).
[Типизированные графические буферы](../flashVM/doc/FVM_GRAPHICS_BUFFER_CREATE_TYPED.ru.md) · [Учебный пример](../flashVM/examples/embedding/graphics_buffers/README.ru.md).
[Stage3D и Context3D](../flashVM/doc/AVM2_STAGE3D.ru.md) · [Учебный пример](../flashVM/examples/actionscript/swf13_stage3d/README.ru.md) · [Info](../flashVM/doc/FVM_STAGE3D_INFO.ru.md) · [Readback](../flashVM/doc/FVM_STAGE3D_READBACK.ru.md) · [Stencil](../flashVM/doc/AVM2_CONTEXT3D_STENCIL.ru.md).
[Буферы геометрии AS3](../flashVM/doc/AVM2_STAGE3D_BUFFERS.ru.md).
[RectangleTexture](../flashVM/doc/AVM2_RECTANGLE_TEXTURE.ru.md) · [Текстуры AS3](../flashVM/doc/AVM2_STAGE3D_TEXTURES.ru.md) · [Layout](../flashVM/doc/FVM_GRAPHICS_TEXTURE_LAYOUT.ru.md).
[Состояние pipeline](../flashVM/doc/FVM_GRAPHICS_DEVICE_SET_PIPELINE.ru.md).
[MovieClip.isPlaying и кубический GraphicsPath FP11.0](../flashVM/doc/AVM2_TIMELINE_PATHS.ru.md) · [Пример](../flashVM/examples/actionscript/swf13_timeline_paths/README.ru.md).
[System GC hint FP11.0](../flashVM/doc/AVM2_GC_HINT.ru.md) · [Урок](../flashVM/examples/actionscript/swf13_gc_hint/README.ru.md).

[NetStream.dispose FP11.0](../flashVM/doc/AVM2_NET_STREAM_DISPOSE.ru.md) · [Урок](../flashVM/examples/actionscript/swf13_net_stream_dispose/README.ru.md).

[Удаление диапазона сцены FP11.0](../flashVM/doc/AVM2_REMOVE_CHILDREN.ru.md) · [Урок](../flashVM/examples/actionscript/swf13_remove_children/README.ru.md).

[Допуск аппаратных FFT и DMA](../flashVM/doc/COMPUTE_PROVIDER.ru.md).

[Ускорение вычислений при запуске](../flashVM/doc/COMPUTE_ACCELERATION.ru.md).

[Enhanced microphone FP10.3](../flashVM/doc/AVM2_MICROPHONE_ENHANCED.ru.md).
[Подсказка bufferUsage](../flashVM/doc/AVM2_CONTEXT3D_BUFFER_USAGE.ru.md) · [Согласование профилей Stage3D](../flashVM/doc/AVM2_STAGE3D_PROFILE_MATCHING.ru.md) · [stopAllMovieClips](../flashVM/doc/AVM2_STOP_ALL_MOVIE_CLIPS.ru.md) · [Постепенная загрузка mip](../flashVM/doc/AVM2_STAGE3D_STREAMING.ru.md) · [Ограниченный профиль Stage3D](../flashVM/doc/AVM2_CONTEXT3D_PROFILE.ru.md) · [Нативные потребители ByteArray](../flashVM/doc/AVM2_BYTE_ARRAY_NATIVE_CONSUMERS.ru.md) · [Shared ByteArray codecs](../flashVM/doc/AVM2_BYTE_ARRAY_SHARED_CODECS.ru.md) · [ByteArray.shareable](../flashVM/doc/AVM2_BYTE_ARRAY_SHAREABLE.ru.md) · [ByteArray CAS](../flashVM/doc/AVM2_BYTE_ARRAY_ATOMIC.ru.md) · [Mutex/Condition](../flashVM/doc/AVM2_STANDARD_SYNC.ru.md) · [MessageChannel](../flashVM/doc/AVM2_MESSAGE_CHANNEL.ru.md) · [Стандартные Worker](../flashVM/doc/AVM2_STANDARD_WORKERS.ru.md) · [Сжатие ByteArray](../flashVM/doc/AVM2_BYTE_ARRAY_COMPRESSION.ru.md) · [StageVideo.attachCamera](../flashVM/doc/AVM2_STAGE_VIDEO_ATTACH_CAMERA.ru.md) · [Гостевой COMPRESSED_ALPHA](../flashVM/doc/AVM2_CONTEXT3D_TEXTURE_FORMAT.ru.md) · [ATF v2 для SWF21+](../flashVM/doc/AVM2_STAGE3D_ATF_V2.ru.md) · [Подмножество SWF21–24](../flashVM/doc/SWF24_SUBSET.ru.md) · [Подмножество SWF18–20](../flashVM/doc/SWF20_SUBSET.ru.md) · [Подмножество SWF14–17](../flashVM/doc/SWF17_SUBSET.ru.md) · [ZWS SWF13](../flashVM/doc/SWF13_ZWS.ru.md) · [Кодировщик линкера](../linker/swl_encode_zws.ru.md) · [Пример с исходниками](../flashVM/examples/actionscript/swf13_zws/README.ru.md)

[English](GLOBAL_HELP.md) · [Проект](../README.ru.md) · [IDE](../ide/README.ru.md)

Единое дерево навигации автоматически собирается из документации проекта.
Исходные Markdown-файлы остаются первичными; самостоятельно распространяемые
компоненты сохраняют свои README, просмотрщик документации и справочник API.

## Оглавление по компонентам

- [Сборка и установка](../BUILDING.ru.md), [нативная сборка](../BUILD-NATIVE.ru.md), [первые шаги](../README-FIRSTSTEPS.md)
- [Плеер FlashVM](../flashVM/README.ru.md), [указатель C API](../flashVM/doc/API_INDEX.ru.md), [история SWF и Player](../flashVM/doc/SWF_HISTORY.ru.md), [роадмап R01–R55](../flashVM/doc/SWF13_3D_ROADMAP.ru.md), [AIR и SWF 44–51: R49–R55, C ABI, DisVM и ANE/FRE](../flashVM/doc/AIR_COMPATIBILITY_ROADMAP.ru.md), [Автоматический выбор курсора](../flashVM/doc/FVM_INPUT_RESOLVE_CURSOR.ru.md), [CPU-композиция StageVideo](../flashVM/doc/FVM_STAGE_VIDEO_COMPOSITE.ru.md) · [События StageVideo](../flashVM/doc/AVM2_STAGE_VIDEO_EVENTS.ru.md) · [Объекты StageVideo](../flashVM/doc/AVM2_STAGE_VIDEO.ru.md) · [Выборка источника видео](../flashVM/doc/FVM_STAGE_VIDEO_SET_SAMPLING.ru.md) · [Камера StageVideo](../flashVM/doc/FVM_STAGE_VIDEO_ATTACH_CAMERA.ru.md) · [Опора микрофона](../flashVM/doc/FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.ru.md) · [FFT-разделение микрофона](../flashVM/doc/MICROPHONE_SPECTRAL.ru.md)
- [Авторский, связанный, прогрессивный Sound и дорожки SWF через DisVM DQP1](../flashVM/doc/STYX_RPC_PLAYER_AUDIO.ru.md)
- [DisVM](../disVM/README.ru.md), [тома среды исполнения](../disVM/runtime/VFS-VOLUMES.ru.md) · [Служба PCM и аудит драйверов](../disVM/native/media/README.ru.md) · [Урок маунта PCM](../disVM/native/media/TUTORIAL.ru.md) · [PCM-адаптер FlashVM](../flashVM/doc/STYX_RPC_PCM.ru.md) · [Парный микрофон](../flashVM/doc/STYX_RPC_PLAYER_MICROPHONE.ru.md) · [Камера парного плеера](../flashVM/doc/STYX_RPC_PLAYER_CAMERA.ru.md) · [Служба камеры DisVM](../disVM/native/media/CAMERA.ru.md) · [Справочник Microphone.setLoopBack](../flashVM/doc/MICROPHONE_SET_LOOP_BACK.ru.md) · [Асинхронный вывод PCM](../flashVM/doc/STYX_RPC_PCM_ASYNC.ru.md) · [Управляемая PCM-очередь](../flashVM/doc/STYX_RPC_PCM_QUEUE.ru.md) · [PCM worker](../flashVM/doc/STYX_RPC_PCM_QUEUE_WORKER.ru.md) · [Урок](../disVM/native/media/QUEUE_TUTORIAL.ru.md) · [Клавиатура, мышь и касания DVI1](../flashVM/doc/STYX_RPC_PLAYER_INPUT.ru.md) · [Выбор маршрута ввода](../flashVM/doc/STYX_RPC_PLAYER_INPUT.ru.md#выбор-маршрута-ввода) · [Пример парного ввода AVM2](../flashVM/doc/STYX_RPC_PLAYER_INPUT.ru.md#пример-as3--avm2) · [Провайдер и урок Linux evdev](../disVM/native/media/EVDEV.ru.md) · [Провайдер SDL2 и урок](../disVM/native/media/SDL_INPUT.ru.md) · [Парный терминальный ввод](../flashVM/doc/STYX_RPC_TERMINAL_INPUT.ru.md)
- [DesktopIDE](../ide/README.ru.md), [редактор кода](../ide/CODE-EDITOR.ru.md), [справка языков](../ide/reference/README.ru.md), [курс AS3](../ide/as3/course/README.ru.md), [уроки](../ide/tutorials/README.ru.md)
- [Компиляторы](../compiler/README.ru.md), [AS1](../compiler/as1/README.ru.md), [AS2](../compiler/as2/README.ru.md), [AS3](../compiler/as3/README.ru.md), [Limbo](../compiler/limbo/README.ru.md)
- [FIR](../fir/README.ru.md), [линкер](../linker/README.ru.md)
- [Styx](../lib/styx/README.ru.md), [UniBus](../lib/libunibus/README.ru.md), [Styx RPC](../lib/styxrpc/README.ru.md)
- [Физические носители](../remote_phy/README.md), [зависимости](../external/README.md)

В IDE откройте **Help → Уроки → Глобальная справка → Полное оглавление
проекта**. Выберите компонент и каталог; ридер переходит по локальным ссылкам
без сети. **EN** и **RU** открывают соответствующую версию статьи. Если перевод
отсутствует, отображается оригинал с явной пометкой; сборщик не выдумывает
переводы.

**Поиск справки** в рабочем столе AS3 ищет по объявлениям API языков и полному
тексту всех статей выбранного языкового каталога. Ранжированные результаты
поступают частями, пока продолжается поиск по оставшимся томам. В старом
рабочем столе AS2 живые подсказки окна справки используют заголовки, пути,
подзаголовки и ограниченный отрывок; оригиналы статей доступны для чтения.

## Сборка и сопровождение

Из корня проекта с Python 3 (только на этапе сборки):

```sh
python3 ide/build_desktop_help.py out/global-help
python3 ide/tests/check_global_help.py out/global-help
```

Штатная сборка IDE автоматически создаёт эти же тома. После добавления
документов или изменения программы справки пересоберите и установите IDE.
В пакет включена Markdown/RST-документация компонентов, в том числе
хранящиеся в проекте Markdown upstream; загружаемые сторонние подмодули,
результаты сборки, двоичные руководства, произвольный HTML и неподдерживаемые
иллюстрации не преобразуются в статьи IDE. Ссылки на исходники программ и
неподдерживаемые локальные медиа ведут в репозиторий. Поддерживаемые SVG
упаковываются через безопасную проекцию рисунков. Корневой
`python3 view_docs.py` открывает справку проекта и позволяет просматривать
оригинальные исходные файлы.

[Точные цели компиляции SWF9–24](../disVM/compiler/dvm_compile_as3_project_ex.ru.md) · [Worker IDE Dis](../ide/dis/examples/as3-target/README.ru.md).

**0.2778:** [CPU baselineExtended](../flashVM/doc/AVM2_STAGE3D_EXTENDED.ru.md) — явное включение, RGBA8 2D/NPOT до 4096, 13 mip; cube/ATF и GPU не расширены.

**0.2779:** [AGAL wrap U/V](../flashVM/doc/AVM2_STAGE3D_WRAP.ru.md) — SWF24/FP13, независимые оси, 2D; динамический setSamplerStateAt и GPU остаются открыты.

**0.2780:** [Нативное состояние fs](../flashVM/doc/GRAPHICS_PROGRAM_SAMPLER_STATE.ru.md) — bank, ignoresampler, общий preflight и расчёт работы; AS3 допуск ещё открыт.

**0.2781:** [Гостевое состояние fs](../flashVM/doc/AVM2_CONTEXT3D_SET_SAMPLER_STATE.ru.md) — FP11.6/SWF19, три класса, метод и AGAL ignoresampler; оси FP13/SWF24, CPU-подмножество, GPU остаётся открытым.

**0.2782:** [Нативный GameInput](../flashVM/doc/GAME_INPUT_HOST.ru.md) — контекстный реестр, копии, поколения, атомарные снимки; AVM2 и OS-адаптеры открыты.

**0.2783:** [Опрос GameInput AVM2](../flashVM/doc/AVM2_GAME_INPUT.ru.md) — FP11.8/SWF21, три класса, идентичность, enabled и выборки; события, кэш и OS-порты открыты.

**0.2784:** [Типизированный GameInputEvent](../flashVM/doc/AVM2_GAME_INPUT.ru.md) — четвёртый класс FP11.8/SWF21, device, три константы, clone, ручная доставка AS3 и GC; автоматическая доставка хоста, CHANGE, кэш и OS-порты открыты.

**0.2785:** [Автоматические события GameInput](../flashVM/doc/AVM2_GAME_INPUT.ru.md) — deviceAdded/deviceRemoved при опросе владельца, слабые источники, стабильная идентичность и схлопывание снимков; DEVICE_UNUSABLE, CHANGE, sampleInterval, кэш и OS-порты открыты.

**0.2786:** [CHANGE контролов GameInput](../flashVM/doc/AVM2_GAME_INPUT.ru.md) — одно событие на изменённый включённый контрол за тик, включая возврат к прежнему значению; новые выборки отложены, выключение сбрасывает отметки; DEVICE_UNUSABLE, sampleInterval, кэш и OS-порты открыты.

**0.2787:** [События доступности GameInput](../flashVM/doc/AVM2_GAME_INPUT.ru.md) — явная нативная доступность без отключения, типизированный DEVICE_UNUSABLE, стабильная идентичность и восстановление enabled; sampleInterval, кэш, полный исторический порядок событий и OS-порты открыты.

**0.2788:** [Выборки GameInput](../flashVM/doc/AVM2_GAME_INPUT.ru.md) — sampleInterval int, ограниченные сырые предложения с монотонным временем, последняя выборка кадра при нуле и ограничение частоты при положительном интервале, прежняя прямая публикация; кэш и OS-порты открыты.

**0.2896** [Урок «Одна кнопка AS3: C и DisVM»](../ide/tutorials/external-functions.ru.md) — Help → Tutorials → Внешние функции; отдельный исходник Limbo, открытие исходников AS3/Limbo в редакторе и парный запуск.

**0.2895** [Одна кнопка AS3 со сменными обработчиками C и DisVM](../flashVM/examples/embedding/lease_button/README.ru.md) — Исходник SWF, настоящая DSO, DisVM, переключение и отзыв функций: урок с кликами и двумя режимами VM.

**0.2889** [Передача функций локальных модулей и DisVM без глобальных имён](../flashVM/doc/AIR_RUNTIME.ru.md#native-private).

**0.2885:** [Нативные lease-callbacks String.replace](../flashVM/doc/AIR_RUNTIME.ru.md#native-module-replace).

**0.2884:** [Метаданные текстур и sampler GLB](../common/modelio/doc/modelio_gltf_decode_texture.ru.md) — Индексы изображения и sampler, точные фильтры и повтор U/V, без загрузки ресурсов.

**0.2883:** [Таймеры AS3 с нативными lease-функциями](../flashVM/doc/AIR_RUNTIME.ru.md#native-module-timers).

**0.2882:** [Доставка событий AVM2 нативным lease-функциям](../flashVM/doc/AIR_RUNTIME.ru.md#native-module-events).

**0.2880:** [Нативные lease-callbacks Array и Vector](../flashVM/doc/AIR_RUNTIME.ru.md#native-module-collections).

**0.2878:** [Метаданные PBR-материала GLB](../common/modelio/doc/modelio_gltf_decode_material.ru.md) — Значения по умолчанию, пять ссылок на текстуры, строгая проверка и выход вызывающего; без загрузки изображений и рендеринга. [C99](../common/modelio/examples/gltf_material/README.ru.md).

**0.2877:** [Вызов явно переданных нативных функций из AVM2](../flashVM/doc/AIR_RUNTIME.ru.md#native-module-avm2).

**0.2875:** [Камеры GLB и матрицы проекции](../common/modelio/doc/modelio_gltf_decode_camera.ru.md) — Чтение параметров камер C99, конечная/бесконечная перспектива, ортопроекция и проверяемые матрицы независимо от рендерера; пример и регрессия без бинарных ресурсов. [modelio_gltf_camera_projection](../common/modelio/doc/modelio_gltf_camera_projection.ru.md) · [Пример C99](../common/modelio/examples/gltf_camera/README.ru.md).

**0.2874:** [Уничтожение владельца нативного модуля](../flashVM/doc/AIR_RUNTIME.ru.md#native-module-owner-teardown) — Handle отсоединяется после освобождения контекста; независимые владельцы общей библиотеки продолжают работу, хост закрывает отсоединённые handles явно.

**0.2872:** [Локальный загрузчик нативных C-модулей](../flashVM/doc/AIR_RUNTIME.ru.md#native-module-loader) — Загрузка доверенного модуля с C ABI v3, просмотром экспортов и групповым отзывом перед выгрузкой.

**0.2870:** [Запросы String, Array и Vector AIR 51](../flashVM/doc/AIR_RUNTIME.ru.md#air51-sequences) — Шесть методов используют UTF-16, нестрогое равенство, лимиты работы и допуск вызывающего.

**0.2868:** [Событие AIR PermissionEvent](../flashVM/doc/AIR_RUNTIME.ru.md#permission-event) — Типизированные синтетические события используют прежний механизм данных и доставки; разрешения ОС не выдаются.

**0.2866:** [Согласуемая локальная таблица v3](../flashVM/doc/AIR_RUNTIME.ru.md#native-table-v3) — Таблица v3 сохраняет v1/v2 и предоставляет модулям имеющийся транзакционный групповой отзыв без отдельного связывания.

**0.2865:** [Константы разрешений AIR и видимость свойств](../flashVM/doc/AIR_RUNTIME.ru.md#permission-traits) — Четыре константы AIR и согласованная рефлексия разрешений захвата.

**0.2862:** [Время жизни модуля в рабочих контекстах](../flashVM/doc/AIR_RUNTIME.ru.md#native-workers) — Хост дожидается двух независимых вызывающих потоков и одного отменённого перед каждой выгрузкой. Тесты очередей UniBus собираются с CMake 3.10.3.

**0.2860:** [Переносимые таблицы имён STEPcode](../external/stepcode/README.ru.md#portable-names) — Сборочный адаптер выпускает короткие инициализаторы массивов для четырёх профилей STEP. Все восемь таблиц structural и full в Linux совпали с результатом штатного генератора побайтно.

**0.2859:** [Подстановка и условное чтение членов AS3](../flashVM/doc/AIR_RUNTIME.ru.md#nullish) — Компилятор проектов выпускает условные переходы для ?? и открытых чтений и вызовов через ?. с сохранением false, нуля и пустой строки.

**0.2858:** [Групповой отзыв перед выгрузкой модуля](../flashVM/doc/AIR_RUNTIME.ru.md#native-group) — Хост может отозвать несколько локальных регистраций за один вызов. Тест Linux проверяет сохранённые функции AVM1 при выгрузке разделяемой библиотеки.

**0.2857:** [Разрешения захвата в AIR](../flashVM/doc/AIR_RUNTIME.ru.md#capture-access) — Camera и Microphone независимо показывают фактический доступ по тем же правилам вызова и URL, что и при выдаче устройства.

**0.2856:** [Отзыв нативной функции](../flashVM/doc/AIR_RUNTIME.ru.md#native-leases) — В v2 сохранена таблица v1. Отзыв конкретной регистрации действует и на сохранённые объекты функций.

**0.2855:** [Base64 и hex для ByteArray AIR 51](../flashVM/doc/AIR_RUNTIME.ru.md#binary-text) — Шесть методов используют кодек C с проверкой вызывающего, позиции, разделяемой памяти и бюджета работы.

**0.2854:** [Явные корни AIR для SWF44, SWF50 и SWF51](../flashVM/doc/AIR_RUNTIME.ru.md#roots) — R49–R51. Отдельная проверка с лимитом и явная загрузка существующего подмножества AVM2 в FWS, CWS и ZWS.

**0.2853:** [SWF39–43 в инструментах AS3 и VM](../flashVM/doc/SWF43_SUBSET.ru.md#targets) — Частичный результат R40–R48. Точные пределы FP28–32, смешанные фильмы, выбор файла, мультимедиа и откат при отказе загрузки.

**0.2852:** [SWF38 и выбор аудиовыхода с разрешения хоста](../flashVM/doc/SWF38_SUBSET.ru.md#targets) — Классы FP27, списки устройств в контексте, выбор с проверкой ввода, причины событий и подключение устройств.

**0.2851:** [SWF37 и переносимые векторные страницы](../flashVM/doc/SWF37_SUBSET.ru.md#targets) — Профиль FP26 в компиляторе, линкере и VM. Хост может сохранять векторные страницы независимо от VM.

**0.2850:** [SWF36 и выдача устройств по URL фильма](../flashVM/doc/SWF36_SUBSET.ru.md#targets) — Раздельная выдача камеры и микрофона по точному HTTP- или HTTPS-адресу вызывающего фильма AVM2.

**0.2848:** [SWF35 и метаданные сферического видео](../flashVM/doc/SWF35_SUBSET.ru.md#targets) — Обработчик NetStream в FP24 получает копию строк Spatial Media v1. С FP20 хост может передать матрицы MP4 текущего потока.

**0.2847:** [SWF34, FP23 и локальные разрешения AVM2](../flashVM/doc/SWF34_SUBSET.ru.md#targets) — Сетевой режим по умолчанию, явные файловый и доверенный режимы, допуск до обращения к Loader, сокету или хосту и изоляция байтов Worker.

**0.2846:** [SWF32–33, память GPU и восстановление Loader](../flashVM/doc/SWF33_SUBSET.ru.md#targets) — Видимость свойства FP21, разбивка бюджета CPU, статическая сверка SDK FP20–30 и замена повреждённых фильмов Loader через общую память.

**0.2844:** [SWF31, FP20 и поворот StageVideo](../flashVM/doc/SWF31_SUBSET.ru.md#targets) — Точные цели SWF9–31, 26 450 проверок планов и поворот общего видеокадра отдельно для каждой плоскости с сохранением времени показа.

**0.2843:** [SWF30 и методы коллекций FP19](../flashVM/doc/SWF30_SUBSET.ru.md#targets) — insertAt/removeAt для Array и Vector, разреженное хранение, приведение типов и ошибки fixed.

**0.2841:** [Плотность пикселей Stage3D и масштаб браузера](../flashVM/doc/SWF29_SUBSET.ru.md#scale) — Логическое размещение, физическое разрешение по профилю и атомарное изменение размеров слоёв.

**0.2840:** [SWF29 и raw ATF v3](../flashVM/doc/SWF29_SUBSET.ru.md#targets) — Проверка профиля FP18, синхронная и отложенная загрузка ETC2/EAC, точные цели компилятора и линкера.

**0.2838:** [SWF28, FP17 и сравнение исторических SDK](../flashVM/doc/SWF28_SUBSET.ru.md#targets) — Точные цели SWF9–28, 17 600 проверок независимых планов, изменения публичных членов FP13–20 и явный отказ при запросе недоступного Standard Extended.

**0.2837:** [Standard Constrained на CPU](../flashVM/doc/SWF27_SUBSET.ru.md#limited) — Согласование FP16, восемь сэмплеров и varying, один цветовой выход, без записи глубины из шейдера. Оба профиля Standard допускают RGBA8 шириной 4096.

**0.2835:** [Инструменты SWF27 и предел FP16](../flashVM/doc/SWF27_SUBSET.ru.md#targets) — Проверены 180 фильмов компилятора в обоих движках и 15 162 сочетания независимых планов SWF9–27.

**0.2834:** [Масштаб Stage и координаты устройства](../flashVM/doc/SWF26_SUBSET.ru.md#zoom) — Общее преобразование вывода и ввода SDL, проверенное на дробных масштабах окна и hitTest клипа.

**0.2833:** [Очистка целей FP15 и перенос D24S8](../flashVM/doc/SWF26_SUBSET.ru.md#preserve) — Гостевые draw и чтение допускают пропуск первой очистки. Совместимые цели RGBA8/16F сохраняют глубину и трафарет при 1/2/4/8 пробах.

**0.2832:** [Цели SWF26 и профили вызывающего кода FP15](../flashVM/doc/SWF26_SUBSET.ru.md#targets) — Точный вывод SWF9–26 FWS/CWS и SWF13–26 ZWS. Проверены 168 фильмов компилятора в обоих движках и 12 960 сочетаний планов.

**0.2831:** [Несколько целей рендеринга SWF25 Standard](../flashVM/doc/GRAPHICS_AGAL2.ru.md#guest-mrt-02831) — Пятый аргумент setRenderToTexture выбирает oc0–oc3. Общая глубина, разреженные выходы, смешанные форматы и сохранение проб MSAA проверены через гостевой ABC.

**0.2829:** [Гостевые текстуры RGBA16F и отрисовка SWF25](../flashVM/doc/GRAPHICS_AGAL2.ru.md#guest-half-02829) — Stage3D загружает RGBA32F little-endian и BitmapData в конечные half-текстуры 2D и куба. ABC рисует через fs15 и v9 в цели с 4× MSAA.

**0.2828:** [Явное включение Standard на CPU и гостевой AGAL2 в SWF25](../flashVM/doc/GRAPHICS_AGAL2.ru.md#guest-standard-02828) — Отдельный бюджет хоста, проверка FP14 вызывающего и полные банки шейдеров гостя. Аппаратное согласование на CPU недоступно.

**0.2827:** [MSAA для MRT и смешивание по выходам](../flashVM/doc/GRAPHICS_AGAL2.ru.md#mrt-msaa-02827) — Сохранение отдельных проб CPU, независимые маски цвета и смешивание для каждой цели.

**0.2826:** [Цели RGBA16F с выбором грани и MSAA](../flashVM/doc/GRAPHICS_AGAL2.ru.md#half-scope-02826) — Разовый вывод в mip и CPU-цели на 1/2/4/8 проб, независимая D24S8, усреднение half и снимки RGBA8.

**0.2825:** [Смешивание RGBA16F](../flashVM/doc/GRAPHICS_AGAL2.ru.md#half-blend-02825) — Все 100 пар множителей и прямая альфа для смешанных CPU-целей.

**0.2823:** [Смешанный нативный MRT RGBA16F](../flashVM/doc/GRAPHICS_AGAL2.ru.md#rgba16f-mrt-02823) — Конечные цели binary16, точный шаг формата, общая D24S8 и детерминированное округление; допуск гостя и GPU открыт.

**0.2822:** [Нативное хранение и выборка RGBA16F](../flashVM/doc/GRAPHICS_AGAL2.ru.md#rgba16f-storage-02822) — Конечные уровни binary16 mip/cube, точный физический бюджет, выборка AGAL2 без clamp и независимая Mesa; float-цели и гостевой допуск открыты.

**0.2821:** [Mip после слияния ветвей](../flashVM/doc/GRAPHICS_AGAL2.ru.md#converged-flow-mip-02821) — AGAL2 mip до/после расходящихся путей с независимыми PC квадрата и проверкой эффективного состояния; mip внутри ветви открыт.

**0.2818:** [Квадраты производных на одинаковых пробах MSAA](../flashVM/doc/GRAPHICS_AGAL2.ru.md#derivative-msaa-02818) — Нативные одноцветные backbuffer и текстурная область с 2/4/8 пробами, od/KIL на пробу, точные resolve и откат; MSAA MRT и соответствие GPU открыты.

**0.2817:** [Атомарный CPU-растр нескольких целей](../flashVM/doc/GRAPHICS_AGAL2.ru.md#mrt-draw-02817) — До четырёх RGBA8-уровней с одним вычислением фрагмента, общей поздней D24/S8, blend каждой цели, проверкой feedback/масок и атомарным откатом.

**0.2816:** [Полные результаты фрагмента MRT](../flashVM/doc/GRAPHICS_AGAL2.ru.md#mrt-results-02816) — AGAL2 oc0–3, полные явные/привязанные результаты, выходы CPU-квадрата, независимые framebuffer-тесты GLSL/ESSL; отправка в несколько целей открыта.

**0.2815:** [Программируемая глубина фрагмента AGAL2](../flashVM/doc/GRAPHICS_AGAL2.ru.md#fragment-depth-02815) — Нативный скаляр od.x, отдельная гарантированная запись глубины, поздняя проверка D24/S8 после шейдера/discard; сравнение CPU и GLSL/ESSL без изменения размеров публичных выходов.

**0.2814:** [Отбрасывание после зависимостей квадрата](../flashVM/doc/GRAPHICS_AGAL2.ru.md#derivative-kill-02814) — AGAL2 KIL после последней производной/TEX; отброшенная проба завершает свой путь, публикуется только discard центра; проверки RGBA/D24S8 и CPU/Mesa.

**0.2813:** [Производные после слияния ветвей AGAL2](../flashVM/doc/GRAPHICS_AGAL2.ru.md#derivative-reconvergence-02813) — Четыре независимо исполняемые пробы сливаются для ddx/ddy вне условий; TEX без mip в ветвях; точное сравнение CPU/Mesa.

**0.2812:** [Выровненный неявный mip в квадратах производных](../flashVM/doc/GRAPHICS_AGAL2.ru.md#derivative-mip-02812) — Каждая проба AGAL2 вычисляет mip по собственным соседям x/y; nearest/linear mip, зависимые координаты, учёт четырёх проб; сравнение CPU/Mesa.

**0.2811:** [Производные текстур без mip](../flashVM/doc/GRAPHICS_AGAL2.ru.md#derivative-textures-02811) — Квадраты AGAL2 допускают TEX до и после производных при объявленном/эффективном mip=none; учёт чтений всех соседей; сравнение CPU/Mesa.

**0.2810:** [Выровненные производные фрагментов](../flashVM/doc/GRAPHICS_AGAL2.ru.md#derivatives-02810) — Нативные ddx/ddy AGAL2 на полном выровненном квадрате 2x2 CPU; независимая проверка GLSL120/ESSL100; только линейная программа без TEX/KIL/MSAA.

**0.2808:** [Выборка TEX без mip в ветвлениях AGAL2](../flashVM/doc/GRAPHICS_AGAL2.ru.md#flow-tex-02808) — Нативная выборка без mip в расходящихся путях; статический и эффективный mip по-прежнему отклоняются до исполнения.

**0.2807:** [Ограничение работы CPU-шейдеров AGAL2](../flashVM/doc/GRAPHICS_AGAL2.ru.md#draw-work-02807) — Учёт команд вершин, фрагментов и mip-помощников; прежний учёт AGAL1 и атомарный отказ при исчерпании.

**0.2806:** [Шестнадцать семплеров фрагмента AGAL2](../flashVM/doc/GRAPHICS_AGAL2.ru.md#samplers-02806) — Полный нативный банк fs, дополнительный API, транзакционный feedback и контекст; прежние и гостевые пределы сохранены.

**0.2804:** [Десять varying AGAL2 и полный ABI записей C](../flashVM/doc/GRAPHICS_AGAL2.ru.md#varyings-02804) — Независимые пределы сохраняют восемь для AGAL1; v8/v9, связывание, отсечение, интерполяция, полные явные и привязанные записи, прежний ABI без изменения. 44 пары и пиксели CPU/Mesa.

**0.2802:** [1024 команды AGAL2 и точный учёт хранилища](../flashVM/doc/GRAPHICS_AGAL2.ru.md#tokens-02802) — Независимые пределы версий сохраняют 200 для AGAL1; массивы точного размера, проверка памяти устройства и атомарная замена. 32 границы, переход через 1024 команды и откат бюджета.

**0.2801:** [Структурные ветвления AGAL2](../flashVM/doc/GRAPHICS_AGAL2.ru.md#flow-02801) — Скалярные ife/ine/ifg/ifl, els/eif в обеих нативных стадиях; гарантированные записи на слияниях, исполнение CPU и GLSL/ESSL; смешивание tex и ветвлений и другие команды AGAL2 остаются открытыми.

**0.2800:** [Полный банк vc AGAL2](../flashVM/doc/GRAPHICS_AGAL2.ru.md#vc-02800) — 250 констант вершин, отдельный явный банк без изменения ABI, косвенные и матричные границы, индексированный CPU-вывод и Mesa. 502 прямых и 248 косвенных проверки.

**0.2799:** [Расширенный банк fc AGAL2](../flashVM/doc/GRAPHICS_AGAL2.ru.md#fc-02799) — 64 константы фрагмента, отдельная явная запись C API, старый предел 28, CPU/растеризатор/GLSL; 130 комбинаций, матрицы, откат и потеря контекста. Standard пока не объявлен.

**0.2797:** [Версионное согласование Standard](../flashVM/doc/AVM2_STAGE3D_PROFILE_MATCHING.ru.md#standard-02797) — FP14/SWF25: константа STANDARD, отражение и точные запросы; известный профиль без провайдера даёт асинхронный отказ, живая генерация сохраняется. 140 смешанных гостевых проверок. Фактический Standard и GPU fallback открыты.

**0.2796:** [Нативный допуск AGAL2](../flashVM/doc/GRAPHICS_AGAL2.ru.md) — Явный флаг нативного API, 26 временных регистров, CPU и GLSL/ESSL; 162 проверки версии/номера, 52 отказа чтения неинициализированных компонент, Mesa пиксельный эталон. Остальные лимиты и Standard не изменены.

**0.2795:** [Версионный допуск SWF25](../flashVM/doc/SWF25_SUBSET.ru.md) — Контейнеры FWS/CWS/ZWS и точная цель C99-компилятора/линкера, общий потолок FP14, независимые планы; исправлена обратная распаковка Exact в Dis IDE. 10 982 проверки контейнеров, 312 запусков фильмов Coco/R; выполнение в Dis, AGAL2 и Standard остаются открыты.

**0.2794:** [Диапазоны маски и подчёркивание](../flashVM/doc/TEXT_COLOR_RANGES.ru.md#диапазоны-скрытого-unicode-02794) — преобразование сохранённых исходных диапазонов в координаты маски за один проход без изменения текста и стиля; проверены контуры и неверные границы.

**0.2793:** [Соседние единицы UTF-16](../flashVM/doc/STANDARD_TEXT.ru.md#соседние-единицы-utf-16-02793) — нормализация полных пар WTF-8 для text, htmlText, replaceText и restrict; канонические лимиты, NUL, транзакционный отказ; нативный тест и четыре случая SWF23/24 обоими движками; историческая приёмка открыта.

**0.2792:** [Геометрия скрытого Unicode](../flashVM/doc/STANDARD_TEXT.ru.md#геометрия-скрытого-текста-и-unicode-02792) — исправлено отображение скаляров/байтов для указателя, каретки и выделения; тесты со шрифтами, историческая приёмка открыта.

**0.2791:** [Сквозной SDL2-гость](../flashVM/doc/GAME_INPUT_SDL.ru.md) — блокировка целостного обнаружения/чтения; виртуальный SDL до реального ABC: события подключения, CHANGE, кадровые и интервальные выборки, ByteArray, GC и повторное подключение в SWF21/24 обоими движками.

**0.2790:** [SDL2-провайдер GameInput](../flashVM/doc/GAME_INPUT_SDL.ru.md) — видимый самостоятельный плеер, сырые оси/кнопки/hat, hotplug, опрос владельца и баланс ссылок SDL; виртуальный тест, физические устройства и другие хосты открыты.

**0.2789:** [Кэш GameInput](../flashVM/doc/AVM2_GAME_INPUT.ru.md) — start/stop/get, кольцо до 32000 байт на маркер, выбор ID, binary64/NaN, endian/append, транзакционное извлечение; физические адаптеры и точное историческое сравнение открыты.
