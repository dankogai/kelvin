// error: '$0' is a parameter of an anonymous function, and this is not in one; there, '{' starts an initializer list, so an anonymous function writes its parameters, as in '{ (a:i64):i64 in a + 1 }'
// $[{ $0 + 1 }] of no type written (#808): the $0 has no function to
// be of; kc said the elements have no type kc sees here
var n:int64 = 0
struct pt { x:int64, y:int64 }
let run(f:()) { f() }
let main():int32 {
    var a = $[{ $0 + 1 }]
    println(a.count)
    return 0
}
