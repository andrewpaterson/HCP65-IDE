#ifndef __GRID_H__
#define __GRID_H__


template<class M>
class CGrid
{
public:
	M	mCount;

	void	Init(void) { mCount = 0; }
	int		NumElements(void) { return (int)mCount; }
};


#endif // __GRID_H__
