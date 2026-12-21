/*
 * ssh-uninstall — remove KolibriOS OpenSSH files installed under /hd1/1/
 * (or /rd/1/).
 *
 * Usage:
 *   /hd1/1/ssh-uninstall
 *   /hd1/1/ssh-uninstall 1     (client)
 *   /hd1/1/ssh-uninstall 2     (server)
 *   /hd1/1/ssh-uninstall 3     (both)
 *   /hd1/1/ssh-uninstall 3 1   (both + delete data: users.ini, authorized_keys,
 *                               host keys, logs, pid)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ksys.h>

static char install_dir[64] = "/hd1/1/";

static void
pick_dir(void)
{
	ksys_file_info_t info;
	memset(&info, 0, sizeof(info));
	if (_ksys_file_info("/hd1/1/sshd", &info) == 0 ||
	    _ksys_file_info("/hd1/1/ssh", &info) == 0) {
		strncpy(install_dir, "/hd1/1/", sizeof(install_dir) - 1);
		return;
	}
	if (_ksys_file_info("/rd/1/sshd", &info) == 0 ||
	    _ksys_file_info("/rd/1/ssh", &info) == 0) {
		strncpy(install_dir, "/rd/1/", sizeof(install_dir) - 1);
		return;
	}
	strncpy(install_dir, "/hd1/1/", sizeof(install_dir) - 1);
}

static void
rm(const char *name)
{
	char path[128];
	int st;

	snprintf(path, sizeof(path), "%s%s", install_dir, name);
	st = _ksys_file_delete(path);
	printf("%s: %s\n", path, st == 0 ? "deleted" : "skip/missing");
}

static void
uninstall_client(void)
{
	rm("ssh");
	rm("ssh_config");
	rm("id_kos");
	rm("known_hosts");
}

static void
uninstall_server(void)
{
	rm("sshd");
	rm("startsshd");
	rm("conshim");
	rm("sshd_config");
	rm("sshd.pid");
	rm("sshdlog.txt");
	rm("startsshd.st");
}

static void
uninstall_data(void)
{
	rm("users.ini");
	rm("users.ini.example");
	rm("authorized_keys");
	rm("ssh_host_ed25519_key");
	rm("ssh_host_ed25519_key.pub");
	rm("ssh_host_rsa_key");
	rm("ssh_host_rsa_key.pub");
}

static int
read_choice(int *wipe_data)
{
	char line[32];

	*wipe_data = 0;
	printf("\nKolibriOS OpenSSH uninstaller\n");
	printf("  dir: %s\n", install_dir);
	printf("  1) remove client\n");
	printf("  2) remove server\n");
	printf("  3) remove client + server\n");
	printf("  0) quit\n");
	printf("choice> ");
	fflush(stdout);
	if (!fgets(line, sizeof(line), stdin))
		return 0;
	{
		int c = atoi(line);
		printf("also delete data (users.ini, keys, authorized_keys)? [y/N]> ");
		fflush(stdout);
		if (fgets(line, sizeof(line), stdin) &&
		    (line[0] == 'y' || line[0] == 'Y'))
			*wipe_data = 1;
		return c;
	}
}

int
main(int argc, char **argv)
{
	int choice = -1, wipe = 0;

	pick_dir();
	if (argc >= 2 && argv[1])
		choice = atoi(argv[1]);
	if (argc >= 3 && argv[2])
		wipe = atoi(argv[2]) ? 1 : 0;

	if (choice < 0)
		choice = read_choice(&wipe);

	switch (choice) {
	case 1:
		uninstall_client();
		break;
	case 2:
		uninstall_server();
		break;
	case 3:
		uninstall_client();
		uninstall_server();
		break;
	default:
		printf("quit\n");
		return 0;
	}
	if (wipe)
		uninstall_data();
	/* Always offer removing the uninstaller itself last — leave it. */
	printf("done (ssh-uninstall left in place; delete manually if desired)\n");
	_ksys_delay(200);
	return 0;
}
