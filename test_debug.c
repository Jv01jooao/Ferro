#include "chibicc.h"

int main() {
    Token *tok = tokenize_file("test_if.fe");
    for (; tok->kind != TK_EOF; tok = tok->next) {
        printf("Token: kind=%d, str=%.*s\n", tok->kind, tok->len, tok->loc);
    }
    return 0;
}