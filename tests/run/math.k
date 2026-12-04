// a program whose file is named math.k, as a module of the prelude:
// a program, built with math as any is, where kelvinc read it as the
// module and built it without (#886)
let twice(x:f64):f64 { return x * 2.0 }
let main():int32 {
    let d:f64 = 2.0
    println(d.sqrt())
    println(twice(sqrt(d)))
    println(cf64(1.0, 2.0))
    return 0
}
// out: 1.4142135623730951
// out: 2.8284271247461903
// out: (1.0+2.0.i)
