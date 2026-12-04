// x.sign += 2 of an f64 is known when it runs: -1 + 2 is 1, and a sum
// that is neither -1 nor 1 ends the program there, in both compilers,
// where kc refused it before it was built (#887)
let main():int32 {
    var x:f64 = -2.5
    x.sign += 2
    println(x)
    x.sign += 2
    println(x)
    return 0
}
// out: 2.5
// exit: 1
// err: kelvin: '.sign' of an f64 is -1 or 1, and this set is neither
