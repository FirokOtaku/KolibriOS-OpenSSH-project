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

/* Planned session backend (P2-2); override at integration if image differs. */
#define KOS_PATH_DEFAULT_SHELL   "/hd1/1/ssh"

#endif /* KOS_POSIX_PATHS_H */