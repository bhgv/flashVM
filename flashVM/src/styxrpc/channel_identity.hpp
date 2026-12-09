/* Copyright (c) 2026 bhgv
 * EN: Recognize the existing managed StyxRPC Channel wrapper without opening an endpoint.
 * RU: Распознавать управляемую обёртку Channel StyxRPC без открытия канала.
 */
#ifndef FVM_STYXRPC_CHANNEL_IDENTITY_HPP
#define FVM_STYXRPC_CHANNEL_IDENTITY_HPP
#include "flashvm/value.h"


/* EN: Recognize an owner-local channel handle, including one whose fid was closed.
 * RU: Распознать канал контекста, включая объект с уже закрытым fid. */
bool fvm_styxrpc_channel_instance(FVM_Context *context, FVM_Object *object);

#endif
