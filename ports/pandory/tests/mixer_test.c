/* The sound mixer's vector code: SSE2 on the PC against NEON (sse2neon) on ARM. Both print a hash per operation; they must agree. */
#include "src/audio/mixer.c"
static uint32_t rs = 12345;
static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static uint64_t H;
static void hash(const void* p, size_t n) { const uint8_t* b = p; while (n--) H = (H ^ *b++) * 1099511628211ull; }
static void fill(void* p, size_t n) { uint8_t* b = p; while (n--) *b++ = rnd() >> 7; }
#define A(x) (uint16_t)(0x450 + OFF + (x))
#ifndef OFF
#define OFF 0
#endif
int main(void) {
    static _Alignas(16) int16_t book[8 * 16], st[64];
    static ADPCM_STATE as; static RESAMPLE_STATE res;
    for (int op = 0; op < 4; op++) {
        H = 14695981039346656037ull;
        for (int it = 0; it < 4000; it++) {
            fill(&rspa.buf, sizeof rspa.buf);
            int len = 32 * (1 + rnd() % 10);
            if (op == 0) {
                for (int i = 0; i < 128; i++) book[i] = (int16_t)(rnd() % 4096) - 2048;
                aLoadADPCMImpl(sizeof book, book);
                for (int i = 0; i < 0x200; i += 9) rspa.buf.as_u8[i] = (rnd() % 13) << 4 | (rnd() % 8);
                fill(as, sizeof as);
                aSetBufferImpl(0, A(0), A(0x220), len);
                aADPCMdecImpl(it % 5 == 0, as); hash(as, sizeof as);
            } else if (op == 1) {
                fill(res, sizeof res); res[5] = 0;
                aSetBufferImpl(0, A(0x40), A(0x500), len);
                aResampleImpl(it % 5 == 0, rnd() % 0x8000, res); hash(res, 5 * 2);
            } else if (op == 2) {
                uint32_t r[8]; /* one by one: the order of calls in an argument list is the compiler's choice */
                for (int i = 0; i < 8; i++) r[i] = rnd();
                aEnvSetup1Impl(r[0] & 0x7f, r[1], r[2] % 512 - 256, r[3] % 512 - 256);
                aEnvSetup2Impl(r[4], r[5]);
                aEnvMixerImpl(A(0), len / 2, r[6] & 1, r[6] & 2, r[6] & 4, A(0x200), A(0x380), A(0x500), A(0x680));
            } else {
                aMixImpl(it % 7 ? (int16_t)rnd() : -0x8000, A(0), A(0x400), len);
            }
            hash(&rspa.buf, sizeof rspa.buf);
        }
        printf("op %d %016llx\n", op, (unsigned long long)H);
    }
    return 0;
}
