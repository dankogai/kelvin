// an anonymous function's own error and its binding's, '=' where ':='
// goes: the body's first in kc, as kelvinc reads the value before the
// binding, where kc said the binding's (#899)
let main():int32 {
    var q = {(a:int64):int64 in var b:int64 = "x"; return a }
    return 0
}
// error: 'b' is an i64, and this is text
