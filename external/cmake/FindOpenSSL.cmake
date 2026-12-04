# Copyright (c) 2026 bhgv
# EN: Expose the bundled OpenSSL-compatible AWS-LC targets to libcurl.
# RU: Передать libcurl цели AWS-LC с совместимым API OpenSSL.
set(OPENSSL_INCLUDE_DIR "${CMAKE_CURRENT_LIST_DIR}/../aws-lc/upstream/include")
set(OPENSSL_SSL_LIBRARY OpenSSL::SSL)
set(OPENSSL_CRYPTO_LIBRARY OpenSSL::Crypto)
set(OPENSSL_LIBRARIES OpenSSL::SSL OpenSSL::Crypto)
set(OPENSSL_FOUND TRUE)
set(OpenSSL_FOUND TRUE)
