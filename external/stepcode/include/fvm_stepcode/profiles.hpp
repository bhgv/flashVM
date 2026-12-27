/* Copyright (c) 2026 bhgv
 * EN: Distinct STEPcode schema initialization entry points for native consumers.
 * RU: Отдельные точки инициализации схем STEPcode для нативных потребителей.
 */
#ifndef FVM_STEPCODE_PROFILES_HPP
#define FVM_STEPCODE_PROFILES_HPP

class Registry;


/* EN: Populate borrowed registry with AP203 edition 1 descriptors, as called
 * by its constructor. Requires the fvm_stepcode_ap203 target, no concurrent
 * registry initialization or shared guest use is supported.
 * RU: Заполнить заимствованный registry дескрипторами AP203 изд.1 из конструктора.
 * Требуется fvm_stepcode_ap203; параллельная инициализация и гостевой доступ
 * не поддерживаются.
 */
void fvm_stepcode_schema_init_ap203(Registry &registry);


/* EN: Initialize borrowed registry for AP203 edition 2; link fvm_stepcode_ap203e2.
 * Registry owns descriptors; same single-owner restrictions as AP203.
 * RU: Инициализировать заимствованный registry для AP203 изд.2;
 * связать fvm_stepcode_ap203e2. Реестр владеет дескрипторами, ограничения как у AP203.
 */
void fvm_stepcode_schema_init_ap203e2(Registry &registry);


/* EN: Initialize borrowed registry for AP214 edition 3; link fvm_stepcode_ap214.
 * Registry owns descriptors; same single-owner restrictions as AP203.
 * RU: Инициализировать заимствованный registry для AP214 изд.3;
 * связать fvm_stepcode_ap214. Реестр владеет дескрипторами, ограничения как у AP203.
 */
void fvm_stepcode_schema_init_ap214(Registry &registry);


/* EN: Initialize borrowed registry for the pinned AP242 MIM longform schema;
 * link fvm_stepcode_ap242. Registry owns descriptors; single-owner.
 * RU: Инициализировать заимствованный registry для закреплённой схемы AP242 MIM;
 * связать fvm_stepcode_ap242. Реестр владеет дескрипторами; один владелец.
 */
void fvm_stepcode_schema_init_ap242(Registry &registry);

#endif
