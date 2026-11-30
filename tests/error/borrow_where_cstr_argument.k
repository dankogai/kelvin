// a String's borrow is no cstr (#799), as kelvinc says it: kc built
// this, the String's struct read as text
let tx(c:cstr):int64 { return 1 }

let main():int32 {
    var s:String = "a"
    println(tx(&s))
    return 0
}
// error: 'c' of 'tx' is a cstr, and this is String^
