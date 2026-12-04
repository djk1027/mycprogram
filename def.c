#include <stdio.h>
#include <stdlib.h>

typedef unsigned long int	uintptr_t;

/* Define as the maximum alignment requirement of any C data type. */
#define MAXIMUM_ALIGNOF 8

#define TYPEALIGN(ALIGNVAL,LEN)  \
	(((uintptr_t) (LEN) + ((ALIGNVAL) - 1)) & ~((uintptr_t) ((ALIGNVAL) - 1)))

#define MAXALIGN(LEN)			TYPEALIGN(MAXIMUM_ALIGNOF, (LEN))

int main(void) {
	printf("%lx\n", 8 * 1024 * 1024 + 123123);
	printf("%lx\n", MAXALIGN(8 * 1024 * 1024 + 123123));
	printf("%lx\n", ~((uintptr_t) ((MAXIMUM_ALIGNOF) - 1)));
	printf("%lx\n", (uintptr_t) (8 * 1024 * 1024 + 123123) + ((MAXIMUM_ALIGNOF) - 1));
	return 0;
}
