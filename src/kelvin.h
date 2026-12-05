/* kelvin.h - shared declarations for kelvinc

   Kelvin is C with a different surface syntax. kelvinc parses Kelvin and
   prints the equivalent C; the C compiler does all type checking, so the
   semantics and the ABI are C's by construction. */
#ifndef KELVIN_H
#define KELVIN_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

/* ---------- util.c ---------- */

typedef struct {
    const char *file;
    int line, col;
} Pos;

typedef struct {
    void **data;
    int len, cap;
} List;

typedef struct {
    char *buf;
    size_t len, cap;
} Buf;

void *xmalloc(size_t n);
void *xcalloc(size_t n, size_t sz);
void *xrealloc(void *p, size_t n);
char *xstrdup(const char *s);
char *xstrndup(const char *s, size_t n);
char *strfmt(const char *fmt, ...);
void list_push(List *l, void *x);
void buf_puts(Buf *b, const char *s);
void buf_putn(Buf *b, const char *s, size_t n);
void buf_printf(Buf *b, const char *fmt, ...);

void set_source(const char *file, const char *src); /* each file's text, for messages */
const char *source_text_of(const char *file);       /* that text, or NULL */
_Noreturn void fatal(const char *fmt, ...);
bool prelude_file(const char *path); /* (#600) */
extern List kv_implied; /* (#849): the prelude's modules main.c read as implied, RegExp, BigInt, f128, not written */
int reading_rank(const char *path); /* (#849): where a file stands in kc's reading of a program's files */
bool f128_literal(const char *text, bool neg, uint64_t *hi, uint64_t *lo); /* f128lit.c (#813) */
char *kv_shown(const char *s); /* (#600): a text with such names as the program writes them */
extern List kv_own_names; /* (#600): the prelude's types' names that a type of the program's own has, for a message */
/* the name, in the tokens and in C, of a type of the program's own that has
   the name of one of the prelude's (#600): _kv_own_BigInt */
#define KV_OWN "_kv_own_"
/* the prelude's own name of a function, as a callee's text: Kelvin.log */
#define KV_NS "Kelvin."
_Noreturn void error_at(Pos p, const char *fmt, ...);

/* ---------- lexer.c ---------- */

typedef enum {
    TK_EOF,
    TK_IDENT,
    TK_KEYWORD,
    TK_NUMBER,  /* spelled exactly as in C, passed through verbatim */
    TK_CHAR,    /* verbatim, including quotes */
    TK_STRING,  /* verbatim, including quotes; also a template with no ${} */
    /* a template literal with ${...} (#39): its text before the first ${,
       between } and the next ${, and after the last }, each as a C string
       literal; the expressions' tokens come in between */
    TK_TPL_HEAD,
    TK_TPL_MIDDLE,
    TK_TPL_TAIL,
    TK_PUNCT,
    TK_IMPORT,  /* #import <x.h> as C; text is the header name, e.g. "<x.h>" */
    TK_IMPORT_K, /* #import <x.k> (#40): a Kelvin file, whose tokens main.c
                    puts after it before parsing */
    TK_FILE_END, /* the end of an imported Kelvin file (#40); text is its path */
    TK_INLINE_C, /* #inline C { ... } (#197); text is the C between the braces, its '{' on the line of pos */
} TokKind;

typedef struct {
    TokKind kind;
    Pos pos;
    char *text;
    int end_line;  /* the line the token ends on, after a multi-line template (#39) */
    bool tpl;      /* a template literal without ${...}, lexed as a TK_STRING */
    bool imported; /* from a Kelvin file that #import brought in (#40) */
    bool regexp;   /* the RegExp of a $/.../ literal (#157), which needs #import <RegExp> */
    bool bigint;   /* the BigInt of a 123n literal (#508) */
    bool implied;  /* an #import the prelude adds (#520), which a module's header does not write */
    bool ahead;    /* of a prototype kelvinc writes before a use (#505): an attribute's has no body (#544) */
} Token;

Token *lex(const char *file, const char *src, int *ntoks);

/* ---------- AST ---------- */

/* Types are written postfix: `char const^[4]` is an array of four pointers
   to const char. A function type `(i64, i64):bool` is C's pointer to a
   function (#31). `v.type` is v's type (#34), a T_TYPEOF where kelvinc
   cannot see it. */
