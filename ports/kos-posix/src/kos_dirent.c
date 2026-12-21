/*
 * Directory listing via KolibriOS _ksys_file_read_dir (for SFTP).
 * Adapted from newlib libc/posix/{opendir,readdir,closedir}.c.
 *
 * Kolibri directory syscalls are more reliable with a trailing '/'.
 * OpenSSH sftp-server joins handle path + "/" + d_name for lstat, so we
 * keep the caller-facing path semantics in the DIR object used only for
 * read_dir (with trailing slash), which is separate from the handle name.
 */
#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ksys.h>

static char *
dir_path_for_syscall(const char *name)
{
	size_t n;
	char *p;

	if (!name || !name[0])
		return NULL;
	n = strlen(name);
	/* Already ends with '/' (or is "/"). */
	if (name[n - 1] == '/') {
		p = strdup(name);
		return p;
	}
	p = malloc(n + 2);
	if (!p)
		return NULL;
	memcpy(p, name, n);
	p[n] = '/';
	p[n + 1] = '\0';
	return p;
}

static void
trim_fname(char *name)
{
	char *e;

	if (!name || !name[0])
		return;
	/* FAT 8.3 names may be space-padded. */
	e = name + strlen(name);
	while (e > name && (e[-1] == ' ' || e[-1] == '\0'))
		*--e = '\0';
}

DIR *
opendir(const char *name)
{
	ksys_file_info_t info;
	DIR *dir;
	char *syspath;

	if (!name) {
		errno = EINVAL;
		return NULL;
	}
	syspath = dir_path_for_syscall(name);
	if (!syspath) {
		errno = ENOMEM;
		return NULL;
	}
	memset(&info, 0, sizeof(info));
	if (_ksys_file_info(syspath, &info) != 0 &&
	    _ksys_file_info(name, &info) != 0) {
		free(syspath);
		errno = ENOENT;
		return NULL;
	}
	if (!(info.attr & (KSYS_FILE_ATTR_DIR | KSYS_FILE_ATTR_VOL_LABEL))) {
		free(syspath);
		errno = ENOTDIR;
		return NULL;
	}
	dir = calloc(1, sizeof(*dir));
	if (!dir) {
		free(syspath);
		errno = ENOMEM;
		return NULL;
	}
	dir->path = syspath;
	dir->pos = 0;
	dir->enc = KSYS_FILE_UTF8;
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

	for (;;) {
		entry = calloc(1, sizeof(*entry) + KSYS_FNAME_UTF8_SIZE);
		if (!entry) {
			errno = ENOMEM;
			return NULL;
		}

		st = _ksys_file_read_dir(dirp->path, dirp->pos, dirp->enc, 1, entry);
		if (st.status != 0 && st.status != KSYS_FS_ERR_EOF &&
		    dirp->pos == 0 && dirp->enc == KSYS_FILE_UTF8) {
			dirp->enc = KSYS_FILE_CP866;
			memset(entry, 0, sizeof(*entry) + KSYS_FNAME_UTF8_SIZE);
			st = _ksys_file_read_dir(dirp->path, dirp->pos,
			    dirp->enc, 1, entry);
		}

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
		memset(dirp->last_entry.d_name, 0, sizeof(dirp->last_entry.d_name));
		strncpy(dirp->last_entry.d_name, entry->info.name,
		    sizeof(dirp->last_entry.d_name) - 1);
		trim_fname(dirp->last_entry.d_name);

		if (entry->info.attr & (KSYS_FILE_ATTR_DIR | KSYS_FILE_ATTR_VOL_LABEL))
			dirp->last_entry.d_type = DT_DIR;
		else
			dirp->last_entry.d_type = DT_REG;

		dirp->pos++;
		free(entry);

		if (dirp->last_entry.d_name[0] == '\0')
			continue;
		return &dirp->last_entry;
	}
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
