// a struct's name called as an element of a fixed array of the struct
// is refused at the name in kc too, as in kelvinc, where kc said the
// element is not one (#860 found, #861)
struct point { x: int64; y: int64 }
let main():int32 {
    let ps:[point] = [{1, 2}, point(3, 4)]
    println(ps[0].x)
    return 0
}
// error: 'point' is a struct, not a function: write a value of it in braces, '{...}'
