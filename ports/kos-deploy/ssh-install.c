/*
 * ssh-install — KolibriOS OpenSSH online installer (MENUET02).
 *
 * KolibriOS has no bash/curl. This small binary downloads chosen
 * components over HTTP (default http://10.0.2.2:8088/) into /hd1/1/
 * (fallback /rd/1/), using the kos-posix TCP stack.
 *
 * Usage (guest SHELL / Run):
 *   /rd/1/ssh-install
 *   /rd/1/ssh-install http://10.0.2.2:8088/
 *   /rd/1/ssh-install http://10.0.2.2:8088/ 3
 *     (3 = both client and server; skips the interactive menu)
 *
 * Menu:
 *   1 — client only (ssh, ssh_config)
 *   2 — server only (sshd, startsshd, conshim, sshd_config, users.ini.example)
 *   3 — client + server
 *   0 — quit
 *
 * Host keys are NOT downloaded (private). Generate on the host and copy
 * separately, or use an already-deployed data disk.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/ksys.h>
#include <unistd.h>

#define DEFAULT_BASE "http://10.0.2.2:8088/"
#define MAX_URL 256
#define MAX_PATH 128
#define RECV_CHUNK 4096

static char install_dir[64] = "/hd1/1/";
static char base_url[MAX_URL];

static int
file_exists(const char *path)
{
	ksys_file_info_t info;
	memset(&info, 0, sizeof(info));
	return _ksys_file_info(path, &info) == 0 && info.size > 0;
}

static void
pick_install_dir(void)
{
	ksys_file_info_t info;
	memset(&info, 0, sizeof(info));
	/* Prefer data disk; fall back to ramdisk. */
	if (_ksys_file_info("/hd1/1", &info) == 0) {
		strncpy(install_dir, "/hd1/1/", sizeof(install_dir) - 1);
		return;
	}
	strncpy(install_dir, "/rd/1/", sizeof(install_dir) - 1);
}

static int
parse_url(const char *url, char *host, size_t hostlen, uint16_t *port,
    char *path, size_t pathlen)
{
	const char *p, *slash;
	char *colon;
	unsigned b0, b1, b2, b3;

	if (strncmp(url, "http://", 7) != 0)
		return -1;
	p = url + 7;
	slash = strchr(p, '/');
	if (!slash)
		return -1;
	if ((size_t)(slash - p) >= hostlen)
		return -1;
	memcpy(host, p, (size_t)(slash - p));
	host[slash - p] = '\0';
	strncpy(path, slash, pathlen - 1);
	path[pathlen - 1] = '\0';
	*port = 80;
	colon = strchr(host, ':');
	if (colon) {
		*colon = '\0';
		*port = (uint16_t)atoi(colon + 1);
	}
	/* Only dotted IPv4 — Kolibri has no DNS in this installer. */
	if (sscanf(host, "%u.%u.%u.%u", &b0, &b1, &b2, &b3) != 4)
		return -1;
	(void)b0; (void)b1; (void)b2; (void)b3;
	return 0;
}

static int
http_get_to_file(const char *url, const char *out_path)
{
	char host[64], path[MAX_PATH], req[512], buf[RECV_CHUNK];
	uint16_t port;
	struct sockaddr_in addr;
	struct in_addr ina;
	int fd = -1, hdr_done = 0, status = 0;
	ssize_t n;
	uint64_t written = 0;
	char *body;
	size_t body_len;
	ksys_file_status_t st;

	printf("GET %s -> %s\n", url, out_path);
	fflush(stdout);

	if (parse_url(url, host, sizeof(host), &port, path, sizeof(path)) != 0) {
		printf("bad url (need http://a.b.c.d[:port]/path)\n");
		return -1;
	}
	if (inet_pton(AF_INET, host, &ina) != 1) {
		printf("bad host ip\n");
		return -1;
	}

	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	addr.sin_addr = ina;

	fd = socket(AF_INET, SOCK_STREAM, 0);
	if (fd < 0) {
		printf("socket failed\n");
		return -1;
	}
	if (connect(fd, (struct sockaddr *)&addr, KOS_SOCKADDR_IN_LEN) < 0) {
		printf("connect failed\n");
		close(fd);
		return -1;
	}

	snprintf(req, sizeof(req),
	    "GET %s HTTP/1.0\r\nHost: %s\r\nConnection: close\r\n\r\n",
	    path, host);
	if (send(fd, req, strlen(req), 0) < 0) {
		printf("send failed\n");
		close(fd);
		return -1;
	}

	/* Accumulate header+body in one growable buffer for small files. */
	body = NULL;
	body_len = 0;
	for (;;) {
		n = recv(fd, buf, sizeof(buf), 0);
		if (n < 0)
			continue;
		if (n == 0)
			break;
		{
			char *nb = realloc(body, body_len + (size_t)n + 1);
			if (!nb) {
				free(body);
				close(fd);
				printf("oom\n");
				return -1;
			}
			body = nb;
			memcpy(body + body_len, buf, (size_t)n);
			body_len += (size_t)n;
			body[body_len] = '\0';
		}
		if (!hdr_done && body_len > 16) {
			char *sep = strstr(body, "\r\n\r\n");
			if (sep) {
				hdr_done = 1;
				if (sscanf(body, "HTTP/%*s %d", &status) != 1)
					status = 0;
			}
		}
		/* Cap at 8 MiB */
		if (body_len > 8u * 1024 * 1024)
			break;
	}
	close(fd);

	if (!hdr_done || status != 200) {
		printf("HTTP status %d (need 200)\n", status);
		free(body);
		return -1;
	}
	{
		char *sep = strstr(body, "\r\n\r\n");
		char *data;
		size_t dlen;
		if (!sep) {
			free(body);
			return -1;
		}
		data = sep + 4;
		dlen = body_len - (size_t)(data - body);
		if (_ksys_file_create(out_path).status != 0) {
			printf("cannot create %s\n", out_path);
			free(body);
			return -1;
		}
		st = _ksys_file_write(out_path, 0, (uint32_t)dlen, data);
		if (st.status != 0) {
			printf("write failed status=%u\n", st.status);
			free(body);
			return -1;
		}
		written = dlen;
	}
	free(body);
	printf("OK %llu bytes\n", (unsigned long long)written);
	return 0;
}

