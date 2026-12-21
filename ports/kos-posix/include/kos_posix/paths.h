/*
 * KolibriOS OpenSSH configuration paths (FAT / ramdisk layout).
 * Host keys, sshd_config, and user tables live under this tree.
 */
#ifndef KOS_POSIX_PATHS_H
#define KOS_POSIX_PATHS_H

/* Writable config root (align with asm ssh known_hosts: /sys/settings/). */
#define KOS_PATH_SSH_ROOT        "/sys/settings/ssh/"
#define KOS_PATH_SSH_CONFIG      KOS_PATH_SSH_ROOT "sshd_config"
#define KOS_PATH_SSH_HOST_KEYS   KOS_PATH_SSH_ROOT "hostkeys/"
#define KOS_PATH_SSH_USERS_INI   KOS_PATH_SSH_ROOT "users.ini"
#define KOS_PATH_SSH_AUTHKEYS    KOS_PATH_SSH_ROOT "authorized_keys"

/* Preferred persistent install location (QEMU data disk). */
#define KOS_PATH_DEPLOY_DIR      "/hd1/1/"
#define KOS_PATH_DEPLOY_USERS    KOS_PATH_DEPLOY_DIR "users.ini"
#define KOS_PATH_DEPLOY_AUTHKEYS KOS_PATH_DEPLOY_DIR "authorized_keys"

/* Fallback when data disk is absent (RAM disk; lost on reboot). */
#define KOS_PATH_RD_DIR          "/rd/1/"

/*
 * Session backend shell binary on the current en_US image is /sys/shell
 * (ramdisk SHELL 0.8.4). There is no /sys/cmd. Stock /sys/shell uses
 * console.obj and cannot export stdio to SSH; interactive sessions host
 * the same Shell command set on pipes (kos_nativeshell). Builtin "shell"
 * still launches the GUI /sys/shell binary.
 */
#define KOS_PATH_DEFAULT_SHELL   "/sys/shell"

#endif /* KOS_POSIX_PATHS_H */