typedef enum { T_BASE, T_PTR, T_ARRAY, T_FUNC, T_TYPEOF } TypeKind;

typedef struct Expr Expr;
typedef struct Type Type;
typedef struct Decl Decl;

struct Type {
    TypeKind kind;
    Pos pos;
    char *name;       /* T_BASE: "int", "unsigned long", "struct Point";
                         T_TYPEOF: the value as written, for messages */
    bool is_const, is_volatile;
    bool is_atomic;    /* atomic T (#642): C's _Atomic, of a number, a bool or a pointer */
    bool is_restrict; /* T_PTR: u8^ restrict (#393), C's restrict, the pointer's own */
    bool decayed;     /* T_PTR: an array parameter's, as C adjusts it, whose .size is the pointer's (#893) */
    bool cstr;        /* T_PTR: a cstr, immutable text (#52): const u8 behind it */
    char *cname;      /* T_BASE Array<T> (#57): its C name, _kv_array_<T>; elem is T;
                         Dictionary<K, V> (#65): _kv_dict_<K>_<V>; key is K, elem is V;
                         Task<T> (#312): kv_task; elem is T, NULL for a Task without a value */
    Type *key;        /* T_BASE Dictionary<K, V> (#65): K */
    bool eq;          /* T_BASE Dictionary<K, V> (#235), Array<T> (#247): its values compare, so it has == */
    Type *elem;       /* T_PTR, T_ARRAY; T_FUNC: the result (NULL: none);
                         T_TYPEOF: the type kelvinc sees, if any */
    Expr *size;       /* T_ARRAY; NULL for [] */
    List params;      /* T_FUNC: Type * per parameter */
    bool variadic;    /* T_FUNC: ends with ... */
    bool size_local;  /* T_ARRAY: the length names a local or a parameter;
                         T_TYPEOF: so does the value */
    Expr *of;         /* T_TYPEOF: the value whose type it is */
    bool unqual;      /* T_TYPEOF: without its qualifiers, as a value has */
};

typedef enum {
    E_LITERAL,   /* number or character constant, verbatim */
    E_STRING,    /* one or more adjacent string literals */
    E_TEMPLATE,  /* `a${x}b` (#39): items are E_STRING parts and values in turn */
    E_IDENT,
    E_PREFIX,    /* op x: ++ -- & - + ! ~ */
    E_POSTFIX,   /* x op: ++ -- */
    E_DEREF,     /* x^ */
    E_BINARY,    /* includes assignment and comma */
    E_TERNARY,
    E_CALL,
    E_INDEX,
    E_FIELD,     /* x.name */
    E_CAST,      /* (type)x */
    E_COMPOUND,  /* (type){...} */
    E_SIZEOF_TYPE,
    E_SIZEOF_EXPR,
    E_INIT,      /* { ... } initializer list */
    E_METHOD,    /* a.text(items): a method call */
    E_PROPERTY,  /* a.text: size, dec, hex, oct, bin */
    E_FUNC,      /* an anonymous function (#32): text is the C function
                    it becomes, type its function type */
    E_TEMP,      /* (#187) an owner an expression gives, a held as the hidden
                    local text, of type, while b is worked out, then freed;
                    op "copy": b, an owner in it, copied out first, from its type */
} ExprKind;

