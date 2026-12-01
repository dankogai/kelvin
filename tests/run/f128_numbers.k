// f128 and the other numbers (#811): an integer of any width to an f128, an f128 of any bits to an f64, an
// f32 and the integers, and an f64 to an f128, against exact arithmetic in Python's Fractions. Written by a
// script, tools/f128_refnum.py 7 40
// out: 0 bad of 372
let bits(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) { if x.hi != hi || x.lo != lo { println("BITS ", what, " ", x.hi.hex, " ", x.lo.hex); n^ += 1 } }
let same64(a:f64, b:f64, what:cstr, n:i64^) { if !(a == b && a.sign == b.sign) { println("F64 ", what, " ", a, " ", b); n^ += 1 } }
let same32(a:f32, b:f32, what:cstr, n:i64^) { if !(a == b && a.sign == b.sign) { println("F32 ", what, " ", a, " ", b); n^ += 1 } }
let main():i32 {
    var bad:i64 = 0
    bits(f128((((0x0 as u128) << 64) | (0xa69e0d37f2a74de4 as u128))), 0x403e4d3c1a6fe54e, 0x9bc8000000000000, "u128 0", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0xa69e0d37f2a74de4 as u128)) as i128)), 0xc03e4d3c1a6fe54e, 0x9bc8000000000000, "i128 0", &bad)
    bits(f128(0xa69e0d37f2a74de4 as u64), 0x403e4d3c1a6fe54e, 0x9bc8000000000000, "u64 0", &bad)
    same64(((f128){0x6f03675a1600a35a, 0xbf6711e26b0d549b}).f64, -0x111e26b0d549b7p-204, "f64 0", &bad)
    same32(((f128){0x6f03675a1600a35a, 0xbf6711e26b0d549b}).f32, -0.0, "f32 0", &bad)
    if ((f128){0x6f03675a1600a35a, 0xbf6711e26b0d549b}).i64 != 0 { println("I64 0"); bad += 1 }
    if ((f128){0x6f03675a1600a35a, 0xbf6711e26b0d549b}).u64 != (0x0 as u64) { println("U64 0"); bad += 1 }
    if ((f128){0x6f03675a1600a35a, 0xbf6711e26b0d549b}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 0"); bad += 1 }
    if ((f128){0x6f03675a1600a35a, 0xbf6711e26b0d549b}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 0"); bad += 1 }
    bits(f128(-0x1.d6527215ef7c6p-799), 0xbce0d6527215ef7c, 0x6000000000000000, "f64 in 0", &bad)
    bits(f128((((0xffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128))), 0x4077000000000000, 0x0, "u128 1", &bad)
    bits(f128(0 - ((((0xffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) as i128)), 0xc077000000000000, 0x0, "i128 1", &bad)
    same64(((f128){0x8f6d05584ef8aa38, 0xbf6dae97d0eda82f}).f64, -0x1ae97d0eda82f9p-198, "f64 1", &bad)
    same32(((f128){0x8f6d05584ef8aa38, 0xbf6dae97d0eda82f}).f32, -0xdp-149, "f32 1", &bad)
    if ((f128){0x8f6d05584ef8aa38, 0xbf6dae97d0eda82f}).i64 != 0 { println("I64 1"); bad += 1 }
    if ((f128){0x8f6d05584ef8aa38, 0xbf6dae97d0eda82f}).u64 != (0x0 as u64) { println("U64 1"); bad += 1 }
    if ((f128){0x8f6d05584ef8aa38, 0xbf6dae97d0eda82f}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 1"); bad += 1 }
    if ((f128){0x8f6d05584ef8aa38, 0xbf6dae97d0eda82f}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 1"); bad += 1 }
    bits(f128(-0x1.5dac7540a0badp-360), 0xbe975dac7540a0ba, 0xd000000000000000, "f64 in 1", &bad)
    bits(f128((((0x881ed1ae2eb154 as u128) << 64) | (0x7f15052434b9b5df as u128))), 0x4076103da35c5d62, 0xa8fe2a0a4869736c, "u128 2", &bad)
    bits(f128(0 - ((((0x881ed1ae2eb154 as u128) << 64) | (0x7f15052434b9b5df as u128)) as i128)), 0xc076103da35c5d62, 0xa8fe2a0a4869736c, "i128 2", &bad)
    same64(((f128){0xb2f14c942e05319a, 0xbc023e7dc7a2ea20}).f64, -0x13e7dc7a2ea20bp-1073, "f64 2", &bad)
    same32(((f128){0xb2f14c942e05319a, 0xbc023e7dc7a2ea20}).f32, -0.0, "f32 2", &bad)
    if ((f128){0xb2f14c942e05319a, 0xbc023e7dc7a2ea20}).i64 != 0 { println("I64 2"); bad += 1 }
    if ((f128){0xb2f14c942e05319a, 0xbc023e7dc7a2ea20}).u64 != (0x0 as u64) { println("U64 2"); bad += 1 }
    if ((f128){0xb2f14c942e05319a, 0xbc023e7dc7a2ea20}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 2"); bad += 1 }
    if ((f128){0xb2f14c942e05319a, 0xbc023e7dc7a2ea20}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 2"); bad += 1 }
    bits(f128(-0x0.00000000002ebp-1022), 0xbbd6758000000000, 0x0, "f64 in 2", &bad)
    bits(f128((((0xffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128))), 0x4077000000000000, 0x0, "u128 3", &bad)
    bits(f128(0 - ((((0xffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) as i128)), 0xc077000000000000, 0x0, "i128 3", &bad)
    same64(((f128){0x1, 0x2bc9000000000000}).f64, 0.0, "f64 3", &bad)
    same32(((f128){0x1, 0x2bc9000000000000}).f32, 0.0, "f32 3", &bad)
    if ((f128){0x1, 0x2bc9000000000000}).i64 != 0 { println("I64 3"); bad += 1 }
    if ((f128){0x1, 0x2bc9000000000000}).u64 != (0x0 as u64) { println("U64 3"); bad += 1 }
    if ((f128){0x1, 0x2bc9000000000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 3"); bad += 1 }
    if ((f128){0x1, 0x2bc9000000000000}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 3"); bad += 1 }
    bits(f128(0x1.0000000000000p+960), 0x43bf000000000000, 0x0, "f64 in 3", &bad)
    bits(f128((((0x0 as u128) << 64) | (0xd7 as u128))), 0x4006ae0000000000, 0x0, "u128 4", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0xd7 as u128)) as i128)), 0xc006ae0000000000, 0x0, "i128 4", &bad)
    bits(f128(0xd7 as u64), 0x4006ae0000000000, 0x0, "u64 4", &bad)
    same64(((f128){0x0, 0x3000000}).f64, 0.0, "f64 4", &bad)
    same32(((f128){0x0, 0x3000000}).f32, 0.0, "f32 4", &bad)
    if ((f128){0x0, 0x3000000}).i64 != 0 { println("I64 4"); bad += 1 }
    if ((f128){0x0, 0x3000000}).u64 != (0x0 as u64) { println("U64 4"); bad += 1 }
    if ((f128){0x0, 0x3000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 4"); bad += 1 }
    if ((f128){0x0, 0x3000000}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 4"); bad += 1 }
    bits(f128(0x1.9678cf94b9ae4p+517), 0x42049678cf94b9ae, 0x4000000000000000, "f64 in 4", &bad)
    bits(f128((((0x1ffffffffffff as u128) << 64) | (0xffffffffffffffff as u128))), 0x406fffffffffffff, 0xffffffffffffffff, "u128 5", &bad)
    bits(f128(0 - ((((0x1ffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) as i128)), 0xc06fffffffffffff, 0xffffffffffffffff, "i128 5", &bad)
    same64(((f128){0x1800000000000000, 0xc3fe000000000000}).f64, -0x8000000000001p972, "f64 5", &bad)
    same32(((f128){0x1800000000000000, 0xc3fe000000000000}).f32, -f32.infinity, "f32 5", &bad)
    if ((f128){0x1800000000000000, 0xc3fe000000000000}).i64 != i64.min { println("I64 5"); bad += 1 }
    if ((f128){0x1800000000000000, 0xc3fe000000000000}).u64 != (0x0 as u64) { println("U64 5"); bad += 1 }
    if ((f128){0x1800000000000000, 0xc3fe000000000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 5"); bad += 1 }
    if ((f128){0x1800000000000000, 0xc3fe000000000000}).i128 != i128.min { println("I128 5"); bad += 1 }
    bits(f128(-0x0.000000000008dp-1022), 0xbbd41a0000000000, 0x0, "f64 in 5", &bad)
    bits(f128((((0xaec6f0245bd86d40 as u128) << 64) | (0xfc891b4a6a50df4d as u128))), 0x407e5d8de048b7b0, 0xda81f9123694d4a2, "u128 6", &bad)
    same64(((f128){0xd4c28c2e7c26847f, 0x80002eae96d0cc5f}).f64, -0.0, "f64 6", &bad)
    same32(((f128){0xd4c28c2e7c26847f, 0x80002eae96d0cc5f}).f32, -0.0, "f32 6", &bad)
    if ((f128){0xd4c28c2e7c26847f, 0x80002eae96d0cc5f}).i64 != 0 { println("I64 6"); bad += 1 }
    if ((f128){0xd4c28c2e7c26847f, 0x80002eae96d0cc5f}).u64 != (0x0 as u64) { println("U64 6"); bad += 1 }
    if ((f128){0xd4c28c2e7c26847f, 0x80002eae96d0cc5f}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 6"); bad += 1 }
    if ((f128){0xd4c28c2e7c26847f, 0x80002eae96d0cc5f}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 6"); bad += 1 }
    bits(f128(-0x1.7a1d911b5e802p+51), 0xc0327a1d911b5e80, 0x2000000000000000, "f64 in 6", &bad)
    bits(f128((((0x9e1a8ef4f341e07a as u128) << 64) | (0x83f73f16dbf4a8b2 as u128))), 0x407e3c351de9e683, 0xc0f507ee7e2db7e9, "u128 7", &bad)
    same64(((f128){0x1a81682c64e50cad, 0x4405a2607b45145c}).f64, f64.infinity, "f64 7", &bad)
    same32(((f128){0x1a81682c64e50cad, 0x4405a2607b45145c}).f32, f32.infinity, "f32 7", &bad)
    if ((f128){0x1a81682c64e50cad, 0x4405a2607b45145c}).i64 != 9223372036854775807 { println("I64 7"); bad += 1 }
    if ((f128){0x1a81682c64e50cad, 0x4405a2607b45145c}).u64 != (0xffffffffffffffff as u64) { println("U64 7"); bad += 1 }
    if ((f128){0x1a81682c64e50cad, 0x4405a2607b45145c}).u128 != (((0xffffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) { println("U128 7"); bad += 1 }
    if ((f128){0x1a81682c64e50cad, 0x4405a2607b45145c}).i128 != ((((0x7fffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) as i128) { println("I128 7"); bad += 1 }
    bits(f128(0x1.84474ad2a638ap-292), 0x3edb84474ad2a638, 0xa000000000000000, "f64 in 7", &bad)
    bits(f128((((0x0 as u128) << 64) | (0x0 as u128))), 0x0, 0x0, "u128 8", &bad)
    bits(f128(0x0 as u64), 0x0, 0x0, "u64 8", &bad)
    same64(((f128){0xa268aa872607679d, 0xc016f4994093f6de}).f64, -0xfa4ca049fb6f5p-28, "f64 8", &bad)
    same32(((f128){0xa268aa872607679d, 0xc016f4994093f6de}).f32, -0x7d265p5, "f32 8", &bad)
    if ((f128){0xa268aa872607679d, 0xc016f4994093f6de}).i64 != -16403616 { println("I64 8"); bad += 1 }
    if ((f128){0xa268aa872607679d, 0xc016f4994093f6de}).u64 != (0x0 as u64) { println("U64 8"); bad += 1 }
    if ((f128){0xa268aa872607679d, 0xc016f4994093f6de}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 8"); bad += 1 }
    if ((f128){0xa268aa872607679d, 0xc016f4994093f6de}).i128 != (0 - ((((0x0 as u128) << 64) | (0xfa4ca0 as u128)) as i128)) { println("I128 8"); bad += 1 }
    bits(f128(-0x1.0000000000000p+834), 0xc341000000000000, 0x0, "f64 in 8", &bad)
    bits(f128((((0x1345124e4e25a as u128) << 64) | (0x15fc899e4fd58dbe as u128))), 0x406f345124e4e25a, 0x15fc899e4fd58dbe, "u128 9", &bad)
    bits(f128(0 - ((((0x1345124e4e25a as u128) << 64) | (0x15fc899e4fd58dbe as u128)) as i128)), 0xc06f345124e4e25a, 0x15fc899e4fd58dbe, "i128 9", &bad)
    same64(((f128){0x0, 0xc06a000001000000}).f64, -0x1000001p83, "f64 9", &bad)
    same32(((f128){0x0, 0xc06a000001000000}).f32, -0x1p107, "f32 9", &bad)
    if ((f128){0x0, 0xc06a000001000000}).i64 != i64.min { println("I64 9"); bad += 1 }
    if ((f128){0x0, 0xc06a000001000000}).u64 != (0x0 as u64) { println("U64 9"); bad += 1 }
    if ((f128){0x0, 0xc06a000001000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 9"); bad += 1 }
    if ((f128){0x0, 0xc06a000001000000}).i128 != (0 - ((((0x80000080000 as u128) << 64) | (0x0 as u128)) as i128)) { println("I128 9"); bad += 1 }
    bits(f128(-0x0.0000000000132p-1022), 0xbbd5320000000000, 0x0, "f64 in 9", &bad)
    bits(f128((((0x16c3b2ac34446 as u128) << 64) | (0xe883a1d45de00997 as u128))), 0x406f6c3b2ac34446, 0xe883a1d45de00997, "u128 10", &bad)
    bits(f128(0 - ((((0x16c3b2ac34446 as u128) << 64) | (0xe883a1d45de00997 as u128)) as i128)), 0xc06f6c3b2ac34446, 0xe883a1d45de00997, "i128 10", &bad)
    same64(((f128){0x0, 0x3f72800000000000}).f64, 0x3p-142, "f64 10", &bad)
    same32(((f128){0x0, 0x3f72800000000000}).f32, 0x3p-142, "f32 10", &bad)
    if ((f128){0x0, 0x3f72800000000000}).i64 != 0 { println("I64 10"); bad += 1 }
    if ((f128){0x0, 0x3f72800000000000}).u64 != (0x0 as u64) { println("U64 10"); bad += 1 }
    if ((f128){0x0, 0x3f72800000000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 10"); bad += 1 }
    if ((f128){0x0, 0x3f72800000000000}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 10"); bad += 1 }
    bits(f128(0x1.c3d5885ff30a8p-227), 0x3f1cc3d5885ff30a, 0x8000000000000000, "f64 in 10", &bad)
    bits(f128((((0x0 as u128) << 64) | (0x1 as u128))), 0x3fff000000000000, 0x0, "u128 11", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0x1 as u128)) as i128)), 0xbfff000000000000, 0x0, "i128 11", &bad)
    bits(f128(0x1 as u64), 0x3fff000000000000, 0x0, "u64 11", &bad)
    same64(((f128){0x800000000000000, 0x8000000000000000}).f64, -0.0, "f64 11", &bad)
    same32(((f128){0x800000000000000, 0x8000000000000000}).f32, -0.0, "f32 11", &bad)
    if ((f128){0x800000000000000, 0x8000000000000000}).i64 != 0 { println("I64 11"); bad += 1 }
    if ((f128){0x800000000000000, 0x8000000000000000}).u64 != (0x0 as u64) { println("U64 11"); bad += 1 }
    if ((f128){0x800000000000000, 0x8000000000000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 11"); bad += 1 }
    if ((f128){0x800000000000000, 0x8000000000000000}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 11"); bad += 1 }
    bits(f128(-0x1.f832becb0655bp+597), 0xc254f832becb0655, 0xb000000000000000, "f64 in 11", &bad)
    bits(f128((((0x1996a5810d60e as u128) << 64) | (0xa72991b9e8c14743 as u128))), 0x406f996a5810d60e, 0xa72991b9e8c14743, "u128 12", &bad)
    bits(f128(0 - ((((0x1996a5810d60e as u128) << 64) | (0xa72991b9e8c14743 as u128)) as i128)), 0xc06f996a5810d60e, 0xa72991b9e8c14743, "i128 12", &bad)
    same64(((f128){0x551fd8f9a2c68e45, 0x401ccd0216353d03}).f64, 0x1cd0216353d035p-23, "f64 12", &bad)
    same32(((f128){0x551fd8f9a2c68e45, 0x401ccd0216353d03}).f32, 0xe6810bp6, "f32 12", &bad)
    if ((f128){0x551fd8f9a2c68e45, 0x401ccd0216353d03}).i64 != 966804166 { println("I64 12"); bad += 1 }
    if ((f128){0x551fd8f9a2c68e45, 0x401ccd0216353d03}).u64 != (0x39a042c6 as u64) { println("U64 12"); bad += 1 }
    if ((f128){0x551fd8f9a2c68e45, 0x401ccd0216353d03}).u128 != (((0x0 as u128) << 64) | (0x39a042c6 as u128)) { println("U128 12"); bad += 1 }
    if ((f128){0x551fd8f9a2c68e45, 0x401ccd0216353d03}).i128 != ((((0x0 as u128) << 64) | (0x39a042c6 as u128)) as i128) { println("I128 12"); bad += 1 }
    bits(f128(0x1.7c98b66c1494ep+52), 0x40337c98b66c1494, 0xe000000000000000, "f64 in 12", &bad)
    bits(f128((((0x0 as u128) << 64) | (0x7fffffff as u128))), 0x401dfffffffc0000, 0x0, "u128 13", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0x7fffffff as u128)) as i128)), 0xc01dfffffffc0000, 0x0, "i128 13", &bad)
    bits(f128(0x7fffffff as u64), 0x401dfffffffc0000, 0x0, "u64 13", &bad)
    same64(((f128){0x1800000000000000, 0x3f6d000000000000}).f64, 0x8000000000001p-197, "f64 13", &bad)
    same32(((f128){0x1800000000000000, 0x3f6d000000000000}).f32, 0x1p-146, "f32 13", &bad)
    if ((f128){0x1800000000000000, 0x3f6d000000000000}).i64 != 0 { println("I64 13"); bad += 1 }
    if ((f128){0x1800000000000000, 0x3f6d000000000000}).u64 != (0x0 as u64) { println("U64 13"); bad += 1 }
    if ((f128){0x1800000000000000, 0x3f6d000000000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 13"); bad += 1 }
    if ((f128){0x1800000000000000, 0x3f6d000000000000}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 13"); bad += 1 }
    bits(f128(0x1.6ca47201a5987p+865), 0x43606ca47201a598, 0x7000000000000000, "f64 in 13", &bad)
    bits(f128((((0x1bc3823a5ef88 as u128) << 64) | (0xef02090bbfdefc15 as u128))), 0x406fbc3823a5ef88, 0xef02090bbfdefc15, "u128 14", &bad)
    bits(f128(0 - ((((0x1bc3823a5ef88 as u128) << 64) | (0xef02090bbfdefc15 as u128)) as i128)), 0xc06fbc3823a5ef88, 0xef02090bbfdefc15, "i128 14", &bad)
    same64(((f128){0x537409029620bf0d, 0x3f768b5a4265bb31}).f64, 0x18b5a4265bb315p-189, "f64 14", &bad)
    same32(((f128){0x537409029620bf0d, 0x3f768b5a4265bb31}).f32, 0xc5bp-148, "f32 14", &bad)
    if ((f128){0x537409029620bf0d, 0x3f768b5a4265bb31}).i64 != 0 { println("I64 14"); bad += 1 }
    if ((f128){0x537409029620bf0d, 0x3f768b5a4265bb31}).u64 != (0x0 as u64) { println("U64 14"); bad += 1 }
    if ((f128){0x537409029620bf0d, 0x3f768b5a4265bb31}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 14"); bad += 1 }
    if ((f128){0x537409029620bf0d, 0x3f768b5a4265bb31}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 14"); bad += 1 }
    bits(f128(0x1.d5283cb9fdbf4p+51), 0x4032d5283cb9fdbf, 0x4000000000000000, "f64 in 14", &bad)
    bits(f128((((0x2132782b33599 as u128) << 64) | (0x8604871926debfdb as u128))), 0x40700993c1599acc, 0xc302438c936f5fee, "u128 15", &bad)
    bits(f128(0 - ((((0x2132782b33599 as u128) << 64) | (0x8604871926debfdb as u128)) as i128)), 0xc0700993c1599acc, 0xc302438c936f5fee, "i128 15", &bad)
    same64(((f128){0x1ece615db9a6442e, 0xbfba0fcf8e752fdf}).f64, -0x87e7c73a97ef9p-120, "f64 15", &bad)
    same32(((f128){0x1ece615db9a6442e, 0xbfba0fcf8e752fdf}).f32, -0x87e7c7p-92, "f32 15", &bad)
    if ((f128){0x1ece615db9a6442e, 0xbfba0fcf8e752fdf}).i64 != 0 { println("I64 15"); bad += 1 }
    if ((f128){0x1ece615db9a6442e, 0xbfba0fcf8e752fdf}).u64 != (0x0 as u64) { println("U64 15"); bad += 1 }
    if ((f128){0x1ece615db9a6442e, 0xbfba0fcf8e752fdf}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 15"); bad += 1 }
    if ((f128){0x1ece615db9a6442e, 0xbfba0fcf8e752fdf}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 15"); bad += 1 }
    bits(f128(-0x1.4182d14a51a4dp+889), 0xc3784182d14a51a4, 0xd000000000000000, "f64 in 15", &bad)
    bits(f128((((0x0 as u128) << 64) | (0x8dc8130f97058 as u128))), 0x40321b90261f2e0b, 0x0, "u128 16", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0x8dc8130f97058 as u128)) as i128)), 0xc0321b90261f2e0b, 0x0, "i128 16", &bad)
    bits(f128(0x8dc8130f97058 as u64), 0x40321b90261f2e0b, 0x0, "u64 16", &bad)
    same64(((f128){0x816bee06f92e2339, 0xc3fb831d9b2bd6c0}).f64, -0x3063b3657ad81p971, "f64 16", &bad)
    same32(((f128){0x816bee06f92e2339, 0xc3fb831d9b2bd6c0}).f32, -f32.infinity, "f32 16", &bad)
    if ((f128){0x816bee06f92e2339, 0xc3fb831d9b2bd6c0}).i64 != i64.min { println("I64 16"); bad += 1 }
    if ((f128){0x816bee06f92e2339, 0xc3fb831d9b2bd6c0}).u64 != (0x0 as u64) { println("U64 16"); bad += 1 }
    if ((f128){0x816bee06f92e2339, 0xc3fb831d9b2bd6c0}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 16"); bad += 1 }
    if ((f128){0x816bee06f92e2339, 0xc3fb831d9b2bd6c0}).i128 != i128.min { println("I128 16"); bad += 1 }
    bits(f128(-0x1.9d5e9888564e8p+52), 0xc0339d5e9888564e, 0x8000000000000000, "f64 in 16", &bad)
    bits(f128((((0xf132bf2de040015c as u128) << 64) | (0xe064a11485f1115b as u128))), 0x407ee2657e5bc080, 0x2b9c0c942290be2, "u128 17", &bad)
    same64(((f128){0x50e40d54712ea6b3, 0xc402abd012926185}).f64, -f64.infinity, "f64 17", &bad)
    same32(((f128){0x50e40d54712ea6b3, 0xc402abd012926185}).f32, -f32.infinity, "f32 17", &bad)
    if ((f128){0x50e40d54712ea6b3, 0xc402abd012926185}).i64 != i64.min { println("I64 17"); bad += 1 }
    if ((f128){0x50e40d54712ea6b3, 0xc402abd012926185}).u64 != (0x0 as u64) { println("U64 17"); bad += 1 }
    if ((f128){0x50e40d54712ea6b3, 0xc402abd012926185}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 17"); bad += 1 }
    if ((f128){0x50e40d54712ea6b3, 0xc402abd012926185}).i128 != i128.min { println("I128 17"); bad += 1 }
    bits(f128(-0x0.0000000000397p-1022), 0xbbd6cb8000000000, 0x0, "f64 in 17", &bad)
    bits(f128((((0x0 as u128) << 64) | (0x2065d668 as u128))), 0x401c032eb3400000, 0x0, "u128 18", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0x2065d668 as u128)) as i128)), 0xc01c032eb3400000, 0x0, "i128 18", &bad)
    bits(f128(0x2065d668 as u64), 0x401c032eb3400000, 0x0, "u64 18", &bad)
    same64(((f128){0xd51b1815aaf719f3, 0x43fc29553945336b}).f64, 0x129553945336bdp969, "f64 18", &bad)
    same32(((f128){0xd51b1815aaf719f3, 0x43fc29553945336b}).f32, f32.infinity, "f32 18", &bad)
    if ((f128){0xd51b1815aaf719f3, 0x43fc29553945336b}).i64 != 9223372036854775807 { println("I64 18"); bad += 1 }
    if ((f128){0xd51b1815aaf719f3, 0x43fc29553945336b}).u64 != (0xffffffffffffffff as u64) { println("U64 18"); bad += 1 }
    if ((f128){0xd51b1815aaf719f3, 0x43fc29553945336b}).u128 != (((0xffffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) { println("U128 18"); bad += 1 }
    if ((f128){0xd51b1815aaf719f3, 0x43fc29553945336b}).i128 != ((((0x7fffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) as i128) { println("I128 18"); bad += 1 }
    bits(f128(0x0.00000000000c9p-1022), 0x3bd4920000000000, 0x0, "f64 in 18", &bad)
    bits(f128((((0x0 as u128) << 64) | (0xff as u128))), 0x4006fe0000000000, 0x0, "u128 19", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0xff as u128)) as i128)), 0xc006fe0000000000, 0x0, "i128 19", &bad)
    bits(f128(0xff as u64), 0x4006fe0000000000, 0x0, "u64 19", &bad)
    same64(((f128){0x83239ef54ba2e161, 0xbbe31075f5f554ed}).f64, -0x441d7dp-1074, "f64 19", &bad)
    same32(((f128){0x83239ef54ba2e161, 0xbbe31075f5f554ed}).f32, -0.0, "f32 19", &bad)
    if ((f128){0x83239ef54ba2e161, 0xbbe31075f5f554ed}).i64 != 0 { println("I64 19"); bad += 1 }
    if ((f128){0x83239ef54ba2e161, 0xbbe31075f5f554ed}).u64 != (0x0 as u64) { println("U64 19"); bad += 1 }
    if ((f128){0x83239ef54ba2e161, 0xbbe31075f5f554ed}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 19"); bad += 1 }
    if ((f128){0x83239ef54ba2e161, 0xbbe31075f5f554ed}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 19"); bad += 1 }
    bits(f128(-0x0.000000000006cp-1022), 0xbbd3b00000000000, 0x0, "f64 in 19", &bad)
    bits(f128((((0x0 as u128) << 64) | (0x73f47cfb0a227385 as u128))), 0x403dcfd1f3ec2889, 0xce14000000000000, "u128 20", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0x73f47cfb0a227385 as u128)) as i128)), 0xc03dcfd1f3ec2889, 0xce14000000000000, "i128 20", &bad)
    bits(f128(0x73f47cfb0a227385 as u64), 0x403dcfd1f3ec2889, 0xce14000000000000, "u64 20", &bad)
    same64(((f128){0x83c8cb28eb4ed2e3, 0x44057e9e9212824c}).f64, f64.infinity, "f64 20", &bad)
    same32(((f128){0x83c8cb28eb4ed2e3, 0x44057e9e9212824c}).f32, f32.infinity, "f32 20", &bad)
    if ((f128){0x83c8cb28eb4ed2e3, 0x44057e9e9212824c}).i64 != 9223372036854775807 { println("I64 20"); bad += 1 }
    if ((f128){0x83c8cb28eb4ed2e3, 0x44057e9e9212824c}).u64 != (0xffffffffffffffff as u64) { println("U64 20"); bad += 1 }
    if ((f128){0x83c8cb28eb4ed2e3, 0x44057e9e9212824c}).u128 != (((0xffffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) { println("U128 20"); bad += 1 }
    if ((f128){0x83c8cb28eb4ed2e3, 0x44057e9e9212824c}).i128 != ((((0x7fffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) as i128) { println("I128 20"); bad += 1 }
    bits(f128(0x1.86f203bfa3d4ep-808), 0x3cd786f203bfa3d4, 0xe000000000000000, "f64 in 20", &bad)
    bits(f128((((0x0 as u128) << 64) | (0x2278abaf037afc6 as u128))), 0x403813c55d781bd7, 0xe300000000000000, "u128 21", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0x2278abaf037afc6 as u128)) as i128)), 0xc03813c55d781bd7, 0xe300000000000000, "i128 21", &bad)
    bits(f128(0x2278abaf037afc6 as u64), 0x403813c55d781bd7, 0xe300000000000000, "u64 21", &bad)
    same64(((f128){0x1800000000000000, 0xbbfd000000000000}).f64, -0x1p-1026, "f64 21", &bad)
    same32(((f128){0x1800000000000000, 0xbbfd000000000000}).f32, -0.0, "f32 21", &bad)
    if ((f128){0x1800000000000000, 0xbbfd000000000000}).i64 != 0 { println("I64 21"); bad += 1 }
    if ((f128){0x1800000000000000, 0xbbfd000000000000}).u64 != (0x0 as u64) { println("U64 21"); bad += 1 }
    if ((f128){0x1800000000000000, 0xbbfd000000000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 21"); bad += 1 }
    if ((f128){0x1800000000000000, 0xbbfd000000000000}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 21"); bad += 1 }
    bits(f128(-0x1.d609679e2fa90p+421), 0xc1a4d609679e2fa9, 0x0, "f64 in 21", &bad)
    bits(f128((((0x7014f0290531 as u128) << 64) | (0x3d0a270bb5a432cf as u128))), 0x406dc053c0a414c4, 0xf4289c2ed690cb3c, "u128 22", &bad)
    bits(f128(0 - ((((0x7014f0290531 as u128) << 64) | (0x3d0a270bb5a432cf as u128)) as i128)), 0xc06dc053c0a414c4, 0xf4289c2ed690cb3c, "i128 22", &bad)
    same64(((f128){0x1800000000000000, 0x3f77000000000000}).f64, 0x8000000000001p-187, "f64 22", &bad)
    same32(((f128){0x1800000000000000, 0x3f77000000000000}).f32, 0x1p-136, "f32 22", &bad)
    if ((f128){0x1800000000000000, 0x3f77000000000000}).i64 != 0 { println("I64 22"); bad += 1 }
    if ((f128){0x1800000000000000, 0x3f77000000000000}).u64 != (0x0 as u64) { println("U64 22"); bad += 1 }
    if ((f128){0x1800000000000000, 0x3f77000000000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 22"); bad += 1 }
    if ((f128){0x1800000000000000, 0x3f77000000000000}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 22"); bad += 1 }
    bits(f128(0x1.0407398c5c8fcp-77), 0x3fb20407398c5c8f, 0xc000000000000000, "f64 in 22", &bad)
    bits(f128((((0x0 as u128) << 64) | (0x0 as u128))), 0x0, 0x0, "u128 23", &bad)
    bits(f128(0x0 as u64), 0x0, 0x0, "u64 23", &bad)
    same64(((f128){0xe3838b9ed5a9422a, 0xf86664a149f5}).f64, 0.0, "f64 23", &bad)
    same32(((f128){0xe3838b9ed5a9422a, 0xf86664a149f5}).f32, 0.0, "f32 23", &bad)
    if ((f128){0xe3838b9ed5a9422a, 0xf86664a149f5}).i64 != 0 { println("I64 23"); bad += 1 }
    if ((f128){0xe3838b9ed5a9422a, 0xf86664a149f5}).u64 != (0x0 as u64) { println("U64 23"); bad += 1 }
    if ((f128){0xe3838b9ed5a9422a, 0xf86664a149f5}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 23"); bad += 1 }
    if ((f128){0xe3838b9ed5a9422a, 0xf86664a149f5}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 23"); bad += 1 }
    bits(f128(0x1.0000000000000p-502), 0x3e09000000000000, 0x0, "f64 in 23", &bad)
    bits(f128((((0x0 as u128) << 64) | (0xffffffffffffffff as u128))), 0x403effffffffffff, 0xfffe000000000000, "u128 24", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0xffffffffffffffff as u128)) as i128)), 0xc03effffffffffff, 0xfffe000000000000, "i128 24", &bad)
    bits(f128(0xffffffffffffffff as u64), 0x403effffffffffff, 0xfffe000000000000, "u64 24", &bad)
    same64(((f128){0xd75d6769aa4c5c60, 0x4076dedb618177ff}).f64, 0x1dedb618177ffdp67, "f64 24", &bad)
    same32(((f128){0xd75d6769aa4c5c60, 0x4076dedb618177ff}).f32, 0xef6db1p96, "f32 24", &bad)
    if ((f128){0xd75d6769aa4c5c60, 0x4076dedb618177ff}).i64 != 9223372036854775807 { println("I64 24"); bad += 1 }
    if ((f128){0xd75d6769aa4c5c60, 0x4076dedb618177ff}).u64 != (0xffffffffffffffff as u64) { println("U64 24"); bad += 1 }
    if ((f128){0xd75d6769aa4c5c60, 0x4076dedb618177ff}).u128 != (((0xef6db0c0bbffeb as u128) << 64) | (0xaeb3b4d5262e3000 as u128)) { println("U128 24"); bad += 1 }
    if ((f128){0xd75d6769aa4c5c60, 0x4076dedb618177ff}).i128 != ((((0xef6db0c0bbffeb as u128) << 64) | (0xaeb3b4d5262e3000 as u128)) as i128) { println("I128 24"); bad += 1 }
    bits(f128(0x1.2c17962a7ad38p+51), 0x40322c17962a7ad3, 0x8000000000000000, "f64 in 24", &bad)
    bits(f128((((0x0 as u128) << 64) | (0x7fffffff as u128))), 0x401dfffffffc0000, 0x0, "u128 25", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0x7fffffff as u128)) as i128)), 0xc01dfffffffc0000, 0x0, "i128 25", &bad)
    bits(f128(0x7fffffff as u64), 0x401dfffffffc0000, 0x0, "u64 25", &bad)
    same64(((f128){0x1800000000000000, 0xae9d000000000000}).f64, -0.0, "f64 25", &bad)
    same32(((f128){0x1800000000000000, 0xae9d000000000000}).f32, -0.0, "f32 25", &bad)
    if ((f128){0x1800000000000000, 0xae9d000000000000}).i64 != 0 { println("I64 25"); bad += 1 }
    if ((f128){0x1800000000000000, 0xae9d000000000000}).u64 != (0x0 as u64) { println("U64 25"); bad += 1 }
    if ((f128){0x1800000000000000, 0xae9d000000000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 25"); bad += 1 }
    if ((f128){0x1800000000000000, 0xae9d000000000000}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 25"); bad += 1 }
    bits(f128(-0x1.579db0d924060p+49), 0xc030579db0d92406, 0x0, "f64 in 25", &bad)
    bits(f128((((0x0 as u128) << 64) | (0x1fffffffffffff as u128))), 0x4033ffffffffffff, 0xf000000000000000, "u128 26", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0x1fffffffffffff as u128)) as i128)), 0xc033ffffffffffff, 0xf000000000000000, "i128 26", &bad)
    bits(f128(0x1fffffffffffff as u64), 0x4033ffffffffffff, 0xf000000000000000, "u64 26", &bad)
    same64(((f128){0xa1320b9d4de2f8ad, 0x440115a03b996870}).f64, f64.infinity, "f64 26", &bad)
    same32(((f128){0xa1320b9d4de2f8ad, 0x440115a03b996870}).f32, f32.infinity, "f32 26", &bad)
    if ((f128){0xa1320b9d4de2f8ad, 0x440115a03b996870}).i64 != 9223372036854775807 { println("I64 26"); bad += 1 }
    if ((f128){0xa1320b9d4de2f8ad, 0x440115a03b996870}).u64 != (0xffffffffffffffff as u64) { println("U64 26"); bad += 1 }
    if ((f128){0xa1320b9d4de2f8ad, 0x440115a03b996870}).u128 != (((0xffffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) { println("U128 26"); bad += 1 }
    if ((f128){0xa1320b9d4de2f8ad, 0x440115a03b996870}).i128 != ((((0x7fffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) as i128) { println("I128 26"); bad += 1 }
    bits(f128(0x0.00000000002dep-1022), 0x3bd66f0000000000, 0x0, "f64 in 26", &bad)
    bits(f128((((0xffffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128))), 0x407f000000000000, 0x0, "u128 27", &bad)
    same64(((f128){0x0, 0x8000000001000000}).f64, -0.0, "f64 27", &bad)
    same32(((f128){0x0, 0x8000000001000000}).f32, -0.0, "f32 27", &bad)
    if ((f128){0x0, 0x8000000001000000}).i64 != 0 { println("I64 27"); bad += 1 }
    if ((f128){0x0, 0x8000000001000000}).u64 != (0x0 as u64) { println("U64 27"); bad += 1 }
    if ((f128){0x0, 0x8000000001000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 27"); bad += 1 }
    if ((f128){0x0, 0x8000000001000000}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 27"); bad += 1 }
    bits(f128(-0x1.ab7cf9187df42p+52), 0xc033ab7cf9187df4, 0x2000000000000000, "f64 in 27", &bad)
    bits(f128((((0x0 as u128) << 64) | (0xff as u128))), 0x4006fe0000000000, 0x0, "u128 28", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0xff as u128)) as i128)), 0xc006fe0000000000, 0x0, "i128 28", &bad)
    bits(f128(0xff as u64), 0x4006fe0000000000, 0x0, "u64 28", &bad)
    same64(((f128){0x880cb401a0506098, 0x2e2c3e9bae4001e3}).f64, 0.0, "f64 28", &bad)
    same32(((f128){0x880cb401a0506098, 0x2e2c3e9bae4001e3}).f32, 0.0, "f32 28", &bad)
    if ((f128){0x880cb401a0506098, 0x2e2c3e9bae4001e3}).i64 != 0 { println("I64 28"); bad += 1 }
    if ((f128){0x880cb401a0506098, 0x2e2c3e9bae4001e3}).u64 != (0x0 as u64) { println("U64 28"); bad += 1 }
    if ((f128){0x880cb401a0506098, 0x2e2c3e9bae4001e3}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 28"); bad += 1 }
    if ((f128){0x880cb401a0506098, 0x2e2c3e9bae4001e3}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 28"); bad += 1 }
    bits(f128(0x1.0773ca40c14d6p-769), 0x3cfe0773ca40c14d, 0x6000000000000000, "f64 in 28", &bad)
    bits(f128((((0xcf28f65e408fc146 as u128) << 64) | (0x794ec926bc9e28ea as u128))), 0x407e9e51ecbc811f, 0x828cf29d924d793c, "u128 29", &bad)
    same64(((f128){0x7e736d5f75d8d8a4, 0x800061efd874bc79}).f64, -0.0, "f64 29", &bad)
    same32(((f128){0x7e736d5f75d8d8a4, 0x800061efd874bc79}).f32, -0.0, "f32 29", &bad)
    if ((f128){0x7e736d5f75d8d8a4, 0x800061efd874bc79}).i64 != 0 { println("I64 29"); bad += 1 }
    if ((f128){0x7e736d5f75d8d8a4, 0x800061efd874bc79}).u64 != (0x0 as u64) { println("U64 29"); bad += 1 }
    if ((f128){0x7e736d5f75d8d8a4, 0x800061efd874bc79}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 29"); bad += 1 }
    if ((f128){0x7e736d5f75d8d8a4, 0x800061efd874bc79}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 29"); bad += 1 }
    bits(f128(-0x1.e8cd95c812698p-21), 0xbfeae8cd95c81269, 0x8000000000000000, "f64 in 29", &bad)
    bits(f128((((0xa6caf441023aed as u128) << 64) | (0x54ef125a25bda659 as u128))), 0x40764d95e8820475, 0xdaa9de24b44b7b4d, "u128 30", &bad)
    bits(f128(0 - ((((0xa6caf441023aed as u128) << 64) | (0x54ef125a25bda659 as u128)) as i128)), 0xc0764d95e8820475, 0xdaa9de24b44b7b4d, "i128 30", &bad)
    same64(((f128){0x1, 0x3be5000000000000}).f64, 0x1p-1050, "f64 30", &bad)
    same32(((f128){0x1, 0x3be5000000000000}).f32, 0.0, "f32 30", &bad)
    if ((f128){0x1, 0x3be5000000000000}).i64 != 0 { println("I64 30"); bad += 1 }
    if ((f128){0x1, 0x3be5000000000000}).u64 != (0x0 as u64) { println("U64 30"); bad += 1 }
    if ((f128){0x1, 0x3be5000000000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 30"); bad += 1 }
    if ((f128){0x1, 0x3be5000000000000}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 30"); bad += 1 }
    bits(f128(0x1.0000000000000p+829), 0x433c000000000000, 0x0, "f64 in 30", &bad)
    bits(f128((((0x1c98efe48ef63 as u128) << 64) | (0x1e563408c4653cde as u128))), 0x406fc98efe48ef63, 0x1e563408c4653cde, "u128 31", &bad)
    bits(f128(0 - ((((0x1c98efe48ef63 as u128) << 64) | (0x1e563408c4653cde as u128)) as i128)), 0xc06fc98efe48ef63, 0x1e563408c4653cde, "i128 31", &bad)
    same64(((f128){0x1800000000000000, 0xafe000000000000}).f64, 0.0, "f64 31", &bad)
    same32(((f128){0x1800000000000000, 0xafe000000000000}).f32, 0.0, "f32 31", &bad)
    if ((f128){0x1800000000000000, 0xafe000000000000}).i64 != 0 { println("I64 31"); bad += 1 }
    if ((f128){0x1800000000000000, 0xafe000000000000}).u64 != (0x0 as u64) { println("U64 31"); bad += 1 }
    if ((f128){0x1800000000000000, 0xafe000000000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 31"); bad += 1 }
    if ((f128){0x1800000000000000, 0xafe000000000000}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 31"); bad += 1 }
    bits(f128(0x0.000000000005dp-1022), 0x3bd3740000000000, 0x0, "f64 in 31", &bad)
    bits(f128((((0x0 as u128) << 64) | (0x9a762d5421f267e2 as u128))), 0x403e34ec5aa843e4, 0xcfc4000000000000, "u128 32", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0x9a762d5421f267e2 as u128)) as i128)), 0xc03e34ec5aa843e4, 0xcfc4000000000000, "i128 32", &bad)
    bits(f128(0x9a762d5421f267e2 as u64), 0x403e34ec5aa843e4, 0xcfc4000000000000, "u64 32", &bad)
    same64(((f128){0xf3308ce500eb4e11, 0x4402ae7c7ddfcbc9}).f64, f64.infinity, "f64 32", &bad)
    same32(((f128){0xf3308ce500eb4e11, 0x4402ae7c7ddfcbc9}).f32, f32.infinity, "f32 32", &bad)
    if ((f128){0xf3308ce500eb4e11, 0x4402ae7c7ddfcbc9}).i64 != 9223372036854775807 { println("I64 32"); bad += 1 }
    if ((f128){0xf3308ce500eb4e11, 0x4402ae7c7ddfcbc9}).u64 != (0xffffffffffffffff as u64) { println("U64 32"); bad += 1 }
    if ((f128){0xf3308ce500eb4e11, 0x4402ae7c7ddfcbc9}).u128 != (((0xffffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) { println("U128 32"); bad += 1 }
    if ((f128){0xf3308ce500eb4e11, 0x4402ae7c7ddfcbc9}).i128 != ((((0x7fffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) as i128) { println("I128 32"); bad += 1 }
    bits(f128(0x1.095295d284187p-520), 0x3df7095295d28418, 0x7000000000000000, "f64 in 32", &bad)
    bits(f128((((0x0 as u128) << 64) | (0xd3158ce400721f84 as u128))), 0x403ea62b19c800e4, 0x3f08000000000000, "u128 33", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0xd3158ce400721f84 as u128)) as i128)), 0xc03ea62b19c800e4, 0x3f08000000000000, "i128 33", &bad)
    bits(f128(0xd3158ce400721f84 as u64), 0x403ea62b19c800e4, 0x3f08000000000000, "u64 33", &bad)
    same64(((f128){0x63e1986964950dc2, 0x3bf4deb6ffb0dd9e}).f64, 0xef5b7fd86fp-1074, "f64 33", &bad)
    same32(((f128){0x63e1986964950dc2, 0x3bf4deb6ffb0dd9e}).f32, 0.0, "f32 33", &bad)
    if ((f128){0x63e1986964950dc2, 0x3bf4deb6ffb0dd9e}).i64 != 0 { println("I64 33"); bad += 1 }
    if ((f128){0x63e1986964950dc2, 0x3bf4deb6ffb0dd9e}).u64 != (0x0 as u64) { println("U64 33"); bad += 1 }
    if ((f128){0x63e1986964950dc2, 0x3bf4deb6ffb0dd9e}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 33"); bad += 1 }
    if ((f128){0x63e1986964950dc2, 0x3bf4deb6ffb0dd9e}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 33"); bad += 1 }
    bits(f128(0x0.000000000036bp-1022), 0x3bd6b58000000000, 0x0, "f64 in 33", &bad)
    bits(f128((((0x0 as u128) << 64) | (0x8d as u128))), 0x40061a0000000000, 0x0, "u128 34", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0x8d as u128)) as i128)), 0xc0061a0000000000, 0x0, "i128 34", &bad)
    bits(f128(0x8d as u64), 0x40061a0000000000, 0x0, "u64 34", &bad)
    same64(((f128){0xc8ff1c385f93d180, 0x3bd86d80f4c73f2b}).f64, 0x2dbp-1072, "f64 34", &bad)
    same32(((f128){0xc8ff1c385f93d180, 0x3bd86d80f4c73f2b}).f32, 0.0, "f32 34", &bad)
    if ((f128){0xc8ff1c385f93d180, 0x3bd86d80f4c73f2b}).i64 != 0 { println("I64 34"); bad += 1 }
    if ((f128){0xc8ff1c385f93d180, 0x3bd86d80f4c73f2b}).u64 != (0x0 as u64) { println("U64 34"); bad += 1 }
    if ((f128){0xc8ff1c385f93d180, 0x3bd86d80f4c73f2b}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 34"); bad += 1 }
    if ((f128){0xc8ff1c385f93d180, 0x3bd86d80f4c73f2b}).i128 != ((((0x0 as u128) << 64) | (0x0 as u128)) as i128) { println("I128 34"); bad += 1 }
    bits(f128(0x1.ba88e54f5416ap+361), 0x4168ba88e54f5416, 0xa000000000000000, "f64 in 34", &bad)
    bits(f128((((0x0 as u128) << 64) | (0x1 as u128))), 0x3fff000000000000, 0x0, "u128 35", &bad)
    bits(f128(0 - ((((0x0 as u128) << 64) | (0x1 as u128)) as i128)), 0xbfff000000000000, 0x0, "i128 35", &bad)
    bits(f128(0x1 as u64), 0x3fff000000000000, 0x0, "u64 35", &bad)
    same64(((f128){0x0, 0xe058000001000000}).f64, -f64.infinity, "f64 35", &bad)
    same32(((f128){0x0, 0xe058000001000000}).f32, -f32.infinity, "f32 35", &bad)
    if ((f128){0x0, 0xe058000001000000}).i64 != i64.min { println("I64 35"); bad += 1 }
    if ((f128){0x0, 0xe058000001000000}).u64 != (0x0 as u64) { println("U64 35"); bad += 1 }
    if ((f128){0x0, 0xe058000001000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 35"); bad += 1 }
    if ((f128){0x0, 0xe058000001000000}).i128 != i128.min { println("I128 35"); bad += 1 }
    bits(f128(-0x1.0000000000000p-9), 0xbff6000000000000, 0x0, "f64 in 35", &bad)
    bits(f128((((0x7fffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128))), 0x407e000000000000, 0x0, "u128 36", &bad)
    bits(f128(0 - ((((0x7fffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) as i128)), 0xc07e000000000000, 0x0, "i128 36", &bad)
    same64(((f128){0xe8009d9073f6e53d, 0x43feff185534a034}).f64, 0x1ff185534a034fp971, "f64 36", &bad)
    same32(((f128){0xe8009d9073f6e53d, 0x43feff185534a034}).f32, f32.infinity, "f32 36", &bad)
    if ((f128){0xe8009d9073f6e53d, 0x43feff185534a034}).i64 != 9223372036854775807 { println("I64 36"); bad += 1 }
    if ((f128){0xe8009d9073f6e53d, 0x43feff185534a034}).u64 != (0xffffffffffffffff as u64) { println("U64 36"); bad += 1 }
    if ((f128){0xe8009d9073f6e53d, 0x43feff185534a034}).u128 != (((0xffffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) { println("U128 36"); bad += 1 }
    if ((f128){0xe8009d9073f6e53d, 0x43feff185534a034}).i128 != ((((0x7fffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) as i128) { println("I128 36"); bad += 1 }
    bits(f128(0x0.000000000005dp-1022), 0x3bd3740000000000, 0x0, "f64 in 36", &bad)
    bits(f128((((0x379253d376642 as u128) << 64) | (0x51bcd77a1751f579 as u128))), 0x4070bc929e9bb321, 0x28de6bbd0ba8fabc, "u128 37", &bad)
    bits(f128(0 - ((((0x379253d376642 as u128) << 64) | (0x51bcd77a1751f579 as u128)) as i128)), 0xc070bc929e9bb321, 0x28de6bbd0ba8fabc, "i128 37", &bad)
    same64(((f128){0x0, 0xc401800000000000}).f64, -f64.infinity, "f64 37", &bad)
    same32(((f128){0x0, 0xc401800000000000}).f32, -f32.infinity, "f32 37", &bad)
    if ((f128){0x0, 0xc401800000000000}).i64 != i64.min { println("I64 37"); bad += 1 }
    if ((f128){0x0, 0xc401800000000000}).u64 != (0x0 as u64) { println("U64 37"); bad += 1 }
    if ((f128){0x0, 0xc401800000000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 37"); bad += 1 }
    if ((f128){0x0, 0xc401800000000000}).i128 != i128.min { println("I128 37"); bad += 1 }
    bits(f128(-0x1.1c2d2ff0cfabep+51), 0xc0321c2d2ff0cfab, 0xe000000000000000, "f64 in 37", &bad)
    bits(f128((((0x7fffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128))), 0x407e000000000000, 0x0, "u128 38", &bad)
    bits(f128(0 - ((((0x7fffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) as i128)), 0xc07e000000000000, 0x0, "i128 38", &bad)
    same64(((f128){0x0, 0xc401000000000000}).f64, -f64.infinity, "f64 38", &bad)
    same32(((f128){0x0, 0xc401000000000000}).f32, -f32.infinity, "f32 38", &bad)
    if ((f128){0x0, 0xc401000000000000}).i64 != i64.min { println("I64 38"); bad += 1 }
    if ((f128){0x0, 0xc401000000000000}).u64 != (0x0 as u64) { println("U64 38"); bad += 1 }
    if ((f128){0x0, 0xc401000000000000}).u128 != (((0x0 as u128) << 64) | (0x0 as u128)) { println("U128 38"); bad += 1 }
    if ((f128){0x0, 0xc401000000000000}).i128 != i128.min { println("I128 38"); bad += 1 }
    bits(f128(-0x1.002ca60dc3f46p+610), 0xc261002ca60dc3f4, 0x6000000000000000, "f64 in 38", &bad)
    bits(f128((((0xded9bf0b6 as u128) << 64) | (0xed448d4eee241c43 as u128))), 0x4062bdb37e16dda8, 0x91a9ddc483886000, "u128 39", &bad)
    bits(f128(0 - ((((0xded9bf0b6 as u128) << 64) | (0xed448d4eee241c43 as u128)) as i128)), 0xc062bdb37e16dda8, 0x91a9ddc483886000, "i128 39", &bad)
    same64(((f128){0x1be03df0ae9c78bd, 0x4081d34df1058667}).f64, 0xe9a6f882c3339p79, "f64 39", &bad)
    same32(((f128){0x1be03df0ae9c78bd, 0x4081d34df1058667}).f32, f32.infinity, "f32 39", &bad)
    if ((f128){0x1be03df0ae9c78bd, 0x4081d34df1058667}).i64 != 9223372036854775807 { println("I64 39"); bad += 1 }
    if ((f128){0x1be03df0ae9c78bd, 0x4081d34df1058667}).u64 != (0xffffffffffffffff as u64) { println("U64 39"); bad += 1 }
    if ((f128){0x1be03df0ae9c78bd, 0x4081d34df1058667}).u128 != (((0xffffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) { println("U128 39"); bad += 1 }
    if ((f128){0x1be03df0ae9c78bd, 0x4081d34df1058667}).i128 != ((((0x7fffffffffffffff as u128) << 64) | (0xffffffffffffffff as u128)) as i128) { println("I128 39"); bad += 1 }
    bits(f128(0x1.5f4b2b26b30b2p+557), 0x422c5f4b2b26b30b, 0x2000000000000000, "f64 in 39", &bad)
    println(bad, " bad of 372")
    return 0
}
