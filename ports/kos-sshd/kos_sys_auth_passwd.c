/*
 * OpenSSH CUSTOM_SYS_AUTH_PASSWD for KolibriOS (P2-1).
 */
#include "includes.h"

#include <sys/types.h>
#include <string.h>
#include <pwd.h>

#include "packet.h"
#include "sshbuf.h"
#include "log.h"
#include "misc.h"
#include "servconf.h"
#include "hostfile.h"
#include "auth.h"

#ifdef CUSTOM_SYS_AUTH_PASSWD

extern ServerOptions options;

int
sys_auth_passwd(struct ssh *ssh, const char *password)
{
	Authctxt *authctxt = ssh->authctxt;
	struct passwd *pw;
	const char *ok;

	if (authctxt == NULL || password == NULL)
		return 0;
	pw = authctxt->pw;
	if (pw == NULL || pw->pw_name == NULL)
		return 0;

	if (*password == '\0' && options.permit_empty_passwd &&
	    (pw->pw_passwd == NULL || pw->pw_passwd[0] == '\0'))
		return 1;

	ok = kos_passwd_check(pw->pw_name, password);
	if (ok == NULL) {
		debug("Kolibri password check failed for user %s", pw->pw_name);
		return 0;
	}
	debug("Kolibri password check ok for user %s", ok);
	return 1;
}

#endif /* CUSTOM_SYS_AUTH_PASSWD */
