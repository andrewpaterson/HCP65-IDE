#include "Pool.h"


void CChunkPool::Init(int iSize)
{
	mpvChunks = 0;
	muiUsed = 0;
	miSize = iSize;
	miLast = 0;
}


int UsePlain(CPlain* pcPlain, CListNode<int>* pcNode)
{
	return pcPlain->miValue + pcNode->mValue;
}

