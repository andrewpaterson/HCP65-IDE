#ifndef __PANEL_H__
#define __PANEL_H__
#include "Gauge.h"


class CPanel
{
public:
	int		miWidth;

	int		Width(void) { return Framed(miWidth); }
	int		Fit(void) { return Fitted(miWidth); }
};


#endif // __PANEL_H__
