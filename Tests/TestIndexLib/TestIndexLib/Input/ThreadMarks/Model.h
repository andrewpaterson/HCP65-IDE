#ifndef __MODEL_H__
#define __MODEL_H__
#include "BaseLib/ThreadRole.h"


THREAD_NAME(Edits);


struct SJobs
{
	int		iUnfinished;
};


class CModel
{
public:
	THREAD_ROLE(Edits);
	SJobs	msEdits;

	THREAD_WAITS(Edits);
	void	WaitForEdits(void);
};


#endif // __MODEL_H__

