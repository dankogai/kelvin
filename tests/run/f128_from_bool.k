// a bool of any shape where an f128 goes is f128(b), 1.0 or 0.0 (#846), as a bool variable's (#844): true and
// false, a comparison, !, && and ||, in a declaration, an assignment, an argument, an element, an Optional and
// x as f128, x:f128, in both compilers
let twice(v:f128):f128 { return v * 2 }

let main():i32 {
    let a:f128 = true
    var b:f128 = 2
    b = false
    let c:f128 = 1 < 2
    let d:f128 = 3 == 4
    println(a, " ", b, " ", c, " ", d)
    println(twice(true), " ", twice(1 == 1), " ", twice(!true), " ", twice(1 < 2 && 2 < 3), " ", twice(1 > 2 || false))
    let xs:[f128] = [true, 1 == 1, false, 2.5]
    println(xs)
    let o:f128? = 2 >= 3
    println(o!)
    println(true as f128, " ", (1 < 2):f128, " ", false:f128)
    let k = 7
    let e:f128 = k % 2 == 1
    println(e + 0.5)
    return 0
}
// out: 1.0 0.0 1.0 0.0
// out: 2.0 2.0 0.0 2.0 0.0
// out: [1.0, 1.0, 0.0, 2.5]
// out: 0.0
// out: 1.0 1.0 0.0
// out: 1.5
