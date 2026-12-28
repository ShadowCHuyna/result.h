/*
 * result.h is a header-only library that tries to add Rust-like error handling
 * 
 * quick example:
 * ```c
 * #include <stdio.h>
 * #define RESULT_IMPLEMENTATION
 * #include "result.h"
 *                                                            
 *                                                            
 * Result(int)
 * divide(int a, int b) {
 *     if (b == 0) Err(int, "Zero division is not allowed.");
 *     Ok(int, a / b);
 * }
 *                                                            
 * int
 * main()
 * {
 *     Result(int) result = divide(67, 42);
 *     
 *     if (!result.status) {
 * 			fprintf(stderr, "Error: %s\n", result.as.err.msg);
 * 			return 1;
 *     }
 *                                                            
 * 	printf("Value: %d\n", result.as.value);
 * 
 * 	// OR
 * 	
 *  Result(int) result_err = divide(69, 0);
 * 
 * 	switch (result_err.status) {
 *          case RESULT_OK: 
 * 				printf("Value: %d\n", result_err.as.value);
 *          	break;
 *                                                            
 *          case RESULT_ERR:
 * 				fprintf(stderr, "Error: %s\n", result_err.as.err.msg);
 * 				return 1;
 *  }
 *  
 *  // OR
 *
 *  int result_v = TRY(divide(69, 0)) CATCH(err) {
 *      fprintf(stderr, "Error: %s\n", err.msg);
 *      abort();
 *  }
 *  printf("result: %d\n", result_v);
 *
 * 	return 0;
 * }
 * ```
 */

#ifndef RESULT_H_
#define RESULT_H_

#define Result(T) struct Result_##T

typedef struct Result_Err {
	const char* msg;
    const char* file;
    unsigned int line;
    const char* func;
	void* user_data;
} Result_Err;

/*
 * DECLARE_RESULT_NAME(String, const char *);
 *
 * Result(String) do_something() {
 *      Ok(String, "Hello, world!");
 * }
 * 
 * Result(String) res = do_something();
 * printf("%s\n", res.as.value);
*/
#define DECLARE_RESULT_NAME(NAME, T)    \
	Result(NAME) {                      \
		Result_Status status;           \
		union {                         \
			T value;                    \
			Result_Err err;             \
		} as;                           \
	} 

#define DECLARE_RESULT(T) DECLARE_RESULT_NAME(T, T)

#define OkVal(T, VALUE) do{                                          \
    result__failed = 0;                                              \
    result__err = (Result_Err){0};                                   \
	return (Result(T)) { .status = RESULT_OK, .as.value = (VALUE) }; \
    } while(0)

#define OkVoid(T) OkVal(T, 0)

#define __RESULT_PICK__(_1, _2, NAME, ...) NAME

#define Ok(...) __RESULT_PICK__(__VA_ARGS__, OkVal, OkVoid)(__VA_ARGS__)

#define ErrCtx(T, ERROR, USER_DATA) do{ \
    result__failed = 1;                 \
    result__err = (Result_Err){         \
        .msg  = (ERROR),                \
        .user_data = (USER_DATA),       \
        .file = __FILE__,               \
        .line = __LINE__,               \
        .func = __func__                \
    };                                  \
	return (Result(T)) {                \
        .status = RESULT_ERR,           \
        .as.err = result__err           \
    };                                  \
    } while(0)

#define ErrEmpt(T, ERROR) ErrCtx(T, ERROR, NULL)

#define Err(T, ...) __RESULT_PICK__(__VA_ARGS__, ErrCtx, ErrEmpt)(T, __VA_ARGS__)

typedef enum {
	RESULT_ERR = 0,
	RESULT_OK  = 1,
} Result_Status;

DECLARE_RESULT(char);
DECLARE_RESULT_NAME(schar, signed char);
DECLARE_RESULT_NAME(uchar, unsigned char);
DECLARE_RESULT(short);
DECLARE_RESULT_NAME(ushort, unsigned short);
DECLARE_RESULT(int);
DECLARE_RESULT_NAME(uint, unsigned int);
DECLARE_RESULT(long);
DECLARE_RESULT_NAME(ulong, unsigned long);
DECLARE_RESULT_NAME(longlong, long long);
DECLARE_RESULT_NAME(ulonglong, unsigned long long);
DECLARE_RESULT(float);
DECLARE_RESULT(double);
DECLARE_RESULT_NAME(longdouble, long double);
DECLARE_RESULT_NAME(String, char*);
DECLARE_RESULT_NAME(void, char);

