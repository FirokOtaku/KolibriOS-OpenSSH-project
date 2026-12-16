#ifndef KOS_POSIX_DIRENT_H
#define KOS_POSIX_DIRENT_H

#include <sys/types.h>

typedef struct {
	int dummy;
} DIR;

struct dirent {
	char d_name[256];
};

DIR *opendir(const char *name);
struct dirent *readdir(DIR *dir);
int closedir(DIR *dir);

#endif