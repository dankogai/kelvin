// a struct's name called as an argument is refused at the name in both
// compilers, where each gave C's error (#859, #860)
struct point { x: int64; y: int64 }
let norm2(p:point):int64 { return p.x * p.x + p.y * p.y }
let main():int32 {
    println(norm2(point(3, 4)))
    return 0
}
// error: 'point' is a struct, not a function: write a value of it in braces, '{...}'
