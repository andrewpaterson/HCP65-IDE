#ifndef __CALLERS_H__
#define __CALLERS_H__


class CShape
{
public:
	void			Init(void);
	virtual int		Area(void);
	int				Sides(void);
	int				Unused(void);
};


class CSquare : public CShape
{
public:
	int		Area(void) override;
	int		Twice(void);
};


class CCanvas
{
public:
	int		Paint(CShape* pcShape);
};


class CPrinter
{
public:
	int		Print(CSquare* pcSquare);
};


int Measure(CShape* pcShape);


#endif // __CALLERS_H__

