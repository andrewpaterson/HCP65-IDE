#include "DataLib/Object.h"


void CObject::Transient(void)
{
}


void CObject::Class(void)
{
}


bool CObject::Save(CObjectWriter* pcFile)
{
	return true;
}


bool CObject::Load(CObjectReader* pcFile)
{
	return true;
}


void CRecord::Class(void)
{
	CObject::Class();
}


bool CRecord::Save(CObjectWriter* pcFile)
{
	return false;
}
