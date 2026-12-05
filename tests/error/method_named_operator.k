// a method is named by a name: let V.%(...) is a let of V in both, where
// kc read it as a method and its C failed (#894)
struct V { x:float64 }
let V.%(a:V, b:V):V { return a }
let main():int32 {
    return 0
}
// error: expected ':', found '.'
