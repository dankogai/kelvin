// a struct's name called in a row of a fixed array of rows is refused
// at the name in kc too, as in kelvinc, where kc said the element is
// not one (#863)
struct point { x: int64; y: int64 }
let main():int32 {
    let m:[[point](1)](2) = [[{1, 2}], [point(3, 4)]]
    println(m[1][0].x)
    return 0
}
// error: 'point' is a struct, not a function: write a value of it in braces, '{...}'
