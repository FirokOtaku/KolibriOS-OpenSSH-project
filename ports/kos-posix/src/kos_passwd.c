/*
 * KolibriOS password / user table for OpenSSH.
 *
 * Preference order for password auth:
 *   1) /hd1/1/users.ini
 *   2) /sys/settings/ssh/users.ini
 * If neither file exists, fall back to a built-in development table
 * (documented as test-only). When a file is present, only file users
 * are accepted — the built-in table is not merged.
 *
 * Format (ftpd-inspired, one section per user):
 *
 *   [username]
 *   password=plaintext
 *   uid=1000
 *   gid=1000
 *   home=/hd1/1
 *   shell=/sys/shell
 *
 * Blank password= disables that account. Lines starting with ; or # are
 * comments. Do not commit real passwords into the repository.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <kos_posix/paths.h>
#include <pwd.h>
#include <sys/ksys.h>
#include <sys/types.h>

#define KOS_PASSWD_MAX_USERS 16
#define KOS_PASSWD_MAX_LINE  256

struct kos_user_slot {
	char name[32];
	char pass[64];
	char dir[96];
	char shell[64];
	uid_t uid;
	gid_t gid;
	int used;
	struct passwd pw; /* points into the char buffers above */
};

static struct kos_user_slot slots[KOS_PASSWD_MAX_USERS];
static int nslots;
static int loaded; /* 0 = not yet, 1 = from file, 2 = builtin fallback */

/* Last authenticated identity. */
static uid_t kos_current_uid = 1000;
static gid_t kos_current_gid = 1000;

static void
slot_to_passwd(struct kos_user_slot *s)
{
	s->pw.pw_name = s->name;
	s->pw.pw_passwd = s->pass;
	s->pw.pw_uid = s->uid;
	s->pw.pw_gid = s->gid;
	s->pw.pw_dir = s->dir;
	s->pw.pw_shell = s->shell;
}

static void
load_builtin(void)
{
	struct kos_user_slot *s;

	memset(slots, 0, sizeof(slots));
	nslots = 0;

	s = &slots[nslots++];
	s->used = 1;
	strncpy(s->name, "kos", sizeof(s->name) - 1);
	strncpy(s->pass, "kolibri", sizeof(s->pass) - 1);
	strncpy(s->dir, "/hd1/1", sizeof(s->dir) - 1);
	strncpy(s->shell, KOS_PATH_DEFAULT_SHELL, sizeof(s->shell) - 1);
	s->uid = 1000;
	s->gid = 1000;
	slot_to_passwd(s);

	s = &slots[nslots++];
	s->used = 1;
	strncpy(s->name, "root", sizeof(s->name) - 1);
	strncpy(s->pass, "root", sizeof(s->pass) - 1);
	strncpy(s->dir, "/hd1/1", sizeof(s->dir) - 1);
	strncpy(s->shell, KOS_PATH_DEFAULT_SHELL, sizeof(s->shell) - 1);
	s->uid = 0;
	s->gid = 0;
	slot_to_passwd(s);

	loaded = 2;
}

static char *
trim(char *p)
{
	char *e;

	while (*p && isspace((unsigned char)*p))
		p++;
	if (!*p)
		return p;
	e = p + strlen(p) - 1;
	while (e > p && isspace((unsigned char)*e))
		*e-- = '\0';
	return p;
}

