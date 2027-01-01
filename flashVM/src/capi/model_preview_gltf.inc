/* Copyright (c) 2027 bhgv
 * EN: Normalize one embedded glTF document for the existing GLB importers.
 * RU: Подготовить единый документ glTF для штатных загрузчиков GLB.
 */
#ifdef FVM_MODEL_PREVIEW_MODELIO
#include "modelio/gltf_embedded.h"
#include "flashvm/binary_text.h"
#include <cstring>
#endif


/* EN/RU: See model_preview_private.hpp. / См. model_preview_private.hpp. */
FVM_PreviewDocument::~FVM_PreviewDocument()
{
#ifdef FVM_MODEL_PREVIEW_MODELIO
    modelio_glb_free_bytes(bytes);
#endif
}


/* EN/RU: See model_preview_private.hpp. / См. model_preview_private.hpp. */
bool FVM_PreviewDocument::load(const char *text, size_t length, size_t budget)
{
#ifdef FVM_MODEL_PREVIEW_MODELIO
    modelio_gltf_embedded_info info;
    size_t decoded = 0;
    if (bytes || modelio_gltf_embedded_buffer(text,length,&info) != MODELIO_GLB_OK ||
        fvm_binary_text_decode(FVM_BINARY_TEXT_BASE64,text+info.offset,info.length,0,0,&decoded) != FVM_OK ||
        decoded != info.byte_length || decoded >= budget)
    {
        return false;
    }
    const size_t kept = length-(info.after-info.first);
    if (kept >= budget-decoded)
    {
        return false;
    }
    fvm_detail::vector<unsigned char> bin(decoded);
    fvm_detail::vector<unsigned char> json(kept);
    if (fvm_binary_text_decode(FVM_BINARY_TEXT_BASE64,text+info.offset,info.length,
        bin.begin(),bin.size(),&decoded) != FVM_OK)
    {
        return false;
    }
    std::memcpy(json.begin(),text,info.first);
    std::memcpy(json.begin()+info.first,text+info.after,length-info.after);
    return modelio_glb_encode(json.begin(),kept,bin.begin(),decoded,budget-kept-decoded,
        &bytes,&size) == MODELIO_GLB_OK;
#else
    (void)text;
    (void)length;
    (void)budget;
    return false;
#endif
}
