// Task called as a converter: a type's word is no value, as kelvinc
// says it, in kc too, where kc said 't' needs a type (#880)
let main():int32 {
    let t = Task(1)
    return 0
}
// error: expected an expression, found 'Task'
