// error: the elements have no one type kelvinc sees here: write Array<T>([...])
// $[{ 5 }] of no type written (#808): braces have no type of their
// own; kc said the elements have no type kc sees here
var n:int64 = 0
struct pt { x:int64, y:int64 }
let run(f:()) { f() }
let main():int32 {
    var a = $[{ 5 }]
    println(a.count)
    return 0
}
