// a struct's name called, as a function of its members, is refused in
// Kelvin's words in both compilers, where it was C's error (#859)
struct point { x: int64; y: int64 }
let main():int32 {
    let p = point(3, 4)
    println(p.x)
    return 0
}
// error: 'point' is a struct, not a function: write a value of it in braces, '{...}'
