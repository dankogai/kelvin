// a union's name called in a fixed array that infers its type is
// kelvinc's sentence in kc too, where kc said 'a' needs a type (#865,
// kept by the review #866)
union num { i:int64; d:float64 }
let main():int32 {
    let a = [num(1)]
    println(a[0].i)
    return 0
}
// error: 'num' is a union, not a function: write a value of it in braces, '{...}'
