/*
 * P2-2: interactive SSH session -> real KolibriOS /sys/shell.
 *
 * sshd installs the console.obj shim (/sys/lib/console.obj, original saved
 * as /sys/lib/congui.obj), creates shared memory "KOSSSHCON", starts the
 * stock /sys/shell and publishes its PID. The shim inside that shell
 * process sends console output to the shared output ring and reads console
 * input from the shared input ring. Commands are parsed and executed by the
 * unmodified /sys/shell binary.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include <sys/ksys.h>

#include <kos_posix/shellbridge.h>
#include <kos_posix/paths.h>
#include <kos_posix/pipe.h>

#define SHM_NAME        "KOSSSHCON"
#define SHM_MAGIC       0x4B535348u
#define IN_SIZE         4096
#define OUT_SIZE        32768
#define SHM_SIZE        (64 + IN_SIZE + OUT_SIZE)

#define SHIM_SRC_HD     "/hd1/1/conshim"
#define SHIM_SRC_RD     "/rd/1/conshim"
#define CON_LIB         "/sys/lib/console.obj"
#define CON_ORIG        "/sys/lib/congui.obj"

struct kos_con_shm {
	volatile uint32_t magic;
	volatile uint32_t active;
	volatile uint32_t shell_pid;
	volatile uint32_t shell_ready;
	volatile uint32_t shell_exit;
	volatile uint32_t in_eof;
	volatile uint32_t in_head;
	volatile uint32_t in_count;
	volatile uint32_t out_head;
	volatile uint32_t out_count;
	volatile uint32_t owner_pid;
	volatile uint32_t claim_pid;
	uint8_t pad[64 - 48];
	uint8_t in[IN_SIZE];
	uint8_t out[OUT_SIZE];
};

static int shim_installed;
static void msg(int fd, const char *s);

static int
read_whole_file(const char *path, void **buf, uint32_t *len)
{
	ksys_file_info_t info;
	ksys_file_status_t st;
	void *b;

	memset(&info, 0, sizeof(info));
	if (_ksys_file_info(path, &info) != 0 || info.size == 0 ||
	    info.size > 4u * 1024 * 1024)
		return -1;
	b = malloc((size_t)info.size);
	if (!b)
		return -1;
	st = _ksys_file_read(path, 0, (uint32_t)info.size, b);
	if (st.status != 0 && st.status != 6) {
		free(b);
		return -1;
	}
	*buf = b;
	*len = (uint32_t)info.size;
	return 0;
}

static int
write_whole_file(const char *path, const void *buf, uint32_t len)
{
	ksys_file_status_t st;

	if (_ksys_file_create(path).status != 0)
		return -1;
	st = _ksys_file_write(path, 0, len, buf);
	if (st.status != 0)
		return -1;
	return 0;
}

static int
same_file(const char *a, const char *b)
{
	void *ba = NULL, *bb = NULL;
	uint32_t la = 0, lb = 0;
	int r = 0;

	if (read_whole_file(a, &ba, &la) != 0)
		return 0;
	if (read_whole_file(b, &bb, &lb) != 0) {
		free(ba);
		return 0;
	}
	r = (la == lb && memcmp(ba, bb, la) == 0);
	free(ba);
	free(bb);
	return r;
}

/* Install console shim if a shim file is present on the data disk / ramdisk. */
static int
install_shim(void)
{
	const char *src = NULL;
	void *buf = NULL;
	uint32_t len = 0;
	ksys_file_info_t info;

	if (shim_installed)
		return 0;
	memset(&info, 0, sizeof(info));
	if (_ksys_file_info(SHIM_SRC_HD, &info) == 0)
		src = SHIM_SRC_HD;
	else if (_ksys_file_info(SHIM_SRC_RD, &info) == 0)
		src = SHIM_SRC_RD;
	if (!src) {
		/* Maybe already installed earlier. */
		memset(&info, 0, sizeof(info));
		if (_ksys_file_info(CON_ORIG, &info) == 0) {
			shim_installed = 1;
			return 0;
		}
		fprintf(stderr, "Kolibri: console shim not found (%s)\n", SHIM_SRC_HD);
		return -1;
	}
	if (same_file(src, CON_LIB)) {
		shim_installed = 1;
		return 0;
	}
	/* Save original console library once. */
	memset(&info, 0, sizeof(info));
	if (_ksys_file_info(CON_ORIG, &info) != 0) {
		if (read_whole_file(CON_LIB, &buf, &len) != 0) {
			fprintf(stderr, "Kolibri: cannot read %s\n", CON_LIB);
			return -1;
		}
		if (write_whole_file(CON_ORIG, buf, len) != 0) {
			fprintf(stderr, "Kolibri: cannot save %s\n", CON_ORIG);
			free(buf);
			return -1;
		}
		free(buf);
		buf = NULL;
	}
	if (read_whole_file(src, &buf, &len) != 0)
		return -1;
	{
		ksys_file_status_t cst, wst;
		cst = _ksys_file_create(CON_LIB);
		wst = _ksys_file_write(CON_LIB, 0, len, buf);
		if (cst.status != 0 || wst.status != 0) {
			free(buf);
			return -1;
		}
	}
	free(buf);
	if (!same_file(src, CON_LIB)) {
		fprintf(stderr, "Kolibri: shim verify failed\n");
		return -1;
	}

	shim_installed = 1;
	return 0;
}

