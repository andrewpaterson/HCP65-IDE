#ifndef __VAT_H__
#define __VAT_H__


class CVat
{
private:
	int		miRaw;

protected:
	int		miSeen;

public:
	void	Init(int iRaw);
	int		Raw(void);
	int		Seen(void);
	int		Beyond(CVat* pcOther);
};


class CDeepVat : public CVat
{
public:
	int		Depth(void);
};


int VatDepth(CDeepVat* pcVat);
int VatEarly(void);
int VatLate(int iValue);
int VatSum(int iCount, ...);
int VatNext(void);


#endif // __VAT_H__
