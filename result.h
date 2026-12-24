/*
 * result.h is a header-only library that tries to add Rust-like error handling
 * 
 * quick example:
 * ```c
 * #include <stdio.h>
 * #define RESULT_IMPLEMENTATION
 * #include "result.h"
 *                                                            
 * DECLARE_RESULT(int);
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

#define DECLARE_RESULT(T)               \
	Result(T) {                         \
		Result_Status status;           \
		union {                         \
			T value;                    \
			Result_Err err;             \
		} as;                           \
	} 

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

#define Ok(T, VALUE) \
	return (Result(T)) { .status = RESULT_OK, .as.value = (VALUE) }

#define Err(T, ERROR)            \
	return (Result(T)) {         \
        .status = RESULT_ERR,    \
        .as.err.msg  = (ERROR),  \
        .as.err.file = __FILE__, \
        .as.err.line = __LINE__, \
        .as.err.func = __func__  \
    }

#define ErrCtx(T, ERROR, USER_DATA)      \
	return (Result(T)) {                 \
        .status = RESULT_ERR,            \
        .as.err.msg  = (ERROR),          \
        .as.err.user_data = (USER_DATA), \
        .as.err.file = __FILE__,         \
        .as.err.line = __LINE__,         \
        .as.err.func = __func__          \
    }

typedef enum {
	RESULT_ERR = 0,
	RESULT_OK  = 1,
} Result_Status;

typedef void (*result_panic_cb)(Result_Err err, const char* file, const int line, const char* func);
typedef void (*result_check_panic_cb)(const char* expr, const char* rule, const char* file, const int line, const char* func);

extern result_panic_cb result_panic_cb_fn;
extern result_check_panic_cb result_check_panic_cb_fn;

DECLARE_RESULT_NAME(result_set_panic, int) result_set_panic(result_panic_cb cb);
DECLARE_RESULT_NAME(result_set_check_panic, int) result_set_check_panic(result_check_panic_cb cb);

_Noreturn void result_default_panic(Result_Err err, const char* file, const int line, const char* func);
_Noreturn void result_default_check_panic(const char* expr, const char* rule, const char* file, const int line, const char* func);

#define TRY(EXPR) ({                           \
    result__err = (Result_Err){0};             \
    __auto_type result__r = (EXPR);            \
    result__failed = !result__r.status;        \
    if (result__failed)                        \
        result__err = result__r.as.err;        \
    result__r.status                           \
        ? result__r.as.value                   \
        : (__typeof__(result__r.as.value)){0}; \
})

#define TRY_PANIC(EXPR) ({                                                      \
    result__err = (Result_Err){0};                                              \
    __auto_type result__r = (EXPR);                                             \
    result__failed = !result__r.status;                                         \
    if (!result__r.status)                                                      \
        result__err = result__r.as.err;                                         \
    result__r.status                                                            \
        ? result__r.as.value                                                    \
        : ({                                                                    \
            result_panic_cb_fn(result__r.as.err, __FILE__, __LINE__, __func__); \
            (__typeof__(result__r.as.value)){0};                                \
        });                                                                     \
})

#define TRY_CHECK(EXPR, RULE) ({    \
    result__err = (Result_Err){0};  \
	result__failed = 0;             \
    __auto_type result__r = (EXPR); \
    (result__r RULE)                \
    ? result__r                     \
    : ({                            \
        result__failed = 1;         \
        (__typeof__(result__r)){0}; \
    });                             \
})

#define TRY_CHECK_PANIC(EXPR, RULE) ({                                       \
    result__err = (Result_Err){0};                                           \
	result__failed = 0;                                                      \
    __auto_type result__r = (EXPR);                                          \
    (result__r RULE)                                                         \
    ? result__r                                                              \
    : ({                                                                     \
        result__failed = 1;                                                  \
        result_check_panic_cb_fn(#EXPR, #RULE, __FILE__, __LINE__, __func__); \
        (__typeof__(result__r)){0};                                          \
    });                                                                      \
})

#define CATCH(NAME) ; \
	for (Result_Err NAME = result__err; result__failed && ((void)NAME, (result__failed = 0, 1)); )

extern _Thread_local int result__failed;
extern _Thread_local Result_Err result__err;

#ifdef RESULT_IMPLEMENTATION

#include <stdlib.h>
#include <stdio.h>

_Thread_local int result__failed = 0;
_Thread_local Result_Err result__err = {0};

_Noreturn void result_default_panic(Result_Err err, const char* file, const int line, const char* func) {
    fprintf(stderr, "%s:%d: %s\n", file, line, func);
    fprintf(stderr, "└──%s:%d: %s: Error: %s\n", err.file, err.line, err.func, err.msg);
    abort();
}
_Noreturn void result_default_check_panic(const char* expr, const char* rule, const char* file, const int line, const char* func) {
    fprintf(stderr, "%s:%d: %s: Error: expected %s %s\n", file, line, func, expr, rule);
    abort();
}

result_panic_cb result_panic_cb_fn = result_default_panic;
result_check_panic_cb result_check_panic_cb_fn = result_default_check_panic;

Result(result_set_panic) result_set_panic(result_panic_cb fn) {
    if(fn == NULL) 
        Err(result_set_panic, "Callback function pointer cannot be NULL");
    result_panic_cb_fn = fn;
    Ok(result_set_panic, 0);
}

Result(result_set_check_panic) result_set_check_panic(result_check_panic_cb fn) {
    if(fn == NULL) 
        Err(result_set_check_panic, "Callback function pointer cannot be NULL");
    result_check_panic_cb_fn = fn;
    Ok(result_set_check_panic, 0);
}


#endif /* RESULT_IMPLEMENTATION */
#endif /* RESULT_H_ */