static int
shell_alive(uint32_t pid)
{
	return pid != 0 && _ksys_get_thread_slot((int)pid) != 0;
}

static void
msg(int fd, const char *s)
{
	if (fd >= 0)
		(void)kos_pipe_write_wait(fd, s, strlen(s));
}

void
kos_shellbridge_interactive(int cin_r, int cout_w, int cerr_w,
    const char *shell_bin)
{
	struct kos_con_shm *shm = NULL;
	char *shm_ptr = NULL;
	char name[32];
	int err, pid, input_done = 0, spins = 0;
	uint8_t tmp[2048];

	if (!shell_bin || !shell_bin[0])
		shell_bin = KOS_PATH_DEFAULT_SHELL;

	if (install_shim() != 0) {
		msg(cout_w, "sshd: console shim for /sys/shell is not installed\r\n");
		return;
	}

	strcpy(name, SHM_NAME);
	err = _ksys_shm_open(name, KSYS_SHM_OPEN_ALWAYS | KSYS_SHM_WRITE, SHM_SIZE,
	    &shm_ptr);

	if (!shm_ptr) {
		fprintf(stderr, "Kolibri: shm_open failed err=%d\n", err);
		msg(cout_w, "sshd: cannot create shell bridge shared memory\r\n");
		return;
	}
	shm = (struct kos_con_shm *)shm_ptr;
	if (shm->magic == SHM_MAGIC && shm->active && shell_alive(shm->shell_pid)) {
		msg(cout_w, "sshd: another interactive /sys/shell session is active\r\n");
		return;
	}
	memset(shm, 0, SHM_SIZE);
	shm->magic = SHM_MAGIC;
	shm->active = 1;

	pid = _ksys_exec(shell_bin, "", 0);
	if (pid <= 0) {
		fprintf(stderr, "Kolibri: exec %s failed (%d)\n", shell_bin, pid);
		msg(cout_w, "sshd: cannot start /sys/shell\r\n");
		shm->active = 0;
		strcpy(name, SHM_NAME);
		_ksys_shm_close(name);
		return;
	}
	shm->shell_pid = (uint32_t)pid;
	shm->claim_pid = (uint32_t)pid;

	{
		int w;
		for (w = 0; w < 300 && !shm->shell_ready && shell_alive((uint32_t)pid); w++)
			_ksys_delay(1);
	}

	for (;;) {
		int progress = 0;
		/* shell output -> SSH */
		while (shm->out_count > 0) {
			uint32_t head = shm->out_head;
			uint32_t n = shm->out_count;
			ssize_t w;
			if (head + n > OUT_SIZE)
				n = OUT_SIZE - head;
			if (n > sizeof(tmp))
				n = sizeof(tmp);
			w = kos_pipe_write(cout_w, shm->out + head, n);
			if (w <= 0)
				break;
			shm->out_head = (head + (uint32_t)w) % OUT_SIZE;
			shm->out_count -= (uint32_t)w;
			progress = 1;
		}

		/* SSH input -> shell */
		if (!input_done) {
			uint32_t space = IN_SIZE - shm->in_count;
			if (space > 0) {
				ssize_t r;
				if (space > sizeof(tmp))
					space = sizeof(tmp);
				r = kos_pipe_read(cin_r, tmp, space);
				if (r > 0) {
					uint32_t k;
					for (k = 0; k < (uint32_t)r; k++) {
						uint32_t tail = (shm->in_head + shm->in_count) % IN_SIZE;
						shm->in[tail] = tmp[k];
						shm->in_count++;
					}
					progress = 1;
				} else if (r == 0) {
					input_done = 1;
					shm->in_eof = 1;
				}
			}
		}

		if (shm->shell_exit || !shell_alive((uint32_t)pid)) {
			/* drain remaining output */
			int tries = 0;
			while (shm->out_count > 0 && tries++ < 200) {
				uint32_t head = shm->out_head;
				uint32_t n = shm->out_count;
				ssize_t w;
				if (head + n > OUT_SIZE)
					n = OUT_SIZE - head;
				w = kos_pipe_write(cout_w, shm->out + head, n);
				if (w <= 0) {
					_ksys_delay(1);
					continue;
				}
				shm->out_head = (head + (uint32_t)w) % OUT_SIZE;
				shm->out_count -= (uint32_t)w;
			}
			break;
		}

		if (input_done && shell_alive((uint32_t)pid)) {
			/* client disconnected: ask shell to exit (key 0 = console closed) */
			if (shm->in_count == 0) {
				uint32_t tail = (shm->in_head + shm->in_count) % IN_SIZE;
				shm->in[tail] = 0;
				shm->in_count++;
			}
			if (++spins > 300) {
				_ksys_kill_by_pid((uint32_t)pid);
				break;
			}
		}

		if (!progress)
			_ksys_delay(1);
	}

	fprintf(stderr, "Kolibri: bridge loop end alive=%d input_done=%d spins=%d out_count=%u in_count=%u\n",
	    shell_alive((uint32_t)pid), input_done, spins, shm->out_count, shm->in_count);
	if (shell_alive((uint32_t)pid))
		_ksys_kill_by_pid((uint32_t)pid);
	fprintf(stderr, "Kolibri: /sys/shell pid=%d session ended (ready=%u exit=%u)\n",
	    pid, shm->shell_ready, shm->shell_exit);
	shm->active = 0;
	shm->claim_pid = 0;
	strcpy(name, SHM_NAME);
	_ksys_shm_close(name);
}
