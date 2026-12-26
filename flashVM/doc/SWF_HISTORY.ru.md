# Технический справочник FlashVM: SWF 1–43 / Flash Player 1–32

Продолжение / план: [AIR и SWF 44–51: R49–R55, C ABI, DisVM и ANE/FRE](AIR_COMPATIBILITY_ROADMAP.ru.md).

[English](SWF_HISTORY.md) · [Документация FlashVM](../README.ru.md) · [Указатель API](API_INDEX.ru.md) · [SWF 1–8](SWF8_ROADMAP.ru.md) · [AVM2 / SWF 9](AVM2_ROADMAP.ru.md) · [Роадмап SWF 10–43](SWF13_3D_ROADMAP.ru.md) · [Прогресс](SWF13_3D_PROGRESS.ru.md)

Исторический обзор описывает требования к совместимости; наличие AVM2 и степень реализации следует проверять по текущему роадмапу и прогрессу, а не по историческим рекомендациям.

**v1.0 · 2026-12-26 · инженерный справочник, не заявление о совместимости**

Область: история standalone и браузерного Flash Player; AIR только для сопоставления. Архитектурные предложения не являются аудитом репозитория. Основа — публичная спецификация SWF v19, AVM2 Overview, справочник API и выбранные объявления Adobe. Знак ? означает неподтверждённый точный порог/сборку или отсутствие release notes. Отсутствие подтверждённого тега/опкода не означает, что изменений не было. Список API — инженерный перечень, не полный diff каждого члена playerglobal.

## Оглавление

