#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <libgen.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdnoreturn.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/types.h>
#ifndef _WIN32
#include <sys/wait.h>
#endif
#include <time.h>
#ifndef _WIN32
#include <unistd.h>
#endif

// Windows compatibility: glob.h is POSIX, not available on MinGW
// We provide a replacement in main.c
#ifndef _WIN32
#include <glob.h>
#endif

#define MAX(x, y) ((x) < (y) ? (y) : (x))
#define MIN(x, y) ((x) < (y) ? (x) : (y))

#ifndef __GNUC__
# define __attribute__(x)
#endif

// Windows compatibility: strndup is not available on Windows
#ifdef _WIN32
char *strndup(const char *s, size_t n);
#endif

typedef struct Type Type;
typedef struct Node Node;
typedef struct Member Member;
typedef struct Relocation Relocation;
typedef struct Hideset Hideset;
typedef struct Scope Scope;
typedef struct Obj Obj;
typedef struct Initializer Initializer;
typedef struct InitDesg InitDesg;
typedef struct Token Token;
typedef struct File File;

// ============================================================
// FERRO EXTENSIONS: New Type Kinds
// ============================================================
typedef enum {
  TY_VOID,
  TY_BOOL,
  TY_CHAR,
  TY_SHORT,
  TY_INT,
  TY_LONG,
  TY_FLOAT,
  TY_DOUBLE,
  TY_LDOUBLE,
  TY_ENUM,
  TY_PTR,
  TY_FUNC,
  TY_ARRAY,
  TY_VLA, // variable-length array
  TY_STRUCT,
  TY_UNION,
  // FERRO: New type kinds
  TY_REF,       // &T or &mut T (safe reference with lifetime)
  TY_SLICE,     // []T (fat pointer: ptr + len)
  TY_BOX,       // Box<T> (owned heap allocation)
  TY_RESULT,    // Result<T, E>
  TY_OPTION,    // Option<T>
  TY_NEVER,     // ! (diverging type)
  TY_TYPEPARAM, // Type parameter for generics
} TypeKind;

struct Type {
  TypeKind kind;
  int size;           // sizeof() value
  int align;          // alignment
  bool is_unsigned;   // unsigned or signed
  bool is_atomic;     // true if _Atomic
  bool is_mutable;    // FERRO: for references
  Type *origin;       // for type compatibility check

  // Pointer-to or array-of type. We intentionally use the same member
  // to represent pointer/array duality in C.
  Type *base;

  // Declaration
  Token *name;
  Token *name_pos;

  // Array
  int array_len;

  // Variable-length array
  Node *vla_len; // # of elements
  Obj *vla_size; // sizeof() value

  // Struct
  Member *members;
  bool is_flexible;
  bool is_packed;

  // Function type
  Type *return_ty;
  Type *params;
  bool is_variadic;
  Type *next;

  // FERRO: For generics and Result/Option
  Type *type_params;  // For generic types
  Type *result_ok;    // For Result<T, E>
  Type *result_err;   // For Result<T, E>
  Type *option_inner; // For Option<T>
  char *type_param_name; // For TY_TYPEPARAM
};

struct Member {
  Member *next;
  Type *ty;
  Token *tok; // for error message
  Token *name;
  int idx;
  int align;
  int offset;

  // Bitfield
  bool is_bitfield;
  int bit_offset;
  int bit_width;
};

extern Type *ty_void;
extern Type *ty_bool;
extern Type *ty_char;
extern Type *ty_short;
extern Type *ty_int;
extern Type *ty_long;
extern Type *ty_uchar;
extern Type *ty_ushort;
extern Type *ty_uint;
extern Type *ty_ulong;
extern Type *ty_float;
extern Type *ty_double;
extern Type *ty_ldouble;
extern Type *ty_never; // FERRO: never type

// FERRO: New primitive types
extern Type *ty_i8;
extern Type *ty_i16;
extern Type *ty_i32;
extern Type *ty_i64;
extern Type *ty_u8;
extern Type *ty_u16;
extern Type *ty_u32;
extern Type *ty_u64;
extern Type *ty_f32;
extern Type *ty_f64;

bool is_integer(Type *ty);
bool is_flonum(Type *ty);
bool is_numeric(Type *ty);
bool is_compatible(Type *t1, Type *t2);
Type *copy_type(Type *ty);
Type *pointer_to(Type *base);
Type *func_type(Type *return_ty);
Type *array_of(Type *base, int size);
Type *vla_of(Type *base, Node *expr);
Type *enum_type(void);
Type *struct_type(void);
void add_type(Node *node);

// FERRO: New type constructors
Type *ref_type(Type *base, bool is_mutable);
Type *slice_type(Type *base);
Type *slice_of(Type *base);
Type *box_type(Type *base);
Type *result_type(Type *ok, Type *err);
Type *option_type(Type *inner);
Type *type_param(char *name);
Type *never_type(void);

