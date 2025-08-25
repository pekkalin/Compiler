#include "acutest.h"
#include "parser.h"

void test_smoke(void) {
    /* TODO: feed tokens to parser and assert AST */
    TEST_CHECK(1);
}

TEST_LIST = {
    { "smoke", test_smoke },
    { NULL, NULL }
};
