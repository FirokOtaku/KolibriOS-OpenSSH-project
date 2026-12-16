#include <errno.h>
#include <stdlib.h>

#include <dirent.h>

DIR *opendir(const char *name)
{
	(void)name;
	errno = ENOSYS;
	return NULL;
}

struct dirent *readdir(DIR *dir)
{
	(void)dir;
	errno = ENOSYS;
	return NULL;
}

int closedir(DIR *dir)
{
	free(dir);
	return 0;
}