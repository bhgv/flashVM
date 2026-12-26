/* Copyright (c) 2026 bhgv
 * EN: Check the real linked bundled HTTP SDK and optional RTMP SDK identity.
 * RU: Проверить идентичность реально связанных SDK HTTP и необязательного RTMP.
 */
#include <stdio.h>
#include <string.h>
#include <curl/curl.h>
#ifdef FVM_TEST_BUNDLED_RTMP
#include <librtmp/rtmp.h>
#endif


/* EN: Return nonzero when the counted-by-NULL protocol list contains name.
 * RU: Вернуть неноль, если список protocols с NULL в конце содержит name.
 */
static int supports_protocol(const char *const *protocols, const char *name)
{
    if (protocols != NULL) {
        while (*protocols != NULL) {
            if (strcmp(*protocols, name) == 0) {
                return 1;
            }
            ++protocols;
        }
    }
    return 0;
}


/* EN: Initialize and close curl once; compare headers, runtime identity,
 * TLS provider, protocols and zlib support. Return failure, never skip.
 * RU: Однократно открыть и закрыть curl; сверить заголовки, версию библиотеки,
 * провайдера TLS, протоколы и zlib. Вернуть ошибку, а не пропуск теста.
 */
int main(void)
{
    const curl_version_info_data *version;
    int ok;

    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) {
        fprintf(stderr, "Bundled libcurl initialization failed\n");
        return 1;
    }
    version = curl_version_info(CURLVERSION_NOW);
    ok = version != NULL && version->version != NULL && version->ssl_version != NULL &&
        version->version_num == LIBCURL_VERSION_NUM &&
        strcmp(version->version, LIBCURL_VERSION) == 0 &&
        strncmp(version->version, "8.23.0", 6) == 0 &&
        (version->features & CURL_VERSION_SSL) != 0 &&
        (version->features & CURL_VERSION_LIBZ) != 0 &&
        supports_protocol(version->protocols, "http") &&
        supports_protocol(version->protocols, "https");
#ifdef _WIN32
    ok = ok && strstr(version->ssl_version, "Schannel") != NULL;
#else
    ok = ok && strstr(version->ssl_version, "AWS-LC/1.73.0") != NULL;
#endif
    if (version != NULL && version->version != NULL && version->ssl_version != NULL) {
        printf("libcurl %s, TLS %s\n", version->version, version->ssl_version);
    }
#ifdef FVM_TEST_BUNDLED_RTMP
    printf("librtmp %d\n", RTMP_LibVersion());
    ok = ok && RTMP_LibVersion() == RTMP_LIB_VERSION;
#endif
    curl_global_cleanup();
    if (!ok) {
        fprintf(stderr, "Bundled network SDK identity or capability mismatch\n");
        return 1;
    }
    return 0;
}
