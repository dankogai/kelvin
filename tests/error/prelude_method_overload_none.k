// a prelude type's overloaded method that no overload fits: kelvinc's
// sentence in kc, and the type spelt RegExp, with no struct (#881)
let main():int32 {
    let r = $/a/
    println(r.test(1))
    return 0
}
// error: '.test' of RegExp takes no such arguments: it has 2 overloads, and these fit none
