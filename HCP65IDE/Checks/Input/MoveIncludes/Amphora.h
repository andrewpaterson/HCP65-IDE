#ifndef __AMPHORA_H__
#define __AMPHORA_H__
#include "Cork.h"
#include "Urn.h"


class CAmphora : public CUrn
{
public:
	CCork	mcCork;

	int		Carry(const char* szLabel);
	int		Sealed(void);
	CAmphora*	Twin(void);
	int		Wide(void) { return CORK_WIDE; }
};


#endif // __AMPHORA_H__
