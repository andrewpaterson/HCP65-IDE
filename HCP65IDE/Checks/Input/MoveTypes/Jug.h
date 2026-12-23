#ifndef __JUG_H__
#define __JUG_H__
#include "Flask.h"


class CJug : public CFlask
{
public:
	//How it is held.
	enum EHeld
	{
		EH_Handle,
		EH_Neck,
	};

	typedef int	TGrip;

	EHeld	meHeld;

	EHeld	Held(EHeld eOther);
	TGrip	Grip(void) { return miNeck; }
};


#endif // __JUG_H__
