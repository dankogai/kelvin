// typealias A = T (#149): from there on A is T wherever a name is read,
// as a type, before a dot, as a converter, as an extend's; the aliases
// of math.k, complexFloat64 for cf64 (#150); and the full names of the number
// types, int64 for i64, uint8 for u8, float32 for f32 (#151)
#import <math>
struct point { x: int64; y: int64 }
typealias pt = point
typealias real = float64
typealias count = int32
extend pt {
    static let of(x:int64, y:int64):Self { return {x, y} }
    let sum():int64 { .x + .y }
}
let twice(x:real):real { x * 2.0 }
let main():int32 {
    let p:pt = pt.of(3, 4)
    let q = (pt){1, 2}
    var n:count = 7
    println(p.sum(), " ", q, " ", p.typename, " ", twice(real(1.5)), " ", real.pi == float64.pi, " ", n.typename)
    let z:complexFloat64 = complexFloat64(1.0, 2.0)
    println(z.typename, " ", z.conj(), " ", abs(complexFloat32(3.0:float32, 4.0:float32)), " ", (1.0.i).typename)
    let a:int64 = 5
    let b:uint8 = 200
    let c:float32 = 1.5
    println(a.typename, " ", b.typename, " ", c.typename, " ", int32(2.9), " ", float64(3), " ", sizeof(uint16), " ", float64.e)
    return 0
}
// out: 7 {x: 1, y: 2} point 3.0 true i32
// out: cf64 (1.0-2.0.i) 5.0 cf64
// out: i64 u8 f32 2 3.0 2 2.7182818284590451
