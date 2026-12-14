#ifndef __BASES_H__
#define __BASES_H__


template<class M>
class CTemplateBase
{
public:
	M*		Split(char c);
};


class CPlainBase
{
public:
	int		Count(void);
	int		Shared(void);
};


class CDerived : public CTemplateBase<CDerived>, public CPlainBase
{
public:
	int		Shared(void);
};


class CGrandchild : public CDerived
{
};


#endif // __BASES_H__
