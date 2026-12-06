// for var i = 0; ... with no parentheses, for let i too: kelvinc's
// expected '(' at the var in kc, where kc said expected 'in' at the next
// token (#902)
let main():int32 {
    for var i = 0; i < 2; i += 1 { }
    return 0
}
// error: expected '(', found 'var'