// ============================================================
// strings.c
// ============================================================

typedef struct {
  char **data;
  int capacity;
  int len;
} StringArray;

void strarray_push(StringArray *arr, char *s);
char *format(char *fmt, ...) __attribute__((format(printf, 1, 2)));

// ============================================================
// tokenize.c
// ============================================================

typedef struct File {
  char *name;
  int file_no;
  char *contents;

  // For #line directive
  char *display_name;
  int line_delta;
} File;

// Token
typedef enum {
  TK_IDENT,   // Identifiers
  TK_PUNCT,   // Punctuators
  TK_KEYWORD, // Keywords (generic, for C)
  TK_STR,     // String literals
  TK_NUM,     // Numeric literals
  TK_PP_NUM,  // Preprocessing numbers
  TK_EOF,     // End-of-file markers
  TK_INDENT,  // Indentation level increase
  TK_DEDENT,  // Indentation level decrease
  TK_NEWLINE, // Newline token

  // Ferro MVP 1 specific keywords
  TK_DEF,     // def
  TK_FN,      // fn
  TK_CPORT,   // cport
  TK_PRINT,   // print
  TK_INPUT,   // input
  TK_IF,      // if
  TK_ELIF,    // elif
  TK_ELSE,    // else
  TK_WHILE,   // while
  TK_RETURN,  // return
  TK_GLOBAL,  // global
  TK_TRUE,    // True
  TK_FALSE,   // False
  TK_NONE,    // None
  TK_PASS,    // pass

  // Ferro MVP 2: Module system
  TK_IMPORT,  // import
  TK_FROM,    // from
  TK_AS,      // as

  // Python-like operators and keywords
  TK_FOR,     // for
  TK_IN,      // in
  TK_IS,      // is
  TK_AND,     // and
  TK_OR,      // or
  TK_NOT,     // not
  TK_BREAK,   // break
  TK_CONTINUE, // continue
  TK_RANGE,   // range()
  TK_LEN,     // len()
  // Ferro MVP 2: let binding
  TK_LET,     // let
  // Try/except/finally
  TK_TRY,     // try
  TK_EXCEPT,  // except
  TK_FINALLY, // finally
} TokenKind;

struct Token {
  TokenKind kind;   // Token kind
  Token *next;      // Next token
  int64_t val;      // If kind is TK_NUM, its value
  long double fval; // If kind is TK_NUM, its value
  char *loc;        // Token location
  int len;          // Token length
  Type *ty;         // Used if TK_NUM or TK_STR
  char *str;        // String literal contents including terminating '\0'

  File *file;       // Source location
  char *filename;   // Filename
  int line_no;      // Line number
  int col_no;       // Column number (1-based, in bytes)
  int line_delta;   // Line number
  bool at_bol;      // True if this token is at beginning of line
  bool has_space;   // True if this token follows a space character
  Hideset *hideset; // For macro expansion
  Token *origin;    // If this is expanded from a macro, the original token
};

noreturn void error(char *fmt, ...) __attribute__((format(printf, 1, 2)));
noreturn void error_at(char *loc, char *fmt, ...) __attribute__((format(printf, 2, 3)));
noreturn void error_tok(Token *tok, char *fmt, ...) __attribute__((format(printf, 2, 3)));
void warn_tok(Token *tok, char *fmt, ...) __attribute__((format(printf, 2, 3)));
bool equal(Token *tok, char *op);
Token *skip(Token *tok, char *op);
bool consume(Token **rest, Token *tok, char *str);
void convert_pp_tokens(Token *tok);
File **get_input_files(void);
File *new_file(char *name, int file_no, char *contents);
Token *tokenize_string_literal(Token *tok, Type *basety);
Token *tokenize(File *file);
Token *tokenize_file(char *filename);

#define unreachable() \
  error("internal error at %s:%d", __FILE__, __LINE__)

// ============================================================
// preprocess.c
// ============================================================

char *search_include_paths(char *filename);
void init_macros(void);
void define_macro(char *name, char *buf);
void undef_macro(char *name);
Token *preprocess(Token *tok);

// ============================================================
// parse.c
// ============================================================

// Variable or function
struct Obj {
  Obj *next;
  char *name;    // Variable name
  Type *ty;      // Type
  Token *tok;    // representative token
  bool is_local; // local or global/function
  int align;     // alignment

  // Local variable
  int offset;

  // Global variable or function
  bool is_function;
  bool is_definition;
  bool is_static;

  // Global variable
  bool is_tentative;
  bool is_tls;
  char *init_data;
  Relocation *rel;

  // Function
  bool is_inline;
  Obj *params;
  Node *body;
  Obj *locals;
  Obj *va_area;
  Obj *alloca_bottom;
  int stack_size;

