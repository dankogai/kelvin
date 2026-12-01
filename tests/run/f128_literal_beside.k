// A literal beside an f128 in a function of many overloads is an f128
// (#824): pow(x, 0.5), where pow is many functions and one of them takes
// two f128s. Each function of the name that has as many parameters as
// the call has arguments, and an f128 wherever the call gives one, takes
// an f128 where the literal is, so the literal is read as one, exactly
#import <BigNum>
let twice(x:f128, y:f128):f128 { x * y * 2 }
let twice(x:f64, y:f64):f64 { x * y * 2.0 }
let twice(x:f128, n:i64, y:f128):f128 { x * n * y }
let G:f128 = 2
struct holder { v: f128 }
let two():f128 { f128(2) }
let main():i32 {
    let x = f128(2)
    println(pow(x, 0.5), " ", pow(x, 0.5) == sqrt(x), " ", pow(x, 2), " ", pow(x, -1), " ", pow(0.5, x), " ", pow(2, x))
    // the literal is the f128's tenth, not the f64's made one
    println(pow(x, 0.1) == x.pow(0.1), " ", pow(x, 0.1) == pow(x, f128(0.1)), " ", pow(x, 0.1) == pow(x, f128(0.1:f64)))
    println(pow(x, -0.5), " ", pow(-0.5, x), " ", pow(x, inf), " ", pow(x, 0x1p-1) == sqrt(x), " ", pow(f128(2), 1e-3) > 1)
    // the f128 beside it is of any kind: a global, a call's result, a member, an element, a pointer's, arithmetic
    var h = (holder){f128(2)}
    var xs = [f128(2), f128(3)]
    let at:f128^ := &xs[0]
    println(pow(G, 0.5) == sqrt(G), " ", pow(two(), 0.5) == sqrt(G), " ", pow(h.v, 0.5) == sqrt(G), " ", pow(xs[0], 0.5) == sqrt(G), " ", pow(at^, 0.5) == sqrt(G), " ", pow(G + 1, 2), " ", pow(-G, 3))
    // of either place, and of the other functions of two
    let one = f128(1)
    println(atan2(one, 1.0) * 4 == f128.pi, " ", atan2(1.0, one) * 4 == f128.pi, " ", atan2(1, one), " ", hypot(one, 0.1), " ", hypot(3, f128(4)))
    // a program's own overloads: beside an f128 the literal is one, beside none it is as it was
    println(twice(x, 0.1), " ", twice(0.1, x) == twice(x, 0.1), " ", twice(0.5, 0.1), " ", twice(x, 3, 0.1), " ", twice(x, 3, 0.1) == x * 3 * f128(0.1))
    // an f64's and a Gaussian integer's functions are as they were; an f64's last digit is its C library's, and not asked
    let r:f64 = pow(2.0, 0.5)
    let q:f64 = atan2(1.0, 1.0)
    println(pow(2.0, 3), " ", pow(ci64(1, 1), 2), " ", hypot(3.0, 4.0), " ", r > 1.41421356 && r < 1.41421357, " ", q > 0.78539816 && q < 0.78539817, " ", r.typename)
    return 0
}
// out: 1.41421356237309504880168872420969798 true 4.0 0.5 0.25 4.0
// out: true true false
// out: 0.707106781186547524400844362104848992 0.25 inf true true
// out: true true true true true 9.0 -8.0
// out: true true 0.785398163397448309615660845819875699 1.00498756211208902702192649127595753 5.0
// out: 0.400000000000000000000000000000000019 true 0.10000000000000001 0.600000000000000000000000000000000077 true
// out: 8.0 (0+2.i) 5.0 true true f64
