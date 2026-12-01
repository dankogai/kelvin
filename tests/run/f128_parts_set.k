// f128's sign, exponent and significand are set (#825), as an f64's are
// (#597, #598): x.sign = s sets the sign's bit, with -1 or 1; x.exponent
// = e and x.significand = s set x to the number of its sign and the
// other of the two, f128(sign, exponent, significand)'s. They are var
// attributes of the prelude's module, which kc reads in its header
let main():i32 {
    var x:f128 = 1.5
    x.sign = -1
    var y:f128 = 6
    y.exponent += 1                                      // doubles it
    var w:f128 = 6
    w.significand = 5                                    // 6 is 3 * 2^1: 5 * 2^1
    var v:f128 = -6
    v.significand = -5                                   // a negative one's sign is taken with the sign's
    println(x, " ", y, " ", w, " ", v, " ", x.sign, " ", y.exponent, " ", w.significand)
    // the sign of a zero and of another number; flipped
    var z:f128 = -0.0
    z.sign *= -1
    var c:f128 = 2
    c.sign = x.sign                                      // C's copysign
    var f:f128 = 3
    f.sign = -f.sign
    println(z, " ", c, " ", f, " ", z.sign, " ", f.sign)
    // all three, each kept by the others' setting
    var t:f128 = 0.1
    let was = t
    t.sign = -1
    t.exponent -= 3
    t.significand = was.significand
    println(t == -was / 8, " ", t.exponent == was.exponent - 3, " ", t.sign, " ", t.significand == was.significand)
    // past the greatest an infinity, below the least a zero; an infinity's and a NaN's are 1 and 0 of 2^0
    var big = f128.max
    big.exponent += 1
    var tiny = f128.leastNonzeroMagnitude
    tiny.exponent -= 1
    var k:f128 = 3
    k.exponent = -16495
    println(big, " ", tiny, " ", k == f128.leastNonzeroMagnitude * 2)
    var i = f128.infinity
    i.exponent = 3
    var n = f128.nan
    n.significand = 3
    var o:f128 = -5
    o.significand = 0
    println(i, " ", n, " ", o, " ", o.sign)
    // of an element and of a member
    struct box { v: f128 }
    var xs = [f128(1), f128(2)]
    xs[1].sign = -1
    xs[0].exponent = 4
    var q = (box){f128(3)}
    q.v.significand = 7
    println(xs, " ", q.v)
    return 0
}
// out: -1.5 12.0 10.0 10.0 -1 2 5
// out: 0.0 -2.0 -3.0 1 -1
// out: true true -1 true
// out: inf 0.0 true
// out: 8.0 3.0 -0.0 -1
// out: [16.0, -2.0] 7.0