struct Expr {
    bool attr;         /* E_METHOD: v.x, a computed attribute read without parentheses (#131) */
    ExprKind kind;
    Pos pos;
    bool paren;       /* written inside parentheses */
    bool dollar;      /* a $[...] or ${...} of no written type, or a text literal its $ made a String (#616) */
    bool first_use;   /* E_IDENT: names a global given its value at its first use (#493), read by its accessor */
    bool global;      /* E_IDENT: names a global, no local or parameter in sight (#493) */
    bool is_bool;     /* kelvinc saw that it is a bool (#23) */
    const char *op;
    Expr *a, *b, *c;  /* operands; E_TERNARY a ? b : c */
    char *text;       /* E_LITERAL, E_IDENT, E_FIELD member name */
    List items;       /* E_STRING pieces, E_CALL args, E_INIT values */
    List designators; /* E_INIT: char * per item (NULL if none) */
    bool bracket;     /* E_INIT: written [...], an array's (#48) */
    Type *type;       /* E_CAST, E_COMPOUND, E_SIZEOF_TYPE, E_FUNC */
    /* E_CALL of an overloaded name (#41) or an operator (#42), E_IDENT of
       an overloaded function as a value: the function chosen, or the ones
       C's _Generic chooses from (with C's own function of that name as
       the default) */
    Decl *target;
    List cands;       /* Decl * */
    bool ns_alias;    /* E_CALL, E_IDENT: Kelvin.f where a variable has the name f (#600), the function through its alias in C */
    Decl *method;     /* E_METHOD: the method called, the overload its arguments chose (#158) */
    Type *fn_type;    /* E_CALL through a function value (#158): its type, whose owner parameters take */
    bool *unseen;     /* with cands: per argument, whether only C sees its type */
    /* a template's value (#39): the type by which kelvinc reckons the
       length of its text, NULL where it cannot see one */
    Type *shown;
    Type *recv_type;  /* E_PROPERTY keys/values of a Dictionary (#66): its type;
                         E_CAST try (#76): the function's result type;
                         E_METHOD b.string() (#405): its Result<String, i64> */
    Type *from;       /* E_CAST try (#76): the operand's type, a Result or an Optional */
    Expr *d;          /* E_CALL IO.exec (#92): the environment, a list (E_INIT) or an Array in a variable */
    Expr *fresh;      /* E_CALL IO.exec (#93): a bool, true for an environment of the entries alone */
};

typedef struct {
    char *name;
    Pos pos;
    Type *type;
    Expr *init;
    bool is_let;      /* a let (#27): C's const */
    bool lent;        /* a parameter of an anonymous function lent an owner its caller keeps (#242, #244),
                         an operator's (#501), or one written `b:lent T` (#510) */
    bool lent_written; /* a parameter written `b:lent T` (#510) */
    bool ref;         /* $0 of an Iterator's function (#325): the state itself, by its address, which it changes */
    bool number;      /* a function's parameter that takes a number, to
                         which _Generic converts others (#41) */
    struct Expr *align; /* alignas(N) before its declaration (#396), C's _Alignas(N); */
    Type *align_type;   /* or alignas(T) */
    char *cname;      /* an enumerator of an enum defined inside a function (#391): its name
                         in C, _kv_main_red, the program's of the top level; name the block's */
    bool thread_local; /* thread_local var x (#641): each thread its own, C's _Thread_local */
    bool first_use;   /* a global given its value at its first use, once (#493): one that owns, or of a
                         value that is not C's constant, read in C by its accessor, _kv_get_x() */
} Var;   /* also a parameter, struct member or enumerator */

typedef enum {
    S_BLOCK,
    S_VAR,
    S_EXPR,
    S_EMPTY,
    S_IF,
    S_WHILE,
    S_DO,
    S_FOR,
    S_FOR_IN,    /* for i in a..<b { } and for i in a...b { } (#28); of a Range value (#373) */
    S_FOR_EACH,  /* for x in s { }: each element of a sequence (#30) */
    S_SWITCH,
    S_CASE,
    S_DEFAULT,
    S_BREAK,
    S_CONTINUE,
    S_FALLTHROUGH, /* fallthrough: on into the next case's body (#386) */
    S_RETURN,
    S_GOTO,
    S_LABEL,
    S_INLINE_C,  /* #inline C { ... } in a function (#198): name is the C */
    S_ASSERT,    /* static_assert(cond, "message") (#394): expr the condition, name the message, a C literal */
} StmtKind;

/* what `for x in s` walks (#30) */
enum {
    EACH_POINTER,  /* s^, s.next^, ... up to 0 or nowhere; a nowhere s is empty */
    EACH_LIST,     /* node pointers along next, up to nowhere */
    EACH_ARRAY,    /* the elements, stopping early at 0 or nowhere */
    EACH_RECORDS,  /* the elements of an array of structs, all of them */
    EACH_UNSEEN,   /* a pointer whose type kelvinc cannot see, as EACH_POINTER */
    EACH_BYTES,    /* the count bytes of a Bytes (#54), NULs included */
    EACH_STRING,   /* the codepoints of a String (#55), as u32 */
    EACH_DICT,     /* the entries of a Dictionary (#65), in order: key, or key and value */
    EACH_IO_READ,  /* f.read(n) (#82): the next n bytes at most, a Bytes the loop owns */
    EACH_IO_LINES, /* f.lines (#82): each line without its newline, a String the loop owns */
    EACH_ITER,     /* an iterator (#318): its var next():T?, each some, up to none */
};

