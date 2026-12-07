#include "Shape.h"


void CShape::Init(int iX, int iY)
{
	miX = iX;
	miY = iY;
}


void CShape::Draw(void)
{
	//TODO: draw the outline, then fill it.
}


void CShape::Move(int iX, int iY)
{
	//FIXME: a move off the screen isn't clipped.
	miX += iX;
	miY += iY;
	Draw();
}
