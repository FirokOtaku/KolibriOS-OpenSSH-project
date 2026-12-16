#include <string.h>

#include <grp.h>
#include <pwd.h>
#include <unistd.h>

static gid_t kos_supplementary_gid;

struct group *getgrgid(gid_t gid)
{
	static struct group g;

	(void)gid;
	g.gr_name = (char *)"kos";
	g.gr_passwd = (char *)"*";
	g.gr_gid = gid;
	g.gr_mem = NULL;
	return &g;
}

struct group *getgrnam(const char *name)
{
	struct passwd *pw;

	pw = getpwnam(name);
	if (!pw)
		return NULL;
	return getgrgid(pw->pw_gid);
}

void endgrent(void)
{
}

int initgroups(const char *user, gid_t group)
{
	struct passwd *pw;

	pw = getpwnam(user);
	if (!pw)
		return -1;
	(void)setgid(group);
	kos_supplementary_gid = group;
	(void)kos_supplementary_gid;
	return 0;
}
void setgrent(void)
{
}

struct group *getgrent(void)
{
	return NULL;
}
