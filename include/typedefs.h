// parser.h
#ifndef TYPEDEFS_H
#define TYPEDEFS_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    INT_TYPE,
    BOOL_TYPE,
    UNIT_TYPE,
    FUNC_TYPE
} Type;

typedef struct IntPointer {
    Type to;
} IntPointer;

#ifdef __cplusplus
}
#endif
#endif
