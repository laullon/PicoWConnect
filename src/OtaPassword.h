#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <bearssl/bearssl_hmac.h>

namespace picowconnect {
namespace ota {
constexpr char path[] = "/pwc.ota";
constexpr char next[] = "/pwc.ota.tmp";
struct Verifier {
    uint8_t salt[16];
    uint8_t digest[32];
};

inline bool enabled() { return LittleFS.exists(path); }

// PBKDF2-HMAC-SHA256 with a single 32-byte block, using BearSSL for the PRF.
// The file format fixes both the iteration count and the output length.
inline void derive(const char* password, const uint8_t salt[16], uint8_t out[32]) {
    const uint8_t index[] = {0, 0, 0, 1};
    uint8_t block[32];
    br_hmac_key_context key;
    br_hmac_key_init(&key, &br_sha256_vtable, password, strlen(password));
    br_hmac_context ctx;
    br_hmac_init(&ctx, &key, 32);
    br_hmac_update(&ctx, salt, 16);
    br_hmac_update(&ctx, index, 4);
    br_hmac_out(&ctx, block);
    memcpy(out, block, 32);
    for (unsigned round = 1; round < 10000; ++round) {
        br_hmac_init(&ctx, &key, 32);
        br_hmac_update(&ctx, block, 32);
        br_hmac_out(&ctx, block);
        for (size_t j = 0; j < 32; ++j) out[j] ^= block[j];
        if ((round & 127) == 0) yield();
    }
}

inline bool authorized(const char* password) {
    if (!enabled()) return !password;
    if (!password) return false;
    Verifier stored;
    File f = LittleFS.open(path, "r");
    if (!f || f.size() != sizeof(stored) ||
        f.read(reinterpret_cast<uint8_t*>(&stored), sizeof(stored)) != sizeof(stored)) return false;
    f.close();
    uint8_t candidate[32];
    derive(password, stored.salt, candidate);
    volatile unsigned diff = 0;
    for (size_t i = 0; i < 32; ++i) diff = diff | (stored.digest[i] ^ candidate[i]);
    return diff == 0;
}

inline bool save(const char* password) {
    if (!password) return enabled() && LittleFS.remove(path);
    Verifier stored;
    for (size_t i = 0; i < sizeof(stored.salt); i += 4) {
        uint32_t random = rp2040.hwrand32();
        memcpy(stored.salt + i, &random, 4);
    }
    derive(password, stored.salt, stored.digest);
    File f = LittleFS.open(next, "w");
    if (!f) return false;
    bool ok = f.write(reinterpret_cast<const uint8_t*>(&stored), sizeof(stored)) == sizeof(stored);
    f.close();
    if (ok && LittleFS.rename(next, path)) return true;
    LittleFS.remove(next);
    return false;
}
}
}