typedef struct Stmt Stmt;
struct Stmt {
    StmtKind kind;
    Pos pos;
    List stmts;        /* S_BLOCK */
    const char *storage;  /* S_VAR: NULL, "static", "extern" */
    List vars;         /* S_VAR: Var * */
    Expr *expr;        /* condition, value, case label */
    Stmt *init;        /* S_FOR */
    Expr *step;        /* S_FOR; S_FOR_IN: the upper bound, NULL for lo... (#373);
                          S_FOR_EACH: a let array parameter's declared length */
    Type *type;        /* S_FOR_IN, S_FOR_EACH: the loop variable's (NULL: unseen) */
    Type *elem;        /* S_FOR_EACH: what s holds (NULL: unseen); for a
                          list, the node's pointer */
    bool closed;       /* S_FOR_IN: a...b, not a..<b */
    bool codepoints;   /* S_FOR_EACH: for c in s.codepoints, a String walked by codepoint (#521) */
    bool c_guard;      /* S_EXPR: name(x) of a name kelvinc does not see, written if (1) name(x) in C (#402) */
    bool from_argv;    /* S_FOR_EACH: s is main's argv, which C types char ** */
    int each;          /* S_FOR_EACH: EACH_* above; S_FOR_IN: 1 where expr is a Range value (#373) */
    Decl *next;        /* S_FOR_EACH: an iterator's var next():T? (#318) */
    Stmt *body, *els;  /* loop body / if-then, else */
    char *name;        /* S_GOTO, S_LABEL, S_FOR_IN; S_INLINE_C: the C (#198) */
    char *name2;       /* S_FOR_EACH: the value's name in for k, v in d (#65);
                          S_CASE: the name case n(x): binds to the value (#119) */
};

typedef enum { D_IMPORT, D_FN, D_VAR, D_STRUCT, D_UNION, D_ENUM, D_INLINE_C,
               D_ASSERT /* static_assert(cond, "message") at the top level (#394): cond, name the message */
} DeclKind;

