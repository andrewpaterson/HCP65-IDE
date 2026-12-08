#include "Model.h"


THREAD_ON(Edits);
int UseModel(CModel* pcModel)
{
	return pcModel->msEdits.iUnfinished;
}

