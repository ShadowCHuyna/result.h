# Result.h
This minimalist header-only library tries to add Rust-like error handling into C.

Quick example:
```c
DECLARE_RESULT(int, const char *);

Result(int) divide(int a, int b) {
	if (b == 0) Err(int, "Zero division is not allowed.");
	Ok(int, a / b);
}

int main() {
	Result(int) result = divide(10, 0);

	switch(result.status) {
		case RESULT_OK: printf("result: %d", result.as.value); break;
		case RESULT_ERR: panic(result.as.err); break;
	}
}
```
