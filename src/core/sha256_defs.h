#ifndef CORE_SHA256_DEFS_H
#define CORE_SHA256_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define SHA256_DIGEST_SIZE_BYTES 32u
#define SHA256_BLOCK_SIZE_BYTES 64u
#define SHA256_ROUNDS_COUNT 64u

#define SHA256_K_00 0x428a2f98u
#define SHA256_K_01 0x71374491u
#define SHA256_K_02 0xb5c0fbcfu
#define SHA256_K_03 0xe9b5dba5u
#define SHA256_K_04 0x3956c25bu
#define SHA256_K_05 0x59f111f1u
#define SHA256_K_06 0x923f82a4u
#define SHA256_K_07 0xab1c5ed5u
#define SHA256_K_08 0xd807aa98u
#define SHA256_K_09 0x12835b01u
#define SHA256_K_10 0x243185beu
#define SHA256_K_11 0x550c7dc3u
#define SHA256_K_12 0x72be5d74u
#define SHA256_K_13 0x80deb1feu
#define SHA256_K_14 0x9bdc06a7u
#define SHA256_K_15 0xc19bf174u
#define SHA256_K_16 0xe49b69c1u
#define SHA256_K_17 0xefbe4786u
#define SHA256_K_18 0x0fc19dc6u
#define SHA256_K_19 0x240ca1ccu
#define SHA256_K_20 0x2de92c6fu
#define SHA256_K_21 0x4a7484aau
#define SHA256_K_22 0x5cb0a9dcu
#define SHA256_K_23 0x76f988dau
#define SHA256_K_24 0x983e5152u
#define SHA256_K_25 0xa831c66du
#define SHA256_K_26 0xb00327c8u
#define SHA256_K_27 0xbf597fc7u
#define SHA256_K_28 0xc6e00bf3u
#define SHA256_K_29 0xd5a79147u
#define SHA256_K_30 0x06ca6351u
#define SHA256_K_31 0x14292967u
#define SHA256_K_32 0x27b70a85u
#define SHA256_K_33 0x2e1b2138u
#define SHA256_K_34 0x4d2c6dfcu
#define SHA256_K_35 0x53380d13u
#define SHA256_K_36 0x650a7354u
#define SHA256_K_37 0x766a0abbu
#define SHA256_K_38 0x81c2c92eu
#define SHA256_K_39 0x92722c85u
#define SHA256_K_40 0xa2bfe8a1u
#define SHA256_K_41 0xa81a664bu
#define SHA256_K_42 0xc24b8b70u
#define SHA256_K_43 0xc76c51a3u
#define SHA256_K_44 0xd192e819u
#define SHA256_K_45 0xd6990624u
#define SHA256_K_46 0xf40e3585u
#define SHA256_K_47 0x106aa070u
#define SHA256_K_48 0x19a4c116u
#define SHA256_K_49 0x1e376c08u
#define SHA256_K_50 0x2748774cu
#define SHA256_K_51 0x34b0bcb5u
#define SHA256_K_52 0x391c0cb3u
#define SHA256_K_53 0x4ed8aa4au
#define SHA256_K_54 0x5b9cca4fu
#define SHA256_K_55 0x682e6ff3u
#define SHA256_K_56 0x748f82eeu
#define SHA256_K_57 0x78a5636fu
#define SHA256_K_58 0x84c87814u
#define SHA256_K_59 0x8cc70208u
#define SHA256_K_60 0x90befffau
#define SHA256_K_61 0xa4506cebu
#define SHA256_K_62 0xbef9a3f7u
#define SHA256_K_63 0xc67178f2u

#define SHA256_H_INIT_0 0x6a09e667u
#define SHA256_H_INIT_1 0xbb67ae85u
#define SHA256_H_INIT_2 0x3c6ef372u
#define SHA256_H_INIT_3 0xa54ff53au
#define SHA256_H_INIT_4 0x510e527fu
#define SHA256_H_INIT_5 0x9b05688cu
#define SHA256_H_INIT_6 0x1f83d9abu
#define SHA256_H_INIT_7 0x5be0cd19u

#define SHA256_PAD_BYTE 0x80u
#define SHA256_ZERO_BYTE 0x00u
#define SHA256_PAD_LENGTH_BYTES 56u
#define SHA256_BITS_PER_BYTE 8u
#define SHA256_BYTE_MASK 0xffu

#define SHA256_U32_ZERO 0u
#define SHA256_U32_ONE 1u
#define SHA256_SZ_ZERO ((size_t)0u)
#define SHA256_SZ_ONE ((size_t)1u)
#define SHA256_STATE_WORDS 8u

#define SHA256_SHIFT_02 2u
#define SHA256_SHIFT_03 3u
#define SHA256_SHIFT_06 6u
#define SHA256_SHIFT_07 7u
#define SHA256_SHIFT_08 8u
#define SHA256_SHIFT_10 10u
#define SHA256_SHIFT_11 11u
#define SHA256_SHIFT_13 13u
#define SHA256_SHIFT_16 16u
#define SHA256_SHIFT_17 17u
#define SHA256_SHIFT_18 18u
#define SHA256_SHIFT_19 19u
#define SHA256_SHIFT_22 22u
#define SHA256_SHIFT_24 24u
#define SHA256_SHIFT_25 25u
#define SHA256_SHIFT_56 56u

#define SHA256_BITS_TOTAL_WORD 32u
#define SHA256_SCHEDULE_INIT_WORDS 16u
#define SHA256_LEN_ENCODE_BYTES 8u

#define SHA256_IDX_0 0u
#define SHA256_IDX_1 1u
#define SHA256_IDX_2 2u
#define SHA256_IDX_3 3u
#define SHA256_IDX_4 4u
#define SHA256_IDX_5 5u
#define SHA256_IDX_6 6u
#define SHA256_IDX_7 7u

#define SHA256_OFFSET_1 1u
#define SHA256_OFFSET_2 2u
#define SHA256_OFFSET_3 3u
#define SHA256_OFFSET_7 7u
#define SHA256_OFFSET_15 15u
#define SHA256_OFFSET_16 16u

#endif
