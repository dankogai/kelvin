// sizeof(P) returned where a cstr goes: kelvinc's sentence in kc, as of
// return 3, where C's error came of kc's C (#899)
struct P { x:float64 }
let f():cstr { sizeof(P) }
let main():int32 {
    return 0
}
// error: 'f' returns a cstr, and this is a number
