/*
 * result.h is a header-only library that tries to add Rust-like error handling
 * 
 * quick example:
 * ```c
 * #include <stdio.h>
 * 
 * #include "result.h"
 *                                                            
 * DECLARE_RESULT(int, const char *);
 *                                                            
 * Result(int)
 * devide(int a, int b) {
 *     if (b == 0) Err(int, "Zero division is not allowed.");
 *     Ok(int, a / b);
 * }
 *                                                            
 * int
 * main()
 * {
 *     Result(int) result = devide(67, 42);
 *     
 *     if (!result.status) {
 * 			fprintf(stderr, "Error: %s\n", result.as.error);
 * 			return 1;
 *     }
 *                                                            
 * 	printf("Value: %d\n", result.as.value);
 * 
 * 	// OR
 * 	
 *  Result(int) result_err = devide(69, 0);
 * 
 * 	switch (result_err.status) {
 *          case RESULT_OK: 
 * 				printf("Value: %d\n", result_err.as.value);
 *          	break;
 *                                                            
 *          case RESULT_ERR:
 * 				fprintf(stderr, "Error: %s\n", result_err.as.error);
 * 				return 1;
 *  }
 * 
 * 	return 0;
 * }
 * ```
 */

#ifndef RESULT_H_
#define RESULT_H_

#define Result(T) Result_##T

#define DECLARE_RESULT(T, E)            \
	typedef struct {                    \
		Result_Status status;           \
		union {                         \
			T value;                    \
			E error;                    \
		} as;                           \
	} Result(T) 

#define DECLARE_RESULT_NAME(NAME, T, E) \
	typedef struct {                    \
		Result_Status status;           \
		union {                         \
			T value;                    \
			E error;                    \
		} as;                           \
	} NAME 

#define Ok(T, VALUE) \
	return (Result(T)) { .status = RESULT_OK, .as.value = (VALUE) }

#define Err(T, ERROR) \
	return (Result(T)) { .status = RESULT_ERR, .as.error = ERROR }                

#define Ok_N(NAME, VALUE) \
	return (NAME) { .status = RESULT_OK, .as.value = (VALUE) }

#define Err_N(NAME, ERROR) \
	return (NAME) { .status = RESULT_ERR, .as.error = ERROR }                

typedef enum {
	RESULT_ERR = 0,
	RESULT_OK  = 1,
} Result_Status;

#endif /* RESULT_H_ */
