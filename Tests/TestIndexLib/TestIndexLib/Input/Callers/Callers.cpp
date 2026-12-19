#include "Callers.h"


void CShape::Init(void) { }
int CShape::Area(void) { return Sides(); }
int CShape::Sides(void) { return 4; }
int CShape::Unused(void) { return 0; }
int CSquare::Area(void) { return 1; }
int CSquare::Twice(void) { return Area() * 2; }
int CCanvas::Paint(CShape* pcShape) { pcShape->Init(); return pcShape->Area() + pcShape->Sides(); }
int CPrinter::Print(CSquare* pcSquare) { return pcSquare->Sides() + pcSquare->Twice(); }
int Measure(CShape* pcShape) { return pcShape->Unused(); }

