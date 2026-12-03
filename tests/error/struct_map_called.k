// .map of a struct that has no makeIterator() is a member it has not
// (#854); of a Sequence it is the Sequence's sentence
struct point { x: float64; y: float64 }
let main():int32 {
    let p:point = {1.0, 2.0}
    println(p.map { $0 * 2 })
    return 0
}
// error: point has no member 'map': its fields are x and y