static int
download_one(const char *name)
{
	char url[MAX_URL], out[MAX_PATH];

	snprintf(url, sizeof(url), "%s%s", base_url, name);
	snprintf(out, sizeof(out), "%s%s", install_dir, name);
	return http_get_to_file(url, out);
}

static int
install_client(void)
{
	int rc = 0;
	rc |= download_one("ssh");
	rc |= download_one("ssh_config");
	return rc;
}

static int
install_server(void)
{
	int rc = 0;
	rc |= download_one("sshd");
	rc |= download_one("startsshd");
	rc |= download_one("conshim");
	rc |= download_one("sshd_config");
	/* Example users file — user must edit passwords. Do not overwrite
	 * an existing users.ini (may hold real credentials). */
	{
		char path[MAX_PATH];
		snprintf(path, sizeof(path), "%susers.ini", install_dir);
		if (!file_exists(path)) {
			rc |= download_one("users.ini.example");
			/* Also save as users.ini.example path already; copy name */
			printf("NOTE: edit %susers.ini.example then rename to users.ini\n",
			    install_dir);
		} else {
			printf("keep existing %s\n", path);
		}
	}
	printf("NOTE: host keys (ssh_host_*) are NOT downloaded.\n");
	printf("      Copy them onto %s before startsshd.\n", install_dir);
	return rc;
}

static int
read_choice(void)
{
	char line[32];
	int n;

	printf("\nKolibriOS OpenSSH installer\n");
	printf("  base: %s\n", base_url);
	printf("  dest: %s\n", install_dir);
	printf("  1) client only\n");
	printf("  2) server only\n");
	printf("  3) client + server\n");
	printf("  0) quit\n");
	printf("choice> ");
	fflush(stdout);
	if (!fgets(line, sizeof(line), stdin))
		return 0;
	n = atoi(line);
	return n;
}

int
main(int argc, char **argv)
{
	int choice = -1;
	int rc = 0;

	pick_install_dir();
	strncpy(base_url, DEFAULT_BASE, sizeof(base_url) - 1);

	if (argc >= 2 && argv[1] && argv[1][0]) {
		strncpy(base_url, argv[1], sizeof(base_url) - 1);
		/* ensure trailing slash */
		{
			size_t n = strlen(base_url);
			if (n > 0 && base_url[n - 1] != '/' && n + 1 < sizeof(base_url)) {
				base_url[n] = '/';
				base_url[n + 1] = '\0';
			}
		}
	}
	if (argc >= 3 && argv[2])
		choice = atoi(argv[2]);

	/* MENUET may pass a single parameter string via argv-like area;
	 * also accept params glued in argv[0] path — keep simple for Run box. */

	if (choice < 0)
		choice = read_choice();

	switch (choice) {
	case 1:
		rc = install_client();
		break;
	case 2:
		rc = install_server();
		break;
	case 3:
		rc = install_client();
		rc |= install_server();
		break;
	default:
		printf("quit\n");
		return 0;
	}

	printf(rc == 0 ? "install done\n" : "install finished with errors\n");
	_ksys_delay(200);
	return rc == 0 ? 0 : 1;
}
