#include "Circle.h"


int CCircle::Area(void) { return miRadius * miRadius * 3; }
void CCircle::Grow(void) { miRadius++; }
