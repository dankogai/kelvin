// error: for over xs: its declared length uses a call, a var or a name that a local hides
// the local in a block of its own: at the function's top block, a local
// named as its parameter is declared already (#895)
let sum(n:int64, xs:[int32](n)):int64 {
    var t:int64 = 0;
    if true {
        let n = 99;
        for x in xs {
            t += x;
        }
    }
    return t;
}
let main():int32 { return 0; }
