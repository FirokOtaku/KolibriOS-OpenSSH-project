/*
 * Stub getrrsetbyname for KolibriOS (no DNS resolver yet).
 * Types match OpenSSH openbsd-compat/getrrsetbyname.h when !HAVE_GETRRSETBYNAME.
 */
#include <stdlib.h>

#define ERRSET_NODATA 5

struct rdatainfo {
	unsigned int rdi_length;
	unsigned char *rdi_data;
};

struct rrsetinfo {
	unsigned int rri_flags;
	unsigned int rri_rdclass;
	unsigned int rri_rdtype;
	unsigned int rri_ttl;
	unsigned int rri_nrdatas;
	unsigned int rri_nsigs;
	char *rri_name;
	struct rdatainfo *rri_rdatas;
	struct rdatainfo *rri_sigs;
};

int
getrrsetbyname(const char *hostname, unsigned int rdclass,
    unsigned int rdtype, unsigned int flags, struct rrsetinfo **res)
{
	(void)hostname;
	(void)rdclass;
	(void)rdtype;
	(void)flags;
	if (res != NULL)
		*res = NULL;
	return ERRSET_NODATA;
}

void
freerrset(struct rrsetinfo *rrset)
{
	unsigned int i;

	if (rrset == NULL)
		return;
	if (rrset->rri_rdatas != NULL) {
		for (i = 0; i < rrset->rri_nrdatas; i++)
			free(rrset->rri_rdatas[i].rdi_data);
		free(rrset->rri_rdatas);
	}
	if (rrset->rri_sigs != NULL) {
		for (i = 0; i < rrset->rri_nsigs; i++)
			free(rrset->rri_sigs[i].rdi_data);
		free(rrset->rri_sigs);
	}
	free(rrset->rri_name);
	free(rrset);
}