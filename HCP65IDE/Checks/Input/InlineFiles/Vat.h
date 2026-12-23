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


class CKeg
{
public:
	int			miFull;

	int			Fill(int iBy);
	virtual int	Kind(int iBy);
	int			Filled(void);
	int			KindOf(void);
};


class CDeepKeg : public CKeg
{
public:
	int		Fill(void);
	int		Kind(int iBy) override;
	int		Use(void);
};


int KegFilled(CDeepKeg* pcKeg, CKeg* pcOther);


class CJar
{
public:
	int		miLeft;

	int		Left(void);
	int		LeftOver(void);
	int		Pour(int iBy);
	int		Poured(void);
};


extern int	giJarStep;


int JarPour(void);
int JarStep(void);
int JarSteps(int giJarStep);


//Its & is the vat it holds, not its own address.
class CVatHolder
{
public:
	CVat*	mpcVat;

	CVat*	operator & (void);
};


int VatOpen(CVat* pcVat);
int VatOpens(CVatHolder cHolder, CVat cVat);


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
