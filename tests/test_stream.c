#include <string.h>
#include "hc128.h"
#include "test_util.h"
#include "vectors/init_state.h"

/* Nap san bang P, Q sau khoi tao vao state */
static void load_init_state(hc128_state *state,
                            const uint32_t P[HC128_TABLE_WORDS],
                            const uint32_t Q[HC128_TABLE_WORDS])
{
    memcpy(state->P, P, sizeof(state->P));
    memcpy(state->Q, Q, sizeof(state->Q));
    state->counter = 0;
    state->buffer_left = 0;
}

/* 1. Tu dau tien cua next_word khop 4 byte dau cua _KEYSTREAM */
static void test_next_word_vector(const uint32_t P[HC128_TABLE_WORDS],
                                  const uint32_t Q[HC128_TABLE_WORDS],
                                  const uint8_t expected_ks[64])
{
    hc128_state state;
    uint8_t first4[4];

    load_init_state(&state, P, Q);
    uint32_t w = hc128_next_word(&state);
    hc128_word_to_bytes(w, first4);

    ASSERT_EQ_BYTES(expected_ks, first4, 4);
}

/* 2. Keystream 64 byte khop _KEYSTREAM */
static void test_keystream_64_vector(const uint32_t P[HC128_TABLE_WORDS],
                                     const uint32_t Q[HC128_TABLE_WORDS],
                                     const uint8_t expected_ks[64])
{
    hc128_state state;
    uint8_t out[64];

    load_init_state(&state, P, Q);
    hc128_keystream(&state, out, sizeof(out));

    ASSERT_EQ_BYTES(expected_ks, out, 64);
}

/* 3. Lay le 1, 3, 5, 7... byte moi lan, ghep lai van khop */
static void test_keystream_chunked_vector(const uint32_t P[HC128_TABLE_WORDS],
                                          const uint32_t Q[HC128_TABLE_WORDS],
                                          const uint8_t expected_ks[64])
{
    hc128_state state;
    uint8_t out[64];
    size_t pos = 0;
    size_t step = 1;

    load_init_state(&state, P, Q);
    while (pos < sizeof(out)) {
        size_t chunk = step;
        if (pos + chunk > sizeof(out)) {
            chunk = sizeof(out) - pos;
        }
        hc128_keystream(&state, &out[pos], chunk);
        pos += chunk;
        step += 2; /* 1, 3, 5, 7, 9, 11, 13, 15 (tong = 64 byte) */
    }

    ASSERT_EQ_BYTES(expected_ks, out, 64);
}

/* 4. Crypt: ma hoa toan byte 0 ra dung keystream, giai ma ra lai ban goc */
static void test_crypt_vector(const uint32_t P[HC128_TABLE_WORDS],
                              const uint32_t Q[HC128_TABLE_WORDS],
                              const uint8_t expected_ks[64])
{
    hc128_state state;
    uint8_t zeros[64] = {0};
    uint8_t cipher[64];
    uint8_t plain[64];
    uint8_t recovered[64];

    /* Ma hoa mang toan 0 -> ket qua phai bang keystream */
    load_init_state(&state, P, Q);
    hc128_crypt(&state, zeros, cipher, sizeof(zeros));
    ASSERT_EQ_BYTES(expected_ks, cipher, 64);

    /* Tao ban ro mau, ma hoa roi giai ma kiem tra khop ban goc */
    for (size_t i = 0; i < sizeof(plain); i++) {
        plain[i] = (uint8_t)(i * 7 + 3);
    }

    load_init_state(&state, P, Q);
    hc128_crypt(&state, plain, cipher, sizeof(plain));

    load_init_state(&state, P, Q);
    hc128_crypt(&state, cipher, recovered, sizeof(cipher));

    ASSERT_EQ_BYTES(plain, recovered, 64);
}

static void test_set2_v0_next_word(void)
{
    test_next_word_vector(SET2_V0_P, SET2_V0_Q, SET2_V0_KEYSTREAM);
}

static void test_set2_v0_keystream_64(void)
{
    test_keystream_64_vector(SET2_V0_P, SET2_V0_Q, SET2_V0_KEYSTREAM);
}

static void test_set2_v0_keystream_chunked(void)
{
    test_keystream_chunked_vector(SET2_V0_P, SET2_V0_Q, SET2_V0_KEYSTREAM);
}

static void test_set2_v0_crypt(void)
{
    test_crypt_vector(SET2_V0_P, SET2_V0_Q, SET2_V0_KEYSTREAM);
}

static void test_set6_v0_next_word(void)
{
    test_next_word_vector(SET6_V0_P, SET6_V0_Q, SET6_V0_KEYSTREAM);
}

static void test_set6_v0_keystream_64(void)
{
    test_keystream_64_vector(SET6_V0_P, SET6_V0_Q, SET6_V0_KEYSTREAM);
}

static void test_set6_v0_keystream_chunked(void)
{
    test_keystream_chunked_vector(SET6_V0_P, SET6_V0_Q, SET6_V0_KEYSTREAM);
}

static void test_set6_v0_crypt(void)
{
    test_crypt_vector(SET6_V0_P, SET6_V0_Q, SET6_V0_KEYSTREAM);
}

int main(void)
{
    RUN_TEST(test_set2_v0_next_word);
    RUN_TEST(test_set2_v0_keystream_64);
    RUN_TEST(test_set2_v0_keystream_chunked);
    RUN_TEST(test_set2_v0_crypt);

    RUN_TEST(test_set6_v0_next_word);
    RUN_TEST(test_set6_v0_keystream_64);
    RUN_TEST(test_set6_v0_keystream_chunked);
    RUN_TEST(test_set6_v0_crypt);

    return test_summary();
}