/* Copyright (c) 2026 bhgv
 * EN: Defaults, private storage and graph identities for historical clip settings.
 * RU: Исходные значения, частное хранение и идентификаторы старых настроек клипа.
 */
#ifndef FVM_MOVIECLIP_LEGACY_OPTIONS_CONSTANTS_H
#define FVM_MOVIECLIP_LEGACY_OPTIONS_CONSTANTS_H /* Guard the private option constants. */
#define FVM_MOVIECLIP_SOUND_BUFFER_DEFAULT 5L /* Initial context-wide seconds / Исходные секунды. */
#define FVM_MOVIECLIP_FOCUS_RECT_KEY "focus_rect" /* Nullable clip override / Переопределение на клипе. */
#define FVM_MOVIECLIP_FOCUS_RECT_GET_CALLBACK 1217UL /* Stable named getter / Постоянный ID чтения. */
#define FVM_MOVIECLIP_FOCUS_RECT_SET_CALLBACK 1218UL /* Stable named setter / Постоянный ID записи. */
#define FVM_MOVIECLIP_SOUND_BUFFER_GET_CALLBACK 1219UL /* Stable named getter / Постоянный ID чтения. */
#define FVM_MOVIECLIP_SOUND_BUFFER_SET_CALLBACK 1220UL /* Stable named setter / Постоянный ID записи. */
#define FVM_MOVIECLIP_ROTATE_GET_CALLBACK 1221UL /* Rotation alias reader / Чтение псевдонима угла. */
#define FVM_MOVIECLIP_ROTATE_SET_CALLBACK 1222UL /* Rotation alias writer / Запись псевдонима угла. */
#endif