struct Decl {
    DeclKind kind;
    Pos pos;
    const char *storage;  /* NULL, "static", "extern" */
    char *name;           /* D_IMPORT: the header name, e.g. "<stdio.h>"; D_INLINE_C: the C (#197) */
    List params;          /* D_FN: Var * */
    bool variadic;
    Type *ret;            /* D_FN: NULL means void */
    Stmt *body;           /* D_FN: NULL for a prototype */
    List members;         /* D_STRUCT/D_UNION/D_ENUM: Var *; D_VAR: Var * */
    bool has_body;        /* D_STRUCT/D_UNION/D_ENUM: false for `struct P;` */
    /* D_FN that is a method, e.g. point.area(): f64 */
    Type *recv;           /* the receiver's type: struct point, f64, ... */
    char *recv_name;      /* as written before the dot: point, f64 */
    bool anon;            /* D_FN: an anonymous function (#32) */
    bool task;            /* D_FN: async f(x) (#312), the call a thread of its own makes: params the
                             types its arguments are kept as, ret f's; no body for its prototype, its
                             environment, and a body for its thread's function */
    Expr *task_call;      /* D_FN task: that call, f(x) */
    struct Decl *nested_in; /* D_FN: the function it is defined inside (#180): a top-level function
                               in C, _kv_outer_name, named in the block that defines it alone */
    int bind_index;       /* D_FN: where its name is bound in the parser's scope, which finds a nested one */
    bool imported;        /* from a Kelvin file that #import brought in (#40) */
    const char *op;       /* D_FN: the operator it defines, as "+" (#42) */
    char *cname;          /* D_FN: its name in C, by its parameter types when
                             overloaded or imported (#41), as sin__complexFloat64 */
    bool attribute;       /* D_FN: let T.x:R { }, a computed attribute read as v.x, its getter (#131) */
    bool setter;          /* D_FN: the set(v) { } of var T.x:R { get set }, self the caller's var (#132) */
    bool var_method;      /* D_FN: var T.m(...) { }, a method whose self is the caller's var (#318) */
    bool noreturn;        /* D_FN: of no result, and no path of its body returns (#625): C's noreturn */
    /* a lazy Sequence (#323): D_STRUCT lazy, one kelvinc makes for s.lazy.map(f) or .filter(f); its
       makeIterator, lazy_maker the base's, and its iterator's next, lazy_op "map" or "filter" of
       lazy_fn over lazy_next, the base iterator's, written by kelvinc */
    bool lazy;
    Decl *lazy_maker, *lazy_next;
    const char *lazy_op;
    Expr *lazy_fn;
    bool lazy_lent;       /* lazy_fn is lent each value, an anonymous one (#244) */
    /* an Iterator's (#325): iter_infer, an anonymous function whose result, a T?, its first
       `return v` gives; iter_fn, the adapter kelvinc writes of the function over a state of
       type iter_state, its ret the T?; iter_builtin, the stand-in next of kv_iter_next */
    bool iter_infer, iter_builtin;
    Expr *iter_fn;
    Type *iter_state;
    bool subscript;       /* D_FN: let T[](i):R { }, a function of the type T.[] whose first parameter is
                             _kv_selfp, a pointer self names; T.[]= its setter (#136) */
    bool static_attr;     /* D_FN type_fn: static let T.x:R { }, a computed attribute of the type (#595), no
                             parameters, read as T.x: each read calls it */
    bool type_fn;         /* D_FN: static let T.name(...), a function of the type, no self,
                             called as T.name(...) (#111); name is "T.name" */
    bool ns_alias;        /* D_FN: called as Kelvin.f where a variable has its name (#600): static __typeof__(f) *const _kv_ns_f = f, which C's variable does not hide */
    bool prelude;         /* declared in a file of the prelude (#600): Kelvin.name names it, and a program's own of its name and types hides it bare */
    bool kelvin_proto;    /* D_FN: a prototype in a module's header, M.kh (#146): the library's
                             function, named by its types as its definition is, not C's */
    bool text_method;     /* D_FN: T.cstr(), the text of a struct or union, one
                             template, written into the caller's buffer (#53) */
    bool string_text;     /* D_FN: let T.string:String { ... }, a type's own text as a String,
                             of any length, which print shows whole (#506) */
    char *spelling;       /* D_STRUCT with no tag (#59): its Kelvin spelling,
                             {x: f64, y: f64}; name is _kv_anonN */
    struct Expr *cond;    /* D_ASSERT: the condition (#394) */
    struct Decl *outer;   /* D_STRUCT/D_UNION/D_ENUM defined inside a struct or union (#389): that
                             one; name is outer's, __, its own, as point__kind, and kelvin_name
                             the path Kelvin writes, point.kind */
    char *kelvin_name;
    bool tagged;          /* D_STRUCT: an enum with values (#61), a tagged union:
                             members are its cases, type NULL for one with no value */
    char *no_eq;          /* D_STRUCT tagged (#79): NULL when every case's value compares
                             with ==, so that _kv_<name>_eq is written; else the first
                             case whose value does not */
};

typedef struct {
    Type *dict, *arr; /* d.keys or d.values (#66): the Dictionary, and the Array it gives */
    bool keys;
    int decl;         /* the index of the top-level decl that first uses it */
} DictView;

typedef struct {
    List decls;
    List arrays;       /* Type *: each Array<T> (#57), in order of first use */
    List views;        /* DictView *: d.keys and d.values used (#66), the Arrays they give */
    List array_decls;  /* intptr_t: the index of the top-level decl that first uses it */
    List modules; /* char *: the modules imported, IO, OS, JSON (#143) */
    List ranges;  /* Type *: each Range<T> (#373), whose struct is written before the declarations */
} Program;

extern bool lib_mode;            /* kelvinc --lib (#146): the file becomes libkM, with no main */
extern bool uses_sys;            /* SYS read (#302): main gives kv_sys_init its arguments */
extern bool runtime_mode;
extern bool prelude_mode; /* --prelude (#504) */        /* kelvinc --runtime (#289): a file of the runtime, its kv_ names its own */
char *gen_header(Program *prog); /* its M.kh: the declarations, the bodies dropped (#146) */

/* ---------- parser.c / codegen.c ---------- */

Program *parse(Token *toks, int ntoks);
char *gen_program(Program *prog, bool line_directives);

/* the codepoints past ASCII a name may begin with, and go on with (#385):
   src/ident.c, which tools/gen_ident.py writes */
bool ident_start(uint32_t c);
bool ident_continue(uint32_t c);

#endif
