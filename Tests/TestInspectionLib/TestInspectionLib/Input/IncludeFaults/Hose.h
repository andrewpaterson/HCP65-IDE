#ifndef __HOSE_H__
#define __HOSE_H__


class CHose
{
public:
	int	miLength;
};


inline int HoseLength(CHose* pcHose)
{
	return pcHose->miLength;
}


#endif // __HOSE_H__
