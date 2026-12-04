// a member that is a keyword read of a type's name, P.cstr: #887's
// sentence of P.size in both, where C's error came (#888)
struct P { x:f64 }
let main():int32 {
    println(P.cstr)
    return 0
}
// error: 'P' is a type: '.cstr' is read of a value of it, as 'p.cstr'
