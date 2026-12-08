#ifndef __HELPERS_H__
#define __HELPERS_H__


#define HELPERS_SIZE	4


int Twice(int i)
{
	return i * 2;
}


inline int Thrice(int i)
{
	return i * 3;
}


static int Half(int i)
{
	return i / 2;
}


template<class M>
M Square(M m)
{
	return m * m;
}


class CHelper
{
public:
	int Get(void) { return 1; }
	int Put(void);
};


int CHelper::Put(void)
{
	return 2;
}


#endif // __HELPERS_H__