typedef void (*result_panic_cb)(Result_Err err, const char* file, const int line, const char* func);
typedef void (*result_check_panic_cb)(const char* expr, const char* rule, const char* file, const int line, const char* func);

extern result_panic_cb result_panic_cb_fn;
extern result_check_panic_cb result_check_panic_cb_fn;

Result(void) result_set_panic(result_panic_cb cb);
Result(void) result_set_check_panic(result_check_panic_cb cb);

[[noreturn]]
void result_default_panic(Result_Err err, const char* file, const int line, const char* func);
[[noreturn]]
void result_default_check_panic(const char* expr, const char* rule, const char* file, const int line, const char* func);

#define TRY(EXPR) ({                           \
    result__err = (Result_Err){0};             \
    result__failed = 0;                        \
    auto result__r = (EXPR);                   \
    result__r.status                           \
        ? result__r.as.value                   \
        : (typeof(result__r.as.value)){0};     \
})

#define TRY_PANIC(EXPR) ({                                                      \
    result__err = (Result_Err){0};                                              \
    result__failed = 0;                                                         \
    auto result__r = (EXPR);                                                    \
    result__r.status                                                            \
        ? result__r.as.value                                                    \
        : ({                                                                    \
            result_panic_cb_fn(result__r.as.err, __FILE__, __LINE__, __func__); \
            (typeof(result__r.as.value)){0};                                    \
        });                                                                     \
})

#define TRY_CHECK(EXPR, VAR_NAME, RULE) ({ \
    result__err = (Result_Err){0};         \
	result__failed = 0;                    \
    auto VAR_NAME = (EXPR);                \
    (RULE)                                 \
    ? VAR_NAME                             \
    : ({                                   \
        result__failed = 1;                \
        (typeof(VAR_NAME)){0};             \
    });                                    \
})

#define TRY_CHECK_PANIC(EXPR, VAR_NAME, RULE) ({                              \
    result__err = (Result_Err){0};                                            \
	result__failed = 0;                                                       \
    auto VAR_NAME = (EXPR);                                                   \
    (RULE)                                                                    \
    ? VAR_NAME                                                                \
    : ({                                                                      \
        result__failed = 1;                                                   \
        result_check_panic_cb_fn(#EXPR, #RULE, __FILE__, __LINE__, __func__); \
        (typeof(VAR_NAME)){0};                                                \
    });                                                                       \
})

#define CATCH(NAME) ; \
	for (Result_Err NAME = result__err; result__failed && ((void)NAME, (result__failed = 0, 1)); )

extern thread_local int result__failed;
extern thread_local Result_Err result__err;

#ifdef RESULT_IMPLEMENTATION

#include <stdlib.h>
#include <stdio.h>

thread_local int result__failed = 0;
thread_local Result_Err result__err = {0};

[[noreturn]]
void result_default_panic(Result_Err err, const char* file, const int line, const char* func) {
    fprintf(stderr, "%s:%d: %s\n", file, line, func);
    fprintf(stderr, "└──%s:%d: %s: Error: %s\n", err.file, err.line, err.func, err.msg);
    abort();
}

[[noreturn]]
void result_default_check_panic(const char* expr, const char* rule, const char* file, const int line, const char* func) {
    fprintf(stderr, "%s:%d: %s: Error: expected %s %s\n", file, line, func, expr, rule);
    abort();
}

result_panic_cb result_panic_cb_fn = result_default_panic;
result_check_panic_cb result_check_panic_cb_fn = result_default_check_panic;

Result(void) result_set_panic(result_panic_cb fn) {
    if(fn == NULL) 
        Err(void, "Callback function pointer cannot be NULL");
    result_panic_cb_fn = fn;
    Ok(void);
}

Result(void) result_set_check_panic(result_check_panic_cb fn) {
    if(fn == NULL) 
        Err(void, "Callback function pointer cannot be NULL");
    result_check_panic_cb_fn = fn;
    Ok(void);
}


#endif /* RESULT_IMPLEMENTATION */
#endif /* RESULT_H_ */
