#include <langinfo.h>

char *
nl_langinfo(int item)
{
	(void)item;
	return "UTF-8";
}