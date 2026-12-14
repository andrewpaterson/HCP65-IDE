#ifndef __POOL_H__
#define __POOL_H__


//Chunks of one size kept for reuse.
class CChunkPool
{
protected:
	void*		mpvChunks;
	unsigned	muiUsed;
	int			miSize, miLast;

public:
	void	Init(int iSize);
};


//A node of a list
//by hand.
template<class M>
class CListNode
{
public:
	CListNode*	mpcNext;
	M			mValue;
};


class CPlain
{
public:
	int		miValue;
};


#endif // __POOL_H__