  // FERRO: Ownership and lifetime tracking
  bool is_owned;       // Owned value (Box, unique)
  bool is_borrowed;    // Borrowed reference
  int lifetime_id;     // Lifetime identifier
  bool is_mut;         // Mutable binding
  Obj *defer_target;   // For defer statements

  // Static inline function
  bool is_live;
  bool is_root;
  StringArray refs;

  // Ferro MVP 1: Implicit variable declaration
  bool is_implicit;    // Declared implicitly on first assignment

  // FERRO MVP 2: Module system
  char *module_name;   // Source module path ("numpy", "math.linalg")
  bool is_public;      // Exported from its module (not prefixed with _)
  char *orig_name;     // Original (unmangled) name for module member lookup
};

struct Relocation {
  Relocation *next;
  int offset;
  char **label;
  long addend;
};

// AST node
typedef enum {
  ND_NULL_EXPR, // Do nothing
  ND_ADD,       // +
  ND_SUB,       // -
  ND_MUL,       // *
  ND_DIV,       // /
  ND_NEG,       // unary -
  ND_MOD,       // %
  ND_BITAND,    // &
  ND_BITOR,     // |
  ND_BITXOR,    // ^
  ND_SHL,       // <<
  ND_SHR,       // >>
  ND_EQ,        // ==
  ND_NE,        // !=
  ND_LT,        // <
  ND_LE,        // <=
  ND_ASSIGN,    // =
  ND_COND,      // ?:
  ND_COMMA,     // ,
  ND_MEMBER,    // . (struct member access)
  ND_ADDR,      // unary &
  ND_DEREF,     // unary *
  ND_NOT,       // !
  ND_BITNOT,    // ~
  ND_LOGAND,    // &&
  ND_LOGOR,     // ||
  ND_RETURN,    // "return"
  ND_IF,        // "if"
  ND_FOR,       // "for" or "while"
  ND_DO,        // "do"
  ND_SWITCH,    // "switch"
  ND_CASE,      // "case"
  ND_BLOCK,     // { ... }
  ND_GOTO,      // "goto"
  ND_GOTO_EXPR, // "goto" labels-as-values
  ND_LABEL,     // Labeled statement
  ND_LABEL_VAL, // [GNU] Labels-as-values
  ND_FUNCALL,   // Function call
  ND_EXPR_STMT, // Expression statement
  ND_STMT_EXPR, // Statement expression
  ND_VAR,       // Variable
  ND_VLA_PTR,   // VLA designator
  ND_NUM,       // Integer
  ND_CAST,      // Type cast
  ND_MEMZERO,   // Zero-clear a stack variable
  ND_ASM,       // "asm"
  ND_CAS,       // Atomic compare-and-swap
  ND_EXCH,      // Atomic exchange
  // FERRO: New AST nodes (Phase 2 - not in MVP 1)
  ND_LET,          // let binding
  ND_MUT,          // mutable binding
  ND_DEREF_MUT,    // *mut (mutable deref)
  ND_REF,          // &expr (immutable borrow)
  ND_REF_MUT,      // &mut expr (mutable borrow)
  ND_BOX_NEW,      // Box::new(expr)
  ND_BOX_FREE,     // drop(box)
  ND_SLICE_NEW,    // slice from array/ptr+len
  ND_SLICE_LEN,    // slice.len
  ND_SLICE_PTR,    // slice.ptr
  ND_SLICE_INDEX,  // slice[i] with bounds check
  ND_TRY,          // expr? (error propagation)
  ND_RESULT_OK,    // Ok(expr)
  ND_RESULT_ERR,   // Err(expr)
  ND_OPTION_SOME,  // Some(expr)
  ND_OPTION_NONE,  // None
  ND_MATCH,        // match expression
  ND_MATCH_ARM,    // match arm
  ND_DEFER,        // defer statement
  ND_UNSAFE,       // unsafe block
  ND_BREAK,        // break
  ND_CONTINUE,     // continue
  ND_LOOP,         // loop { } (infinite loop)
  ND_ARRAYLIT,     // Array literal [...]

  // FERRO MVP 1: New AST nodes
  ND_CPORT,        // cport extern C function declaration
  ND_PRINT,        // print statement
  ND_INPUT,        // input() expression
  ND_INT_CONV,     // int() builtin - string to int conversion
  ND_FLOAT_CONV,   // float() builtin - string to float conversion
  ND_STR_CONV,     // str() builtin - any to string conversion
  ND_STR_CONCAT,   // string concatenation: "a" + "b"
  ND_BOOL_CONV,    // bool() builtin - truthiness conversion
  ND_LEN,          // len() builtin - length of string/array
  ND_GLOBAL,       // global variable declaration
  ND_IMPLICIT_VAR, // implicit variable declaration (first assignment)

  // FERRO MVP 2: Module system
  ND_IMPORT,       // import module
  ND_FROM_IMPORT,  // from module import names
  ND_AS,           // alias (name as alias)

  // Python-like operators
  ND_IN,           // in (membership test)
  ND_IS,           // is (identity test)
  ND_NOT_PY,       // not (Python's logical not, lower precedence)
} NodeKind;

