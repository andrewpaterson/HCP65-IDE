#include "Model.h"


void CModel::WaitForEdits(void)
{
	THREAD_ON(Window);
	msEdits.iUnfinished = 0;
}

