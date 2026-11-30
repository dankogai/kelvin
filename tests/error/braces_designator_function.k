// error: '.x' is self.x in a method, an attribute or a subscript, and a function has no self
// .x = 1 in braces where a function goes is its body's, and no
// designator (#808): kc said this is no function, where () goes
var n:int64 = 0
struct pt { x:int64, y:int64 }
let run(f:()) { f() }
let main():int32 {
    run({ .x = 1 })
    return 0
}
