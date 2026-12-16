#include <errno.h>
#include <stdlib.h>
#include <sys/mman.h>

void *
mmap(void *addr, size_t len, int prot, int flags, int fd, off_t offset)
{
	void *p;
	(void)addr;
	(void)prot;
	(void)flags;
	(void)fd;
	(void)offset;
	if (len == 0) {
		errno = EINVAL;
		return MAP_FAILED;
	}
	p = malloc(len);
	if (p == NULL) {
		errno = ENOMEM;
		return MAP_FAILED;
	}
	return p;
}

int
munmap(void *addr, size_t len)
{
	(void)len;
	free(addr);
	return 0;
}