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
	int		Above(CVat* pcOther, CDeepVat* pcDeep);
};


struct SVatSize
{
	int		iWide;
};


class CWideVat : protected SVatSize
{
public:
	int		Wide(void);
};


int VatWide(CWideVat* pcVat);
int VatDepth(CDeepVat* pcVat);
int VatEarly(void);
int VatLate(int iValue);
int VatSum(int iCount, ...);
int VatNext(void);


#endif // __VAT_H__
