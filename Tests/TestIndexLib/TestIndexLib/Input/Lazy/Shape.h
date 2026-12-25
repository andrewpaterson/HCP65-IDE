#ifndef __SHAPE_H__
#define __SHAPE_H__


#define SHAPE_SIDES(i)	((i) + SHAPE_EXTRA)
#define SHAPE_EXTRA		1


enum EShape { SHAPE_ROUND, SHAPE_FLAT };


class CShape
{
protected:
	int		miWidth;

public:
	virtual int		Area(void) { return miWidth * SHAPE_SIDES(2); }
	void			Init(int iWidth) { miWidth = iWidth; }
	void			Init(EShape eShape) { miWidth = (eShape == SHAPE_FLAT) ? 1 : 2; }
	int				Width(void);
};


class CRound : public CShape
{
public:
	int		Area(void) { return CShape::Area() + 1; }
};


inline int CShape::Width(void)
{
	return miWidth;
}


#endif // __SHAPE_H__