1. [Матрица версий](#1-матрица-версий)
2. [Контейнер и теги](#2-контейнер-и-теги)
3. [Справочник действий AVM1](#3-справочник-действий-avm1)
4. [Справочник AVM2 и ABC](#4-справочник-avm2-и-abc)
5. [Классы, методы и события API](#5-классы-методы-и-события-api)
6. [Кодеки и мультимедиа](#6-кодеки-и-мультимедиа)
7. [Устаревание и ограничения](#7-устаревание-и-ограничения)
8. [Архитектура FlashVM и приёмочные тесты](#8-архитектура-flashvm-и-приёмочные-тесты)
9. [Как завершить инвентаризацию API](#9-как-завершить-инвентаризацию-api)
10. [Источники](#10-источники)

## 1. Матрица версий

Версия заголовка — не сборка Player и не версия ABC. AVM1/AVM2 выбираются для каждого загруженного ролика, а не только по SWF ≥9. FP API ID известны здесь для 10–20; прочерк — нет данных в таблице. [S4]

| SWF | FP | Год | AIR | FP API | Коды новых тегов | Устарело/ограничено | Основные изменения | Ист. |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 1 | 1996 | — | — | 0, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 | — | Векторные фигуры, шкала времени, JPEG, кнопки, глифовый текст, простейшее управление кадрами. | S1 |
| 2 | 2 | 1997 | — | — | 14, 15, 17, 18, 19, 20, 21, 22, 23, 24 | — | Событийный и потоковый PCM/ADPCM-звук, lossless-битмапы, расширенные стили фигур. | S1 |
| 3 | 3 | 1998 | — | — | 26, 28, 32, 33, 34, 35, 36, 39, 43, 45, 46, 48 | — | Вложенные спрайты, альфа, морфинг, размещение по глубине, метки кадров, новые шрифты и кнопки. | S1 |
| 4 | 4 | 1999 | — | — | 37 | — | Стековая арифметика, переменные, условия, строки, редактируемый текст, MP3. | S1 |
| 5 | 5 | 2000 | — | — | 56, 57, 58 | — | AS1, динамические прототипные объекты, функции, массивы, XML, битовые операции, импорт ресурсов. | S1 |
| 6 | 6 | 2002 | — | — | 59, 60, 61, 62, 64 | 58 → 64 | CWS/zlib, UTF-8, видео Sorenson Spark, камера/микрофон, API рисования, SharedObject, LocalConnection, обработчики событий. | S1 |
| 7 | 7 | 2003 | — | — | 65, 66 | — | Классы и интерфейсы AS2 на уровне компилятора, исключения AVM1, наследование, CSS, MovieClipLoader, лимиты скрипта. | S1 |
| 8 | 8 | 2005 | — | — | 69, 70, 71, 73, 74, 75, 77, 78, 83, 84 | 57 → 71 | BitmapData, фильтры, смешивание, кеширование, 9-slice, VP6/альфа-видео, улучшенные шрифты; локальная песочница. | S1 |
| 9 | 9 | 2006 | 1.0 | — | 76, 82, 86, 87, 88, 89 | 12/59: AVM1 only | AVM2/ABC и AS3, display list, типизированные traits, распространение событий, ByteArray; H.264/AAC в 9.0.115. | S1 S2 |
| 10 | 10.0 / 10.1 | 2008/2010 | 1.5 / 2.0–2.5 | 662/665/667 | 90, 91 | — | FP10.0: Vector, FTE/CFF, 2.5D, Pixel Bender, генерация аудио, Speex; FP10.1: мультитач, жесты, экономия памяти/энергии, аппаратное декодирование где доступно. | S1 S3 |
| 11 | 10.2 | 2011 | 2.6 | 670 | — | — | StageVideo: аппаратный видеослой, оптимизация полноэкранного режима. | S3 |
| 12 | 10.3 | 2011 | 2.7 | 672 | — | — | Подавление эха, расширенный API микрофона, интеграция настроек хранилища и приватности. | S3 |
| 13 | 11.0 | 2011 | 3.0 | 674 | — | — | ZWS/LZMA, Stage3D/AGAL, JSON, нативный 64-битный Player, телефония G.711. | S1 S3 |
| 14 | 11.1 | 2011 | 3.1 | 676 | — | — | Исправления и платформенная совместимость; новых публичных тегов/опкодов не выявлено. | S3? |
| 15 | 11.2 | 2012 | 3.2 | 678 | — | — | Средняя/правая кнопка мыши, захват мыши, многопоточное декодирование видео на поддерживаемых ПК. | S3 |
| 16 | 11.3 | 2012 | 3.3 | 680 | — | — | Клавиатура в интерактивном fullscreen, потоковая загрузка текстур, constrained-профиль Stage3D. | S3 |
| 17 | 11.4 | 2012 | 3.4 | 682 | — | — | AS3 Workers на ПК, MessageChannel, baseline extended, сжатие ByteArray LZMA. | S3 S5 |
| 18 | 11.5 | 2012 | 3.5 | 684 | 93 | — | Shareable ByteArray, атомарный CAS, Mutex/Condition; телеметрия Scout, включая тег 93 EnableTelemetry (порог конкретной сборки требует теста). | S1 S3? |
| 19 | 11.6 | 2013 | 3.6 | 686 | — | — | Graphics.readGraphicsData(); чтение данных векторных примитивов и оптимизация runtime. | S3 |
| 20 | 11.7 | 2013 | 3.7 | 688 | — | — | 16-битные форматы текстур Stage3D; исправления защищённого видео и графики. | S3 |
| 21 | 11.8 | 2013 | 3.8 | 690 | — | — | RectangleTexture, крупные текстуры, GameInput, stopAllMovieClips. | R1 |
| 22 | 11.9 | 2013 | 3.9 | 692 | — | — | Совместимость Safari Safe Mode, пакетный установщик macOS; песочница/хост. | R2 |
| 23 | 12 | 2014 | 4.0 | 694 | — | — | Улучшения использования буферов Stage3D; точные изменения методов нужно сверить с метаданными. | S3? |
| 24 | 13 | 2014 | 13 | 696 | — | — | Улучшения Stage3D и исправления текста/runtime; точный список новых API не проверен. | S3? |
| 25 | 14 | 2014 | 14 | 698 | — | — | Профиль Stage3D standard (AGAL2), дополнительные возможности GPU. | R3 |
| 26 | 15 | 2014 | 15 | 700 | — | — | Реакция Stage3D на масштаб браузера; standard на мобильных относится к AIR. | R3 R4 |
| 27 | 16 | 2014 | 16 | 702 | — | — | Stage3D standardConstrained для менее мощных GPU. | R3 |
| 28 | 17 | 2015 | 17 | 704 | — | — | Улучшения Stage3D/runtime; точный список новых членов API не проверен. | S3? |
| 29 | 18 | 2015 | 18 | 706 | — | — | Поддержка масштабирования Stage3D расширена на дополнительные хосты плагина. | R4 |
| 30 | 19 | 2015 | 19 | 708 | — | — | Array/Vector insertAt, removeAt; диагностика Stage3D; HTML-параметр browserzoom. | R4 |
| 31 | 20 | 2015 | 20 | 710 | — | — | Метаданные поворота видео, инстансинг Stage3D в общем анонсе (метод документирован только AIR), управление аппаратным ускорением на отдельных Windows-хостах. | R5 |
| 32 | 21 | 2016 | 21 | — | — | — | Context3D.totalGPUMemory — учёт выделенной GPU-памяти. | R6 |
| 33 | 22 | 2016 | 22 | — | — | — | Разделение установки beta/release на macOS; исправления; изменение HTMLLoader относится к AIR, не FP. | R7 |
| 34 | 23 | 2016 | 23 | — | — | local filesystem default | Для локальных SWF браузерный Player по умолчанию выбирает local-with-network вместо local-with-filesystem. | S8 |
| 35 | 24 | 2016 | 24 | — | — | — | Доступ к метаданным сферического/equirectangular-видео. | R8 |
| 36 | 25 | 2017 | 25 | — | — | — | Раздельные разрешения HTTP/HTTPS для микрофона и камеры в Linux control panel. | R11 |
| 37 | 26 | 2017 | 26 | — | — | — | Векторная печать Direct2D в отдельных Windows-браузерах. | R9 |
| 38 | 27 | 2017 | 27 | — | — | — | AudioDeviceManager и AudioOutputChangeEvent; смена устройства требует действия пользователя. | R10 |
| 39 | 28 | 2017 | 28 | — | — | — | Исправления памяти Stage3D, файлового диалога и DRM; новые публичные теги не подтверждены. | R12 |
| 40 | 29 | 2018 | 29 | — | — | — | Поддержка; многие изменения AIR SDK не являются API Flash Player. | ? |
| 41 | 30 | 2018 | 30 | — | — | — | Поддержка и безопасность; точные изменения API FP не установлены. | ? |
| 42 | 31 | 2018 | 31 | — | — | — | Поддержка и безопасность; точные изменения API FP не установлены. | ? |
| 43 | 32 | 2018 | 32 | — | — | EOL | Последнее международное поколение Adobe; конец поддержки 31.12.2020, блокировка запуска с 12.01.2021. | S7 |



## 2. Контейнер и теги

FWS (v1): несжатое тело. CWS (v6): zlib после первых 8 байт. ZWS (v13): специальная обёртка LZMA после длины; проверять сжатую длину и 5 байт свойств, это не .xz. Заголовок: сигнатура 3 байта, UI8 версия, UI32 LE несжатая длина с заголовком, затем RECT (twips, 20 на пиксель), FIXED8 FPS, UI16 число кадров. Тег: UI16 LE, code = header >> 6; length = header & 63; 63 означает последующую 32-битную длину. Читать внутри ограниченного среза тега. ID словаря UI16 не равен глубине. [S1]

| ID | Hex | Мин. SWF | Tag | Назначение |
| --- | --- | --- | --- | --- |
| 0 | 0x00 | 1 | End | Конец root или sprite |
| 1 | 0x01 | 1 | ShowFrame | Показ кадра |
| 2 | 0x02 | 1 | DefineShape | Векторная фигура |
| 4 | 0x04 | 1 | PlaceObject | Персонаж и глубина |
| 5 | 0x05 | 1 | RemoveObject | Удаление объекта |
| 6 | 0x06 | 1 | DefineBits | JPEG с общими таблицами |
| 7 | 0x07 | 1 | DefineButton | Состояния/действия кнопки |
| 8 | 0x08 | 1 | JPEGTables | Общие таблицы JPEG |
| 9 | 0x09 | 1 | SetBackgroundColor | Цвет сцены RGB |
| 10 | 0x0A | 1 | DefineFont | Контуры глифов |
| 11 | 0x0B | 1 | DefineText | Статические глифы |
| 12 | 0x0C | 1 | DoAction | Список действий AVM1 |
| 13 | 0x0D | 1 | DefineFontInfo | Кодировка и флаги шрифта |
| 14 | 0x0E | 2 | DefineSound | Звуковой ресурс |
| 15 | 0x0F | 2 | StartSound | Запуск/остановка звука |
| 17 | 0x11 | 2 | DefineButtonSound | Звук кнопки |
| 18 | 0x12 | 2 | SoundStreamHead | Поток синхронный кадрам |
| 19 | 0x13 | 2 | SoundStreamBlock | Блок потока |
| 20 | 0x14 | 2 | DefineBitsLossless | Битмап zlib |
| 21 | 0x15 | 2 | DefineBitsJPEG2 | Самостоятельное изображение |
| 22 | 0x16 | 2 | DefineShape2 | Расширенные стили |
| 23 | 0x17 | 2 | DefineButtonCxform | Цвет кнопки |
| 24 | 0x18 | 2 | Protect | Запрет редактору; не DRM |
| 26 | 0x1A | 3 | PlaceObject2 | Обновление/замена по глубине |
| 28 | 0x1C | 3 | RemoveObject2 | Удаление по глубине |
| 32 | 0x20 | 3 | DefineShape3 | Стили RGBA |
| 33 | 0x21 | 3 | DefineText2 | Текст RGBA |
| 34 | 0x22 | 3 | DefineButton2 | Условные действия кнопки |
| 35 | 0x23 | 3 | DefineBitsJPEG3 | Изображение и альфа zlib |
| 36 | 0x24 | 3 | DefineBitsLossless2 | RGBA с premultiplied alpha |
| 37 | 0x25 | 4 | DefineEditText | Редактируемый/динамический текст |
| 39 | 0x27 | 3 | DefineSprite | Вложенная шкала времени |
| 43 | 0x2B | 3 | FrameLabel | Метка; якорь с SWF 6 |
| 45 | 0x2D | 3 | SoundStreamHead2 | Расширенный заголовок потока |
| 46 | 0x2E | 3 | DefineMorphShape | Интерполяция геометрии |
| 48 | 0x30 | 3 | DefineFont2 | Метрики, коды |
| 56 | 0x38 | 5 | ExportAssets | Экспорт ресурсов |
| 57 | 0x39 | 5 | ImportAssets | Старый импорт; максимум SWF 7 |
| 58 | 0x3A | 5 | EnableDebugger | Только SWF 5 |
| 59 | 0x3B | 6 | DoInitAction | Инициализация спрайта AVM1 |
| 60 | 0x3C | 6 | DefineVideoStream | Кодек и размер |
| 61 | 0x3D | 6 | VideoFrame | Сжатый видеокадр |
| 62 | 0x3E | 6 | DefineFontInfo2 | Код языка |
| 64 | 0x40 | 6 | EnableDebugger2 | Новый маркер отладчика |
| 65 | 0x41 | 7 | ScriptLimits | Рекурсия и таймаут |
| 66 | 0x42 | 7 | SetTabIndex | Порядок фокуса |
| 69 | 0x45 | 8 | FileAttributes | Первый обязательный тег; AS3-флаг с 9 |
| 70 | 0x46 | 8 | PlaceObject3 | Фильтры/смешивание/кеш; поздние поля |
| 71 | 0x47 | 8 | ImportAssets2 | Замена 57 |
| 73 | 0x49 | 8 | DefineFontAlignZones | Зоны хинтинга |
| 74 | 0x4A | 8 | CSMTextSettings | Расширенные настройки текста |
| 75 | 0x4B | 8 | DefineFont3 | Глифы высокого разрешения |
| 76 | 0x4C | 9 | SymbolClass | Ресурс в класс AVM2 |
| 77 | 0x4D | 8 | Metadata | Метаданные XML |
| 78 | 0x4E | 8 | DefineScalingGrid | Масштабирование 9-slice |
| 82 | 0x52 | 9 | DoABC | Флаги/имя/ABC |
| 83 | 0x53 | 8 | DefineShape4 | Правила обводки и заливки |
| 84 | 0x54 | 8 | DefineMorphShape2 | Расширенный морфинг |
| 86 | 0x56 | 9 | DefineSceneAndFrameLabelData | Индексы сцен/меток |
| 87 | 0x57 | 9 | DefineBinaryData | Встроенные байты |
| 88 | 0x58 | 9 | DefineFontName | Имя/копирайт шрифта |
| 89 | 0x59 | 9 | StartSound2 | По классу AS3; FP 9.0.45+ |
| 90 | 0x5A | 10 | DefineBitsJPEG4 | Деблокинг JPEG |
| 91 | 0x5B | 10 | DefineFont4 | OpenType CFF |
| 93 | 0x5D | 18? | EnableTelemetry | Маркер профилирования; сверить сборку |



Исторические/реализационные коды (не все входят в нормативную спецификацию): отличать неизвестные/зарезервированные от устаревших. По умолчанию не генерировать. [S11, S13]

| ID | Name | Классификация |
| --- | --- | --- |
| 3 | FreeCharacter | Исторический SWF1 |
| 25 | PathsArePostscript | Исторический; семантика неясна |
| 29 | SyncFrame | Исторический |
| 31 | FreeAll | Исторический |
| 38 | DefineVideo | Исторический; не DefineVideoStream |
| 40 | NameCharacter | Исторический SWF3 |
| 41 | ProductInfo | Метаданные инструмента, версия неясна |
| 42 | DefineTextFormat | Исторический |
| 47 | GenerateFrame | Старый Generator |
| 49 | GeneratorCommand | Старый Generator |
| 50 | DefineCommandObject | Старый Generator |
| 51 | CharacterSet | Исторический |
| 52 | ExternalFont | Исторический |
| 63 | DebugID | Метаданные отладчика эпохи SWF6 |
| 72 | DoABC / DoABCDefine | Ранний SWF9 raw ABC; отличать от 82 с flags/name |
| 94 | PlaceObject4 | Известное расширение размещения с AMF; точный мин. SWF не проверен |



Эволюция полей: PlaceObject2 получает clip actions (SWF5); флаги событий расширены в SWF6; FileAttributes 69 получает ActionScript3 в SWF9 и UseGPU/UseDirectBlit в SWF10. DoABC (82) имеет flags и имя с NUL; код 72 не взаимозаменяем. Спецификация v19 не перечисляет все будущие теги. Не отклонять более поздний корректный файл лишь потому, что в нём нет новых тегов.

## 3. Справочник действий AVM1

Записи: UI8 opcode; при ≥0x80 далее UI16 длина и payload. 0x00 завершает список. Группы — документированные поколения действий по S1 (спецификация v19 относит начальные navigation actions к SWF3, хотя ранние Player имели простые действия); пограничную семантику проверить по S10. Новых нормативных инструкций AVM1 для SWF8–43 не выявлено. AS2 компилируется в AVM1.

| Мин. SWF | Opcode | Action |
| --- | --- | --- |
| 3 | 0x04 | NextFrame |
| 3 | 0x05 | PreviousFrame |
| 3 | 0x06 | Play |
| 3 | 0x07 | Stop |
| 3 | 0x08 | ToggleQuality |
| 3 | 0x09 | StopSounds |
| 3 | 0x81 | GotoFrame |
| 3 | 0x83 | GetURL |
| 3 | 0x8A | WaitForFrame |
| 3 | 0x8B | SetTarget |
| 3 | 0x8C | GoToLabel |
| 4 | 0x0A | Add |
| 4 | 0x0B | Subtract |
| 4 | 0x0C | Multiply |
| 4 | 0x0D | Divide |
| 4 | 0x0E | Equals |
| 4 | 0x0F | Less |
| 4 | 0x10 | And |
| 4 | 0x11 | Or |
| 4 | 0x12 | Not |
| 4 | 0x13 | StringEquals |
| 4 | 0x14 | StringLength |
| 4 | 0x15 | StringExtract |
| 4 | 0x17 | Pop |
| 4 | 0x18 | ToInteger |
| 4 | 0x1C | GetVariable |
| 4 | 0x1D | SetVariable |
| 4 | 0x20 | SetTarget2 |
| 4 | 0x21 | StringAdd |
| 4 | 0x22 | GetProperty |
| 4 | 0x23 | SetProperty |
| 4 | 0x24 | CloneSprite |
| 4 | 0x25 | RemoveSprite |
| 4 | 0x26 | Trace |
| 4 | 0x27 | StartDrag |
| 4 | 0x28 | EndDrag |
| 4 | 0x29 | StringLess |
| 4 | 0x30 | RandomNumber |
| 4 | 0x31 | MBStringLength |
| 4 | 0x32 | CharToAscii |
| 4 | 0x33 | AsciiToChar |
| 4 | 0x34 | GetTime |
| 4 | 0x35 | MBStringExtract |
| 4 | 0x36 | MBCharToAscii |
| 4 | 0x37 | MBAsciiToChar |
| 4 | 0x8D | WaitForFrame2 |
| 4 | 0x96 | Push |
| 4 | 0x99 | Jump |
| 4 | 0x9A | GetURL2 |
| 4 | 0x9D | If |
| 4 | 0x9E | Call |
| 4 | 0x9F | GotoFrame2 |
| 5 | 0x3A | Delete |
| 5 | 0x3B | Delete2 |
| 5 | 0x3C | DefineLocal |
| 5 | 0x3D | CallFunction |
| 5 | 0x3E | Return |
| 5 | 0x3F | Modulo |
| 5 | 0x40 | NewObject |
| 5 | 0x41 | DefineLocal2 |
| 5 | 0x42 | InitArray |
| 5 | 0x43 | InitObject |
| 5 | 0x44 | TypeOf |
| 5 | 0x45 | TargetPath |
| 5 | 0x46 | Enumerate |
| 5 | 0x47 | Add2 |
| 5 | 0x48 | Less2 |
| 5 | 0x49 | Equals2 |
| 5 | 0x4A | ToNumber |
| 5 | 0x4B | ToString |
| 5 | 0x4C | PushDuplicate |
| 5 | 0x4D | StackSwap |
| 5 | 0x4E | GetMember |
| 5 | 0x4F | SetMember |
| 5 | 0x50 | Increment |
| 5 | 0x51 | Decrement |
| 5 | 0x52 | CallMethod |
| 5 | 0x53 | NewMethod |
| 5 | 0x60 | BitAnd |
| 5 | 0x61 | BitOr |
| 5 | 0x62 | BitXor |
| 5 | 0x63 | BitLShift |
| 5 | 0x64 | BitRShift |
| 5 | 0x65 | BitURShift |
| 5 | 0x87 | StoreRegister |
| 5 | 0x88 | ConstantPool |
| 5 | 0x94 | With |
| 5 | 0x9B | DefineFunction |
| 6 | 0x54 | InstanceOf |
| 6 | 0x55 | Enumerate2 |
| 6 | 0x66 | StrictEquals |
| 6 | 0x67 | Greater |
| 6 | 0x68 | StringGreater |
| 7 | 0x2A | Throw |
| 7 | 0x2B | CastOp |
| 7 | 0x2C | ImplementsOp |
| 7 | 0x69 | Extends |
| 7 | 0x8E | DefineFunction2 |
| 7 | 0x8F | Try |



| Операнды и поведение | Реализация |
| --- | --- |
| 0x96 Push | Типы: string, float, null, undefined, register, boolean, double, integer, constant8/16. Доступность зависит от версии. |
| 0x99 Jump / 0x9D If | SI16 относительно конца action; проверка границ. |
| 0x9B DefineFunction / 0x8E DefineFunction2 | Параметры, размер тела; регистры и preload/suppress во Function2. |
| 0x8F Try / 0x94 With | Ограниченные вложенные блоки; catch register/name; finally, scope chain. |
| 0x0A Add vs 0x47 Add2 | Старая арифметика vs динамическое преобразование/конкатенация; тест NaN и undefined. |
| 0x22/23 Get/SetProperty | Числовой индекс свойства ролика, не GetMember/SetMember. |



Нужны дифференциальные тесты представления значений, prototype, _root/_parent/_levelN, target path, порядка событий, регистра имён (обычно SWF≤6 без учёта регистра, SWF7+ с учётом), Unicode, coercion. Не отдавать стандартные opcode собственным расширениям Limbo.

## 4. Справочник AVM2 и ABC

AVM2 появляется с SWF9/FP9. Типичная версия ABC 46.16 (major.minor; записан сначала minor). Пулы: int, uint, double, string, namespace, namespace set, multiname. Затем method_info, metadata, instances/classes, scripts, method bodies, таблицы исключений, traits. Идентичность namespace и runtime multiname критичны. U30 — переменная длина (до 5 байт); S24 переходы, signed/unsigned операнды, проверка стека и scope независимы от разрядности хоста. [S2,S9]

| Группа | Opcode | Mnemonic |
| --- | --- | --- |
| Управление | 0x01 | bkpt |
| Управление | 0x02 | nop |
| Управление | 0x03 | throw |
| Управление | 0x08 | kill |
| Управление | 0x09 | label |
| Управление | 0x0C | ifnlt |
| Управление | 0x0D | ifnle |
| Управление | 0x0E | ifngt |
| Управление | 0x0F | ifnge |
| Управление | 0x10 | jump |
| Управление | 0x11 | iftrue |
| Управление | 0x12 | iffalse |
| Управление | 0x13 | ifeq |
| Управление | 0x14 | ifne |
| Управление | 0x15 | iflt |
| Управление | 0x16 | ifle |
| Управление | 0x17 | ifgt |
| Управление | 0x18 | ifge |
| Управление | 0x19 | ifstricteq |
| Управление | 0x1A | ifstrictne |
| Управление | 0x1B | lookupswitch |
| Управление | 0x47 | returnvoid |
| Управление | 0x48 | returnvalue |
| Стек | 0x20 | pushnull |
| Стек | 0x21 | pushundefined |
| Стек | 0x24 | pushbyte |
| Стек | 0x25 | pushshort |
| Стек | 0x26 | pushtrue |
| Стек | 0x27 | pushfalse |
| Стек | 0x28 | pushnan |
| Стек | 0x29 | pop |
| Стек | 0x2A | dup |
| Стек | 0x2B | swap |
| Стек | 0x2C | pushstring |
| Стек | 0x2D | pushint |
| Стек | 0x2E | pushuint |
| Стек | 0x2F | pushdouble |
| Стек | 0x31 | pushnamespace |
| Области и имена | 0x04 | getsuper |
| Области и имена | 0x05 | setsuper |
| Области и имена | 0x06 | dxns |
| Области и имена | 0x07 | dxnslate |
| Области и имена | 0x1C | pushwith |
| Области и имена | 0x1D | popscope |
| Области и имена | 0x30 | pushscope |
| Области и имена | 0x59 | getdescendants |
| Области и имена | 0x5D | findpropstrict |
| Области и имена | 0x5E | findproperty |
| Области и имена | 0x5F | finddef |
| Области и имена | 0x60 | getlex |
| Области и имена | 0x64 | getglobalscope |
| Области и имена | 0x65 | getscopeobject |
| Области и имена | 0x67 | getouterscope |
| Объекты и вызовы | 0x40 | newfunction |
| Объекты и вызовы | 0x41 | call |
| Объекты и вызовы | 0x42 | construct |
| Объекты и вызовы | 0x43 | callmethod |
| Объекты и вызовы | 0x44 | callstatic |
| Объекты и вызовы | 0x45 | callsuper |
| Объекты и вызовы | 0x46 | callproperty |
| Объекты и вызовы | 0x49 | constructsuper |
| Объекты и вызовы | 0x4A | constructprop |
| Объекты и вызовы | 0x4C | callproplex |
| Объекты и вызовы | 0x4E | callsupervoid |
| Объекты и вызовы | 0x4F | callpropvoid |
| Объекты и вызовы | 0x53 | applytype |
| Объекты и вызовы | 0x55 | newobject |
| Объекты и вызовы | 0x56 | newarray |
| Объекты и вызовы | 0x57 | newactivation |
| Объекты и вызовы | 0x58 | newclass |
| Объекты и вызовы | 0x5A | newcatch |
| Объекты и вызовы | 0x61 | setproperty |
| Объекты и вызовы | 0x66 | getproperty |
| Объекты и вызовы | 0x68 | initproperty |
| Объекты и вызовы | 0x6A | deleteproperty |
| Объекты и вызовы | 0x6C | getslot |
| Объекты и вызовы | 0x6D | setslot |
| Объекты и вызовы | 0x6E | getglobalslot |
| Объекты и вызовы | 0x6F | setglobalslot |
| Локальные | 0x62 | getlocal |
| Локальные | 0x63 | setlocal |
| Локальные | 0x92 | inclocal |
| Локальные | 0x94 | declocal |
| Локальные | 0xC2 | inclocal_i |
| Локальные | 0xC3 | declocal_i |
| Локальные | 0xD0 | getlocal_0 |
| Локальные | 0xD1 | getlocal_1 |
| Локальные | 0xD2 | getlocal_2 |
| Локальные | 0xD3 | getlocal_3 |
| Локальные | 0xD4 | setlocal_0 |
| Локальные | 0xD5 | setlocal_1 |
| Локальные | 0xD6 | setlocal_2 |
| Локальные | 0xD7 | setlocal_3 |
| Перебор | 0x1E | nextname |
| Перебор | 0x1F | hasnext |
| Перебор | 0x23 | nextvalue |
| Перебор | 0x32 | hasnext2 |
| Преобразования | 0x70 | convert_s |
| Преобразования | 0x71 | esc_xelem |
| Преобразования | 0x72 | esc_xattr |
| Преобразования | 0x73 | convert_i |
| Преобразования | 0x74 | convert_u |
| Преобразования | 0x75 | convert_d |
| Преобразования | 0x76 | convert_b |
| Преобразования | 0x77 | convert_o |
| Преобразования | 0x78 | checkfilter |
| Преобразования | 0x80 | coerce |
| Преобразования | 0x81 | coerce_b |
| Преобразования | 0x82 | coerce_a |
| Преобразования | 0x83 | coerce_i |
| Преобразования | 0x84 | coerce_d |
| Преобразования | 0x85 | coerce_s |
| Преобразования | 0x86 | astype |
| Преобразования | 0x87 | astypelate |
| Преобразования | 0x88 | coerce_u |
| Преобразования | 0x89 | coerce_o |
| Арифметика | 0x90 | negate |
| Арифметика | 0x91 | increment |
| Арифметика | 0x93 | decrement |
| Арифметика | 0x95 | typeof |
| Арифметика | 0x96 | not |
| Арифметика | 0x97 | bitnot |
| Арифметика | 0xA0 | add |
| Арифметика | 0xA1 | subtract |
| Арифметика | 0xA2 | multiply |
| Арифметика | 0xA3 | divide |
| Арифметика | 0xA4 | modulo |
| Арифметика | 0xA5 | lshift |
| Арифметика | 0xA6 | rshift |
| Арифметика | 0xA7 | urshift |
| Арифметика | 0xA8 | bitand |
| Арифметика | 0xA9 | bitor |
| Арифметика | 0xAA | bitxor |
| Арифметика | 0xAB | equals |
| Арифметика | 0xAC | strictequals |
| Арифметика | 0xAD | lessthan |
| Арифметика | 0xAE | lessequals |
| Арифметика | 0xAF | greaterthan |
| Арифметика | 0xB0 | greaterequals |
| Арифметика | 0xB1 | instanceof |
| Арифметика | 0xB2 | istype |
| Арифметика | 0xB3 | istypelate |
| Арифметика | 0xB4 | in |
| Арифметика | 0xC0 | increment_i |
| Арифметика | 0xC1 | decrement_i |
| Арифметика | 0xC4 | negate_i |
| Арифметика | 0xC5 | add_i |
| Арифметика | 0xC6 | subtract_i |
| Арифметика | 0xC7 | multiply_i |
| Отладка | 0xEF | debug |
| Отладка | 0xF0 | debugline |
| Отладка | 0xF1 | debugfile |
| Отладка | 0xF2 | bkptline |



Поздние/реализационные инструкции: 0x35 li8, 0x36 li16, 0x37 li32, 0x38 lf32, 0x39 lf64, 0x3A si8, 0x3B si16, 0x3C si32, 0x3D sf32, 0x3E sf64, 0x50 sxi1, 0x51 sxi8, 0x52 sxi16: расширения domain memory эпохи FP10+; допуск зависит от ABC и runtime. 0x53 applytype связан с generic Vector в FP10, не с исходным публичным применением FP9. Debug/legacy/internal и float/decimal opcode различаются между движками. Подтверждённого списка новых общих opcode для SWF11–43 нет. Unsupported/reserved обозначать явно; не выполнять только по наличию имени в другой реализации.

Verifier: декодировать каждую инструкцию и операнд; проверить индексы пулов и локальных; переход только на границу инструкции; lookupswitch относительно своего opcode, обычные branch — относительно следующей инструкции; построить CFG с исключениями; согласовать типы и высоты stack/scope; проверить max_stack/local_count/init_scope_depth/max_scope_depth; отклонить повреждённый метод до interpreter/JIT. GC roots: стек операндов, локальные регистры, scope stack, closures, class traits, исключения и native handles.

## 5. Классы, методы и события API

Перечень ключевых API по поколению SWF, не полный реестр членов; строка может содержать более ранние вспомогательные классы или API конкретной поздней сборки. Точный порог члена проверять по Runtime Versions и процедуре diff SWC в §9.

| SWF | Классы / члены / события | Особенности реализации |
| --- | --- | --- |
| 4 | _root, _levelN, _x, _y, _alpha, gotoAndPlay, tellTarget, getURL, trace | Связь свойств и действий timeline; не классы AS3. |
| 5 | Object, Function, Array, String, Number, Boolean, Math, Date, XML, XMLSocket; MovieClip.attachMovie, duplicateMovieClip; Sound.start, stop | Прототипные объекты и динамические методы; библиотека AS1. |
| 6 | SharedObject.getLocal, flush; LocalConnection.connect, send; NetConnection.connect, NetStream.play; Camera.get, Microphone.get; MovieClip.beginFill, lineTo; onPress, onRelease, onEnterFrame, onLoad, onData | Хранилище, сеть, захват AV и callbacks. |
| 7 | MovieClipLoader.loadClip, addListener; LoadVars.sendAndLoad; TextField.StyleSheet; onLoadInit, onLoadError | Загрузка, AS2/MovieClip; LoadVars появился ранее (FP6). |
| 8 | flash.display.BitmapData, draw, copyPixels, lock/ unlock; flash.filters.BlurFilter, DropShadowFilter, ColorMatrixFilter; MovieClip.cacheAsBitmap, blendMode, scale9Grid; ExternalInterface.call, addCallback; FileReference.browse, upload, download | API AVM1/AS2; композитор, мост браузера, выбор файлов. |
| 9 | flash.display.DisplayObject, Sprite, MovieClip, Stage, Loader, LoaderInfo, Graphics, Shape, Bitmap, BitmapData; addChild, removeChild, getChildAt, gotoAndStop, addFrameScript; flash.events.EventDispatcher.addEventListener, dispatchEvent | Дерево AS3 и capture/target/bubble; не подменять AS2-объектами. |
| 9 | Event.ADDED, REMOVED, ENTER_FRAME, COMPLETE; MouseEvent.CLICK, MOUSE_DOWN, MOUSE_MOVE; KeyboardEvent.KEY_DOWN; ProgressEvent.PROGRESS; IOErrorEvent.IO_ERROR; SecurityErrorEvent.SECURITY_ERROR | Типизированные события, порядок доставки, отмена. |
| 9 | flash.utils.ByteArray.readInt, writeInt, readObject, writeObject; Dictionary; Timer.start/stop; TimerEvent.TIMER; ApplicationDomain.getDefinition; URLLoader.load; Socket.connect; NetStream, XML, XMLList, QName, Namespace | AMF, очередь таймеров, домены, сеть, E4X. |
| 9 | flash.media.Sound.play, SoundChannel.stop, SoundTransform, SoundMixer.computeSpectrum; Video.attachNetStream; Camera.getCamera, Microphone.getMicrophone | Мультимедиа AS3; H.264/AAC во внешних потоках с 9.0.115. |
| 10 | Vector.<T>, fixed; Matrix3D, Vector3D, PerspectiveProjection; DisplayObject.transform.matrix3D, z, rotationX/Y/Z; Graphics.drawTriangles; Shader, ShaderJob, ShaderFilter | Типизированные векторы, проекция, Pixel Bender. |
| 10 | flash.text.engine.TextBlock, TextElement, TextLine, FontDescription, ElementFormat; createTextLine; Sound.extract, SampleDataEvent.SAMPLE_DATA | Формирование текста FTE и callback аудио; FP10.0. |
| 10 | Multitouch.inputMode, TouchEvent.TOUCH_BEGIN/MOVE/END; TransformGestureEvent.GESTURE_ZOOM/PAN/ROTATE; GestureEvent.GESTURE_TWO_FINGER_TAP | FP10.1; координаты сцены, ID касаний, распознавание жестов. |
| 11 | Stage.stageVideos; StageVideo.attachNetStream, viewPort; StageVideoEvent.RENDER_STATE; StageVideoAvailabilityEvent.STAGE_VIDEO_AVAILABILITY | Видеослой/fallback и аппаратные возможности. |
| 12 | Microphone.getEnhancedMicrophone, MicrophoneEnhancedOptions | Подавление эха зависит от провайдера. |
| 13 | Stage.stage3Ds; Stage3D.requestContext3D; Event.CONTEXT3D_CREATE; Context3D.configureBackBuffer, clear, present, createProgram, createVertexBuffer, createIndexBuffer, createTexture, drawTriangles, setProgram, setTextureAt; Program3D.upload; JSON.parse/stringify | Автомат состояния GPU, валидация AGAL; JSON. |
| 15 | MouseEvent.RIGHT_CLICK, MIDDLE_CLICK, RIGHT_MOUSE_DOWN, MIDDLE_MOUSE_DOWN; MouseEvent.movementX/Y; Stage.mouseLock | Поддержка мыши в хосте. |
| 16 | StageDisplayState.FULL_SCREEN_INTERACTIVE, FullScreenEvent.FULL_SCREEN_INTERACTIVE_ACCEPTED; Context3DProfile.BASELINE_CONSTRAINED; TextureBase/Texture streaming | Согласие пользователя; потоковая загрузка текстур. |
| 17 | WorkerDomain.current.createWorker; Worker.start, terminate, createMessageChannel, setSharedProperty, getSharedProperty; MessageChannel.send, receive, close; Event.CHANNEL_MESSAGE, WORKER_STATE; ByteArray.compress/uncompress with CompressionAlgorithm.LZMA | Раздельные кучи и доставка сообщений; проверить точную сборку LZMA. |
| 18 | ByteArray.shareable, atomicCompareAndSwapIntAt, atomicCompareAndSwapLength; Mutex.lock, tryLock, unlock; Condition.wait, notify, notifyAll | FP11.5 по документации членов; рекурсивный mutex, общая память, выровненный CAS. domain memory отлична. |
| 19 | Graphics.readGraphicsData; IGraphicsData, GraphicsPath, GraphicsStroke, GraphicsSolidFill | Чтение представления графики и roundtrip. |
| 20 | Context3DTextureFormat.BGR_PACKED, BGRA_PACKED | 16-битные форматы текстур; проверять доступность. |
| 21 | Context3D.createRectangleTexture, RectangleTexture; DisplayObjectContainer.stopAllMovieClips; GameInput, GameInputDevice, GameInputControl; GameInputEvent.DEVICE_ADDED, DEVICE_REMOVED | GPU и контроллеры; проверять платформу. |
| 25 | Context3DProfile.STANDARD | Возможности AGAL2 и лимиты. |
| 27 | Context3DProfile.STANDARD_CONSTRAINED | Урезанный профиль GPU. |
| 30 | Array.insertAt/removeAt, Vector.insertAt/removeAt | Проверять преобразования, отрицательный индекс, fixed. |
| 31 | Video rotation metadata; Context3D.drawTrianglesInstanced (AIR20 only per API reference) | Не добавлять AIR-only метод к FP API без доказательства SWC. |
| 32 | Context3D.totalGPUMemory | Учёт выделений/освобождений объектов GPU. |
| 35 | NetStream spherical video metadata (member name to verify in SWC) | Выдать метаданные проекции без обязательного VR-рендерера. |
| 38 | flash.media.AudioDeviceManager.audioDeviceManager, deviceNames, selectedDeviceIndex; AudioOutputChangeEvent.AUDIO_OUTPUT_CHANGE | Горячее подключение и выбор пользователем. |



## 6. Кодеки и мультимедиа

ID тегов SWF, заголовков пакетов FLV и FFmpeg — разные пространства чисел. Минимальные версии с ? требуют проверки. [S1, S3]

| Тип | ID | Мин. поколение | Кодек / заметки |
| --- | --- | --- | --- |
| Audio | 0 | 1/2 | PCM с порядком байтов платформы, исторический. |
| Audio | 1 | 2 | SWF ADPCM, переменная битность, сброс блоков. |
| Audio | 2 | 4 | MP3; seek/sample count и учёт задержки кодека. |
| Audio | 3 | 4+ | Несжатый PCM little-endian. |
| Audio | 4,5,6 | 6+? | Nellymoser 16 кГц, 8 кГц, общий; порог зависит от ID. |
| Audio | 11 | 10 | Speex, главным образом голосовые потоки. |
| Video | 2 | 6 | Sorenson Spark (FLV1). |
| Video | 3 | 6 | Screen Video / zlib. |
| Video | 4 | 8 | On2 VP6. |
| Video | 5 | 8 | On2 VP6 с альфа. |
| Video | 6 | 8 | Screen Video v2. |
| FLV audio | 10 | FP9.0.115 | AAC во FLV/MP4; не DefineSound 10. |
| FLV video | 7 | FP9.0.115 | AVC/H.264 во FLV/MP4; не стандартный ID DefineVideoStream по спецификации. |
| FLV audio | 7,8 | FP11 | G.711 A-law/μ-law в применимых потоках; отличать от SWF-ресурсов. |
| Image | 6/21/35/90 | 1/2/3/10 | Варианты JPEG; PNG/GIF89a с SWF10; альфа-плоскость в 35/90. |
| Image | 20/36 | 2/3 | zlib: индексный, RGB15/RGB24 или ARGB согласно формату/тегу. |



Параметры audio header: индекс rate 0/1/2/3 номинально 5,5/11/22/44 кГц (обычно 5512,5/11025/22050/44100); флаг 8/16 бит и mono/stereo. Некоторые кодеки задают свою частоту. Декодировать с точным sample clock; не использовать только FPS как часы звука. Номер VideoFrame не равен PTS внешнего потока.

## 7. Устаревание и ограничения

| SWF/FP | Удалено, заменено или ограничено | Политика FlashVM |
| --- | --- | --- |
| 3+ | PlaceObject(4)/RemoveObject(5) вытеснены 26/28, но не удалены. | Сохранить оба парсера. |
| 6 | EnableDebugger 58 устарел; замена 64. | Безопасно читать метаданные, не использовать как контроль доступа. |
| 7–8 | Усилен cross-domain; ImportAssets 57 устарел в 8; разделены local-with-filesystem/network. | Версионная модель плюс более строгая политика пользователя. |
| 9 | AVM1 и ABC не взаимозаменяемы; AS3 не управляет AS2-объектами напрямую. | Сохранить AVM1; связь только через определённые механизмы. |
| FP10+ | Файлы и clipboard могут требовать реального действия пользователя; cross-domain и sandbox. | Без скрытого предоставления разрешений. |
| FP11.1/11.2 | Прекращение Android-плагина; Linux NPAPI позже возобновлён; не удаление SWF-функций. | Android arm64 frontend независим от плагина. |
| FP23 / SWF34 | Локальный файловый доступ в браузере больше не по умолчанию. | Явное разрешение или политика запуска. |
| FP32 / SWF43 | EOL и блокировка запуска; не удаление синтаксиса SWF. | Независимая реализация без оригинального плагина. |



Лимиты: размер тега и бюджет распаковки, recursion/timeout из ScriptLimits ограниченные хостом, размер битмапа и переполнение при умножении, GPU caps по профилю, сеть/timeout, лимиты worker/messages. Не обещать точные платформенные максимумы Adobe без измерений. AIR-only NativeProcess, File/FileStream, NativeWindow, ANE, HTMLLoader, StageWebView не входят в совместимость браузерного Flash Player.

## 8. Архитектура FlashVM и приёмочные тесты

Предлагаемая схема: движки AVM1 и AVM2 используют общие рендер, мультимедиа, I/O и сервисы отладки, но сохраняют разные объектные модели и планирование. Пути ниже относятся к известной структуре концептуально, не являются утверждением о текущем checkout.

```text
SWF container -> version-aware tag parser -> resources / timeline
                       |                  |
             AVM1 Actions           AVM2 ABC + verifier
             interp / JIT           interp / JIT / GC
                       \                  /
                       runtime adapters
      graphics2D / Stage3D / text / audio / video / network
                  frontends + debugger
AS1 / AS2 / AS3 / Limbo -> FIR v1 -> target-specific bytecode -> linker
```

| Подсистема | Предлагаемое изменение | Приёмочный тест (EN) |
| --- | --- | --- |
| Loader / parser | FWS/CWS/ZWS; битовый ридер, twips, знаковые поля, ограниченные tag-reader и аллокации. | Malformed size, truncation, recursive sprite, compression bomb, unknown tag. |
| Timeline & display | Общие ресурсы рендера, отдельные модели глубин AVM1 и дерева AVM2; маски, blend, фильтры, nine-slice. | Golden pixel tests at SWF 1/3/8/9/10, event order. |
| AVM1 | Сохранить интерпретатор/JIT, учесть версионные преобразования/регистр имён, underflow, scope и target. | Differential traces across SWF4/5/6/7/8 and late AVM1 SWFs. |
| AVM2 | Отдельный ABC-reader, verifier, traits, multinames, домены, инициализация классов, интерпретатор, GC roots и исключения. | Invalid bytecode rejection; verifier CFG joins; exception tables; inheritance; E4X. |
| JIT & FIR | Общий низкоуровневый FIR, раздельные семантические helper; явные рёбра исключений/safepoint, деоптимизация и W^X. | Same trace, output, heap and error under interpreter/JIT on x64/arm64. |
| Compiler/linker | C99 Coco/R frontend AS1/AS2/AS3/Limbo; AS3→ABC, AS1/AS2→Actions; отдельный линкер ресурсов и проверка версий. | Round trips; reproducible output; reject features above target version. |
| Text & fonts | Font1/2/3, CFF/FTE, Unicode, bidi/shaping; адаптеры или FreeType/HarfBuzz. | Glyph metrics, mixed RTL/LTR, selection, clipping, embedded fonts. |
| Multimedia | Существующий src/multimedia FFmpeg: декодеры, микшер, часы, планирование потока, разрешения захвата, опциональное ускорение. | PCM/ADPCM/MP3/VP6 etc; timestamp drift, seek, loop, no clicks on Android. |
| Stage3D | Валидированный AGAL в шейдеры backend; состояние, владение GPU-ресурсами, потеря контекста, лимиты профиля; fallback или недоступность. | Profile limits; shader op tests; malformed AGAL; context recreation; GPU memory. |
| Workers | Отдельные кучи AVM2, владение shared memory, сериализация сообщений, mutex/condition, атомарность; Limbo-каналы отдельно. | Ordering, close/terminate, deadlock tests, race detector, cancellation. |
| Host & sandbox | Разрешения сети/файлов/буфера/камеры/микрофона отдельно от версии SWF; без открытого IO по умолчанию; SDL, GTK3, Qt5, Clutter3D, Linux FB, Android. | Denied/allowed permissions, origin and cross-domain policies, fullscreen/gesture. |
| Debugger | ID VM/worker, карта исходников, offset байткода, режим интерпретатор/JIT, globals/locals/params при наличии; редактирование чувствительных данных в crash ZIP. | Non-force/force mode, exceptions, JIT stack reconstruction and source mapping. |



| SWF | Этап (не существующая нумерация R25) |
| --- | --- |
| 1–3 | loader, timeline, фигуры, звук |
| 4–7 | AVM1, прототипы, CWS, видео, исключения AS2 |
| 8 | bitmap, blend, фильтры, текст, VP6; регрессия AVM1 |
| 9 | ABC parser/verifier, AS3 interpreter, домены, GC, события |
| 10–12 | Vector, FTE, 2.5D, генерация аудио, StageVideo, touch |
| 13–16 | LZMA, AGAL, профили Stage3D, текстуры |
| 17–18 | Worker/IPC/синхронизация и телеметрия |
| 19–25 | чтение графики, геймпады, профили GPU |
| 26–43 | проверка версий членов, API хоста, безопасность и регрессия |



## 9. Как завершить инвентаризацию API

Для исчерпывающего API diff получить авторизованные исторические playerglobal.swc для FP9, 10.0, 10.1, 10.2, 10.3, 11.0–11.9, 12–32; сохранить SHA256, источник, FP версию и target компилятора. Распаковать catalog.xml/library.swf, разобрать ABC traits/metadata. Нормализовать namespace-qualified class/member, тип, static, сигнатуру, default, наследование, API metadata; сравнить соседние снимки. Отдельно записать добавленное, удалённое, изменённое и поведение runtime. AS1/AS2 требуют исторической документации и тестов AVM1, аналога playerglobal ABC нет. Не распространять проприетарные SWC и не считать AIR SWC эквивалентом.

```text
swf_version,player_build,api_id,vm,namespace,class,member,kind,
signature,change,source,evidence,platform,flashvm_status,test_id
```

Статусы: UNKNOWN, PARSED, INTERPRETED, JIT, HOST_DEPENDENT, CONFORMANT, UNSUPPORTED. Приёмка требует позитивных и негативных тестов для каждой версии; чтение заголовка не равно совместимости. Использовать оригинальные сгенерированные fixtures и сравнить trace interpreter/JIT, хеши кадров с допусками, число аудиосэмплов и порядок событий. Проверять поздний заголовок даже при ранних тегах. Осталось исследовать точные API поздних выпусков с ?, порог недокументированного тега 94, точные пороги кодеков/опкодов, различия NPAPI/PPAPI/ActiveX/projector и полный diff SWC.

## 10. Источники

- **S1** — [Adobe SWF File Format Specification v19, 2012](https://open-flash.github.io/mirrors/swf-spec-19.pdf)

- **S2** — [Adobe AVM2 Overview, May 2007](https://jmendeth.com/snapshot/4d9475cfb10af8142e331551dc9b91e1217dc8c6/media/2014-05-17-reverse-engineering-flash/avm2overview.pdf)

- **S3** — [AS3 API reference (Adobe documentation mirror; Runtime Versions on members)](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/)

- **S4** — [Ruffle SWF/FP/API version chart](https://github.com/ruffle-rs/ruffle/wiki/SWF-version-chart)

- **S5** — [Adobe documentation: communicating between workers](https://docs.ruffle.rs/en_US/as3/dev/WS2f73111e7a180bd0-5856a8af1390d64d08c-7ffe.html)

- **S6** — [Library of Congress: SWF family and historical specification archives](https://wwws.loc.gov/preservation/digital/formats/fdd/fdd000629.shtml)

- **S7** — [Adobe Flash EOL](https://www.adobe.com/products/flashplayer/end-of-life.html)

- **S8** — [Flash Player 23 release announcement excerpt (secondary archive)](https://nautilus.bjornweb.nl/files/playing-in-the-sandbox-confidence-20190604.pdf)

- **S9** — [Adobe Flash avmplus ABC 46.16 format](https://github.com/adobe-flash/avmplus/blob/master/doc/abcFormat-46-16.txt)

- **S10** — [Ruffle SWF AVM specification errata](https://github.com/ruffle-rs/ruffle/wiki/SWF-AVM-Specification-Errata)

- **S11** — [SWF tags supplemental index (includes unofficial entries)](https://madetoorder.software/swf_tags)

- **S12** — [Adobe Flash Player 32 admin guide](https://developer.adobe.com/flash/devnet/flashplayer/articles/flash-player-admin-guide)

- **R1** — [Adobe FP 11.8 release](https://community.adobe.com/questions-638/7-9-2013-flash-player-11-8-release-announcement-691793)

- **R2** — [Adobe FP 11.9 release](https://community.adobe.com/questions-638/10-8-2013-flash-player-11-9-release-announcement-694808)

- **R3** — [Adobe FP 16 release (also FP 14–15 profile history)](https://community.adobe.com/questions-638/12-9-2014-release-flash-player-16-703502)

- **R4** — [Adobe FP 19 release (including FP 15/18 zoom history)](https://community.adobe.com/questions-638/9-21-2015-release-flash-player-19-708651)

- **R5** — [Adobe FP 20 release](https://community.adobe.com/questions-638/12-08-2015-release-flash-player-20-709468)

- **R6** — [Adobe FP 21 release](https://community.adobe.com/questions-638/3-10-2016-release-flash-player-21-710479)

- **R7** — [Adobe FP 22 release](https://community.adobe.com/questions-638/6-16-2016-release-flash-player-22-711470)

- **R8** — [Adobe FP 24 release](https://community.adobe.com/questions-638/12-13-2016-release-flash-player-24-712842)

- **R9** — [Adobe FP 26 release](https://community.adobe.com/questions-638/6-13-2017-release-flash-player-26-714201)

- **R10** — [Adobe FP 27 release](https://community.adobe.com/questions-638/9-12-2017-release-flash-player-27-714768)

- **S14** — [Adobe API: Mutex FP11.5](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/concurrent/Mutex.html)

- **S15** — [Adobe API: ByteArray FP11.5 shareable and atomics](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/utils/ByteArray.html)

- **S16** — [Adobe API: Context3D; instancing marked AIR20](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3D.html)

- **S17** — [Adobe API: Condition FP11.5](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/concurrent/Condition.html)

- **R11** — [Adobe FP 25 release](https://community.adobe.com/questions-638/3-14-2017-release-flash-player-25-713585)

- **R12** — [Adobe FP 28 release](https://community.adobe.com/questions-638/12-12-2017-release-flash-player-28-715280)

- **S13** — [Ruffle tag code implementation index](https://github.com/ruffle-rs/ruffle/blob/master/swf/src/tag_code.rs)

Исторические release notes Adobe частично удалены; R1–R12 — сохранившиеся объявления, не полный архив. S3 — зеркало API; S11/S13 — вторичные/реализационные источники, не нормативные спецификации. S6 указывает на ранние редакции спецификации.
