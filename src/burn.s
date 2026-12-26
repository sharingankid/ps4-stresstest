// Fournaise - GPU load program (original work, GCN instruction set of the PS4 graphics chip).
//
// Every lane runs 16 independent sequences of x = c - x*x with c = 1.9. The values stay
// between -1.71 and 1.9 for ever, and each step amplifies differences, so a wrong bit in any
// operation ends up changing the checksum the lane writes. The starting values depend only on
// the lane and on the seed: every group must therefore produce the same 64 words, which the
// processor computes on its side with the same arithmetic (see gpu.cpp).
//
// In:  s0-s3 output buffer, s4 number of loops, s5 seed, s6 group number, v0 lane (0..63)
// Out: one 32-bit checksum per lane

        s_mov_b32     vcc_hi, FOOTER_SLOT          // position of the footer, as tools expect it
        s_lshl_b32    s7, s6, 8                    // group * 64 lanes * 4 bytes
        v_lshlrev_b32 v1, 2, v0
        v_add_i32     v1, vcc, s7, v1              // where this lane writes
        v_mov_b32     v21, 0x9e3779b1              // odd multiplier used to scramble bits
        v_mov_b32     v20, 0x3ff33333              // c = 1.9
        v_mov_b32     v2, 0                        // checksum
        v_xor_b32     v3, s5, v0
        v_mul_lo_u32  v3, v3, v21
        .irp r, 4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19
        v_mul_lo_u32  v3, v3, v21
        v_add_i32     v3, vcc, 0x7f4a7c15, v3
        v_lshrrev_b32 v22, 9, v3
        v_or_b32      v22, 1.0, v22                // a float between 1 and 2
        v_add_f32     v\r, 0xbfc00000, v22         // minus 1.5
        .endr
        s_mov_b32     s8, s4
burn:
        .rept 8
        .irp r, 4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19
        v_mad_f32     v\r, -v\r, v\r, v20
        .endr
        .endr
        .irp r, 4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19
        v_xor_b32     v2, v2, v\r
        .endr
        v_mul_lo_u32  v2, v2, v21
        s_sub_u32     s8, s8, 1
        s_cmp_lg_u32  s8, 0
        s_cbranch_scc1 burn
        buffer_store_dword v2, v1, s[0:3], 0 offen
        s_endpgm
