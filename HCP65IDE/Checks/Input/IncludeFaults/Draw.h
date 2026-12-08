#ifndef __DRAW_H__
#define __DRAW_H__
#include "Circle.h"

void DrawShape(CShape* pcShape);
inline void DrawCircle(CCircle* pcCircle) { DrawShape(pcCircle); }


#endif // __DRAW_H__