struct Node {
  NodeKind kind; // Node kind
  Node *next;    // Next node
  Type *ty;      // Type, e.g. int or pointer to int
  Token *tok;    // Representative token

  Node *lhs;     // Left-hand side
  Node *rhs;     // Right-hand side

  // "if" or "for" statement
  Node *cond;
  Node *then;
  Node *els;
  Node *init;
  Node *inc;

  // "break" and "continue" labels
  char *brk_label;
  char *cont_label;

  // Block or statement expression
  Node *body;

  // Struct member access
  Member *member;

  // Function call
  Type *func_ty;
  Node *args;
  bool pass_by_stack;
  Obj *ret_buffer;
  bool tail_call;     // TCO: this call is in tail position

  // Goto or labeled statement, or labels-as-values
  char *label;
  char *unique_label;
  Node *goto_next;

  // Switch
  Node *case_next;
  Node *default_case;

  // Case
  long begin;
  long end;

  // "asm" string literal
  char *asm_str;

  // Atomic compare-and-swap
  Node *cas_addr;
  Node *cas_old;
  Node *cas_new;

  // Atomic op= operators
  Obj *atomic_addr;
  Node *atomic_expr;

  // Variable
  Obj *var;

  // Numeric literal
  int64_t val;
  long double fval;

  // FERRO: For match arms
  Node *match_arms;
  Node *match_cond;
  Node *match_body;

  // FERRO: For defer
  Node *defer_body;

  // FERRO MVP 2: try/except/finally
  Node *try_body;
  bool has_except;
  Node *except_body;
  bool has_finally;
  Node *finally_body;

  // FERRO: For generics
  Type *instantiated_ty;

  // FERRO MVP 2: Module system
  char *module_name;   // Module path as written ("numpy", "math.linalg")
  char *import_name;   // Imported symbol name (for from-import)
  char *alias_name;    // "as" alias
  Obj *module_obj;     // Module namespace object
};

Node *new_cast(Node *expr, Type *ty);
int64_t const_expr(Token **rest, Token *tok);
Obj *parse(Token *tok);

// ============================================================
// opt.c - Optimization passes
// ============================================================
void optimize(Obj *prog);

// FERRO: Functions used by codegen
Obj *new_lvar(char *name, Type *ty);
Node *new_var_node(Obj *var, Token *tok);

// Functions defined in parse.c but used elsewhere
double eval_double(Node *node);
Member *get_struct_member(Type *ty, Token *tok);
Type *struct_decl(Token **rest, Token *tok);
Type *union_decl(Token **rest, Token *tok);

// ============================================================
// type.c
// ============================================================

// FERRO: New type functions
Type *ref_type(Type *base, bool is_mutable);
Type *slice_type(Type *base);
Type *slice_of(Type *base);
Type *box_type(Type *base);
Type *result_type(Type *ok, Type *err);
Type *option_type(Type *inner);
Type *type_param(char *name);
Type *never_type(void);

// ============================================================
// codegen.c
// ============================================================

void codegen(Obj *prog, FILE *out);
int align_to(int n, int align);

// ============================================================
// unicode.c
// ============================================================

int encode_utf8(char *buf, uint32_t c);
uint32_t decode_utf8(char **new_pos, char *p);
bool is_ident1(uint32_t c);
bool is_ident2(uint32_t c);
int display_width(char *p, int len);

// ============================================================
// hashmap.c
// ============================================================

typedef struct {
  char *key;
  int keylen;
  void *val;
} HashEntry;

typedef struct {
  HashEntry *buckets;
  int capacity;
  int used;
} HashMap;

void *hashmap_get(HashMap *map, char *key);
void *hashmap_get2(HashMap *map, char *key, int keylen);
void hashmap_put(HashMap *map, char *key, void *val);
void hashmap_put2(HashMap *map, char *key, int keylen, void *val);
void hashmap_delete(HashMap *map, char *key);
void hashmap_delete2(HashMap *map, char *key, int keylen);
void hashmap_test(void);

// ============================================================
// main.c
// ============================================================

bool file_exists(char *path);

extern StringArray include_paths;
extern StringArray module_paths;
extern bool opt_fpic;
extern bool opt_fcommon;
extern char *base_file;

// FERRO: Compiler options
extern bool opt_ferro_bounds_check;  // Enable bounds checking
extern bool opt_ferro_ownership;     // Enable ownership checking
extern bool opt_ferro_warnings;      // Extra warnings