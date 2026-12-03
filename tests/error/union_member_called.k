// a union's member it has not, called, names its fields in both
// compilers, as a struct's does (#854, #855)
union num { i: int64; d: float64 }
let main():int32 {
    let u:num = {.i = 1}
    println(u.half())
    return 0
}
// error: num has no member 'half': its fields are i and d
