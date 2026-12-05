/* Copyright (c) 2026 bhgv
 * EN: Export a qualified player exchange as an ordinary virtual file.
 * RU: Выдать точный порт обмена плеера обычным виртуальным файлом.
 */
#ifndef DVM_FLASHVM_PORT_FILE_H
#define DVM_FLASHVM_PORT_FILE_H
#include "vfs/provider.h"
struct StyxClient;

/* EN: Pin the exact player session and port name. Each successful open owns a distinct fid.
 * RU: Удержать точную сессию плеера и имя порта. Каждое успешное открытие владеет отдельным fid. */
DVM_Provider *dvm_flashvm_port_file(struct StyxClient *client, const char *name, int exclusive);
#endif
