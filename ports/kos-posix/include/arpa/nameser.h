#ifndef ARPA_NAMESER_H
#define ARPA_NAMESER_H

#define NS_PACKETSZ 512
#define NS_MAXDNAME 1025

typedef enum __ns_sect {
	ns_s_qd = 0,
	ns_s_zn = 1,
	ns_s_an = 2,
	ns_s_ns = 3,
	ns_s_ar = 4,
	ns_s_max = 5
} ns_sect;

typedef enum __ns_type {
	ns_t_a = 1,
	ns_t_ns = 2,
	ns_t_cname = 5,
	ns_t_soa = 6,
	ns_t_ptr = 12,
	ns_t_mx = 15,
	ns_t_txt = 16,
	ns_t_aaaa = 28
} ns_type;

typedef enum __ns_class {
	ns_c_in = 1
} ns_class;

#endif