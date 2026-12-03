// a union's name called is refused as a struct's is, in both
// compilers, where it was C's error (#859)
union num { i: int64; d: float64 }
let main():int32 {
    let u:num = num(1)
    println(u.i)
    return 0
}
// error: 'num' is a union, not a function: write a value of it in braces, '{...}'