static int
parse_users_ini(const char *text)
{
	char linebuf[KOS_PASSWD_MAX_LINE];
	const char *p = text;
	struct kos_user_slot *cur = NULL;
	int count = 0;

	memset(slots, 0, sizeof(slots));
	nslots = 0;

	while (*p) {
		size_t n = 0;
		char *line, *eq;

		while (p[n] && p[n] != '\n' && p[n] != '\r' &&
		    n + 1 < sizeof(linebuf))
			n++;
		memcpy(linebuf, p, n);
		linebuf[n] = '\0';
		p += n;
		if (*p == '\r')
			p++;
		if (*p == '\n')
			p++;

		line = trim(linebuf);
		if (!line[0] || line[0] == ';' || line[0] == '#')
			continue;

		if (line[0] == '[') {
			char *end = strchr(line, ']');
			if (!end || end == line + 1)
				continue;
			*end = '\0';
			if (nslots >= KOS_PASSWD_MAX_USERS)
				break;
			cur = &slots[nslots++];
			cur->used = 1;
			strncpy(cur->name, line + 1, sizeof(cur->name) - 1);
			cur->uid = 1000;
			cur->gid = 1000;
			strncpy(cur->dir, "/hd1/1", sizeof(cur->dir) - 1);
			strncpy(cur->shell, KOS_PATH_DEFAULT_SHELL,
			    sizeof(cur->shell) - 1);
			cur->pass[0] = '\0';
			count++;
			continue;
		}

		if (!cur)
			continue;
		eq = strchr(line, '=');
		if (!eq)
			continue;
		*eq++ = '\0';
		line = trim(line);
		eq = trim(eq);

		if (strcmp(line, "password") == 0 || strcmp(line, "pass") == 0)
			strncpy(cur->pass, eq, sizeof(cur->pass) - 1);
		else if (strcmp(line, "uid") == 0)
			cur->uid = (uid_t)strtoul(eq, NULL, 10);
		else if (strcmp(line, "gid") == 0)
			cur->gid = (gid_t)strtoul(eq, NULL, 10);
		else if (strcmp(line, "home") == 0)
			strncpy(cur->dir, eq, sizeof(cur->dir) - 1);
		else if (strcmp(line, "shell") == 0)
			strncpy(cur->shell, eq, sizeof(cur->shell) - 1);
	}

	{
		int i;
		for (i = 0; i < nslots; i++)
			slot_to_passwd(&slots[i]);
	}
	return count;
}

static int
try_load_file(const char *path)
{
	ksys_file_info_t info;
	ksys_file_status_t st;
	char *buf;
	int n;

	memset(&info, 0, sizeof(info));
	if (_ksys_file_info(path, &info) != 0 || info.size == 0 ||
	    info.size > 64u * 1024)
		return -1;
	buf = malloc((size_t)info.size + 1);
	if (!buf)
		return -1;
	st = _ksys_file_read(path, 0, (uint32_t)info.size, buf);
	if (st.status != 0 && st.status != 6) {
		free(buf);
		return -1;
	}
	buf[info.size] = '\0';
	n = parse_users_ini(buf);
	free(buf);
	if (n <= 0)
		return -1;
	loaded = 1;
	fprintf(stderr, "Kolibri: loaded %d user(s) from %s\n", n, path);
	return 0;
}

static void
ensure_loaded(void)
{
	if (loaded)
		return;
	if (try_load_file(KOS_PATH_DEPLOY_USERS) == 0)
		return;
	if (try_load_file(KOS_PATH_SSH_USERS_INI) == 0)
		return;
	load_builtin();
	fprintf(stderr,
	    "Kolibri: no users.ini found; using built-in TEST accounts "
	    "(replace with %s for release)\n",
	    KOS_PATH_DEPLOY_USERS);
}

struct passwd *
getpwnam(const char *name)
{
	int i;

	ensure_loaded();
	if (!name)
		return NULL;
	for (i = 0; i < nslots; i++) {
		if (slots[i].used && strcmp(slots[i].name, name) == 0)
			return &slots[i].pw;
	}
	return NULL;
}

struct passwd *
getpwuid(uid_t uid)
{
	int i;

	ensure_loaded();
	for (i = 0; i < nslots; i++) {
		if (slots[i].used && slots[i].uid == uid)
			return &slots[i].pw;
	}
	return NULL;
}

const char *
kos_passwd_check(const char *name, const char *password)
{
	struct passwd *pw;

	if (!name || !password)
		return NULL;
	ensure_loaded();
	pw = getpwnam(name);
	if (!pw)
		return NULL;
	/* Empty password field in users.ini means account disabled. */
	if (pw->pw_passwd == NULL || pw->pw_passwd[0] == '\0')
		return NULL;
	if (strcmp(pw->pw_passwd, password) != 0)
		return NULL;
	kos_current_uid = pw->pw_uid;
	kos_current_gid = pw->pw_gid;
	return pw->pw_name;
}

uid_t
getuid(void)
{
	return kos_current_uid;
}

uid_t
geteuid(void)
{
	return kos_current_uid;
}

gid_t
getgid(void)
{
	return kos_current_gid;
}

gid_t
getegid(void)
{
	return kos_current_gid;
}

int
setuid(uid_t uid)
{
	if (!getpwuid(uid))
		return -1;
	kos_current_uid = uid;
	return 0;
}

int
setgid(gid_t gid)
{
	kos_current_gid = gid;
	return 0;
}

int
seteuid(uid_t uid)
{
	return setuid(uid);
}

int
setegid(gid_t gid)
{
	return setgid(gid);
}

void
setpwent(void)
{
}

void
endpwent(void)
{
}

struct passwd *
getpwent(void)
{
	return NULL;
}
