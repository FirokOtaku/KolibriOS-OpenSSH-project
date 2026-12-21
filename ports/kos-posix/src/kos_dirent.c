/*
 * Directory listing via KolibriOS _ksys_file_read_dir (for SFTP).
 * Adapted from newlib libc/posix/{opendir,readdir,closedir}.c.
 */
#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ksys.h>

DIR *
opendir(const char *name)
{
	ksys_file_info_t info;
	DIR *dir;

	if (!name) {
		errno = EINVAL;
		return NULL;
	}
	memset(&info, 0, sizeof(info));
	if (_ksys_file_info(name, &info) != 0) {
		errno = ENOENT;
		return NULL;
	}
	if (!(info.attr & (KSYS_FILE_ATTR_DIR | KSYS_FILE_ATTR_VOL_LABEL))) {
		errno = ENOTDIR;
		return NULL;
	}
	dir = calloc(1, sizeof(*dir));
	if (!dir) {
		errno = ENOMEM;
		return NULL;
	}
	dir->path = strdup(name);
	if (!dir->path) {
		free(dir);
		errno = ENOMEM;
		return NULL;
	}
	dir->pos = 0;
	return dir;
}

struct dirent *
readdir(DIR *dirp)
{
	ksys_dir_entry_t *entry;
	ksys_file_status_t st;

	if (!dirp || !dirp->path) {
		errno = EBADF;
		return NULL;
	}
	entry = calloc(1, sizeof(*entry) + KSYS_FNAME_UTF8_SIZE);
	if (!entry) {
		errno = ENOMEM;
		return NULL;
	}
	st = _ksys_file_read_dir(dirp->path, dirp->pos, KSYS_FILE_UTF8, 1, entry);
	if (st.status == KSYS_FS_ERR_EOF) {
		free(entry);
		return NULL;
	}
	if (st.status != 0) {
		free(entry);
		errno = ENOENT;
		return NULL;
	}
	dirp->last_entry.d_ino = dirp->pos;
	strncpy(dirp->last_entry.d_name, entry->info.name,
	    KSYS_FNAME_UTF8_SIZE - 1);
	dirp->last_entry.d_name[KSYS_FNAME_UTF8_SIZE - 1] = '\0';
	if (entry->info.attr & (KSYS_FILE_ATTR_DIR | KSYS_FILE_ATTR_VOL_LABEL))
		dirp->last_entry.d_type = DT_DIR;
	else
		dirp->last_entry.d_type = DT_REG;
	dirp->pos++;
	free(entry);
	return &dirp->last_entry;
}

int
closedir(DIR *dirp)
{
	if (!dirp) {
		errno = EBADF;
		return -1;
	}
	free(dirp->path);
	free(dirp);
	return 0;
}

void
rewinddir(DIR *dirp)
{
	if (dirp)
		dirp->pos = 0;
}

void
seekdir(DIR *dirp, long loc)
{
	if (dirp && loc >= 0)
		dirp->pos = (uint32_t)loc;
}

long
telldir(DIR *dirp)
{
	if (!dirp)
		return -1;
	return (long)dirp->pos;
}
