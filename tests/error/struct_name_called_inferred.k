// a type's name called in a fixed array that infers its type is
// kelvinc's sentence in kc too, where kc said 'a' needs a type (#865)
struct point { x:int32; y:int32 }
let main():int32 {
    let a = [point(1, 2)]
    println(a[0].x)
    return 0
}
// error: 'point' is a struct, not a function: write a value of it in braces, '{...}'
