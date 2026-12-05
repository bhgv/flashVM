/* Copyright (c) 2026 bhgv
 * EN: A one-use native admission permission read through the reverse source grant.
 * RU: Одно разрешение на запуск, читаемое из нативной встречной выдачи источника.
 */
#ifndef DVM_MIGRATION_PERMIT_H
#define DVM_MIGRATION_PERMIT_H

struct DVM_Provider;
typedef struct DVM_MigrationPermit DVM_MigrationPermit;

/* EN: Return a new owned view with the optional borrowed original capabilities and one private file.
 * The permit is borrowed while the returned view is held. Failure clears it.
 * RU: Вернуть представление с необязательными исходными полномочиями и приватным файлом.
 * Разрешение заимствовано, пока удерживается новый корень. При отказе оно обнуляется. */
struct DVM_Provider *dvm_migration_permit_view(struct DVM_Provider *, DVM_MigrationPermit **);

/* EN: Allow one recipient read after every source owner has been sealed.
 * RU: Разрешить одно чтение получателя после запечатывания всех владельцев источника. */
void dvm_migration_permit_offer(DVM_MigrationPermit *);

/* EN: Seal an unclaimed permit. One proves that the remote group cannot have been launched.
 * RU: Отозвать незабранное разрешение. Единица доказывает, что удалённая группа не запустилась. */
int dvm_migration_permit_revoke(DVM_MigrationPermit *);

/* EN: Read the exact activation permission through a borrowed reverse program view.
 * RU: Прочитать точное разрешение через заимствованное встречное представление программы. */
int dvm_migration_permit_claim(struct DVM_Provider *);
#endif
