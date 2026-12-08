/*
 * Portable bcrypt implementation — Blowfish header
 * Based on OpenBSD blowfish (public domain by Niels Provos)
 * Adapted for cross-platform C++ use (Linux + macOS)
 */
#ifndef PORTABLE_BLOWFISH_H
#define PORTABLE_BLOWFISH_H

#include <cstddef>
#include <cstdint>

#define BLF_N        16       /* Number of Subkeys */
#define BLF_MAXKEYLEN ((56+3)/4)

/* Blowfish context */
typedef struct BlowfishContext {
    uint32_t S[4][256]; /* S-Boxes */
    uint32_t P[BLF_N + 2]; /* Subkeys */
} blf_ctx;

/* Raw Blowfish operations */
void Blowfish_initstate(blf_ctx *c);
void Blowfish_expand0state(blf_ctx *c, const uint8_t *key, uint16_t keybytes);
void Blowfish_expandstate(blf_ctx *c, const uint8_t *data, uint16_t databytes,
                          const uint8_t *key, uint16_t keybytes);
void Blowfish_encipher(blf_ctx *c, uint32_t *xl, uint32_t *xr);

/* Bcrypt operations */
int bcrypt_hashpass(const char *key, const char *salt, char *hash, size_t hashlen);
void bcrypt_gensalt(char *salt, size_t saltlen, int rounds, const uint8_t *csalt);

/* Encode/decode bcrypt base64 */
void bcrypt_encode_base64(char *dst, const uint8_t *src, size_t srclen);
int bcrypt_decode_base64(uint8_t *dst, size_t dstlen, const char *src);

#endif /* PORTABLE_BLOWFISH_H */
