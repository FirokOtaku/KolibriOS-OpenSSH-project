/*
 * startsshd — KolibriOS 上启动 OpenSSH sshd 的小启动器（P3-1）。
 * 在 guest 里通过 Run 运行 /hd1/1/startsshd 即可；它以
 *   sshd -f /hd1/1/sshd_config -E /hd1/1/sshdlog.txt -e
 * 启动 /hd1/1/sshd。不用 -d，保证断开后继续接受新连接。
 * 状态写入 /hd1/1/startsshd.st，便于宿主机用 mtools 核对。
 */
#include <stdio.h>
#include <string.h>
#include <sys/ksys.h>

static void write_status(const char *msg)
{
	(void)_ksys_file_write("/hd1/1/startsshd.st", 0,
	    (uint32_t)strlen(msg), msg);
}

int main(void)
{
	int st;
	char buf[192];
	static const char args[] =
	    "-f /hd1/1/sshd_config -E /hd1/1/sshdlog.txt -e";

	write_status("startsshd: begin\n");
	printf("startsshd: exec /hd1/1/sshd %s\n", args);
	fflush(stdout);

	st = _ksys_exec("/hd1/1/sshd", args, 0);
	snprintf(buf, sizeof(buf), "startsshd: exec status=%d\n", st);
	printf("%s", buf);
	fflush(stdout);
	write_status(buf);

	_ksys_delay(300);
	return 0;
}
