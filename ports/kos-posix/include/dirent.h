/*
 * dirent.h for KolibriOS (aligned with newlib Kolibri dirent).
 */
#ifndef KOS_POSIX_DIRENT_H
#define KOS_POSIX_DIRENT_H

#include <stdint.h>
#include <sys/types.h>
#include <sys/ksys.h>

#ifndef DT_UNKNOWN
#define DT_UNKNOWN 0
#endif
#ifndef DT_DIR
#define DT_DIR 4
#endif
#ifndef DT_REG
#define DT_REG 8
#endif

struct dirent {
	ino_t d_ino;
	unsigned d_type;
	char d_name[KSYS_FNAME_UTF8_SIZE];
};

typedef struct {
	char *path;
	uint32_t pos;
	uint32_t enc; /* KSYS_FILE_UTF8 or KSYS_FILE_CP866 */
	struct dirent last_entry;
} DIR;

DIR *opendir(const char *name);
struct dirent *readdir(DIR *dir);
int closedir(DIR *dir);
void rewinddir(DIR *dir);
void seekdir(DIR *dir, long loc);
long telldir(DIR *dir);

#endif /* KOS_POSIX_DIRENT_H */
