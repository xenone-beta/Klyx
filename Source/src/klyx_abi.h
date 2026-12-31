#ifndef KLYX_ABI_H
#define KLYX_ABI_H
#include <stdint.h>
#include <stddef.h>
enum { KX_NULL,KX_INT,KX_FLOAT,KX_BOOL,KX_STR };
typedef struct {
 int kind;
 union {int64_t i;double f;const char*s;};
} KxValue;
/* Borrowed UTF-8 inputs. Output strings must stay valid until the next call.
   Return zero on success, nonzero to raise an exception in Klyx. */
#ifdef _WIN32
#define KX_EXPORT __declspec(dllexport)
#else
#define KX_EXPORT
#endif
#ifdef __cplusplus
extern "C"
#endif
KX_EXPORT int klyx_call_v1(const char*,const KxValue*,size_t,KxValue*);
#endif
