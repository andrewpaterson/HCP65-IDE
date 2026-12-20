#include "WindowLib/Widgets.h"


void CComponent::Class(void)
{
	Transient();
	CObject::Class();
}


void CButton::Class(void)
{
	CComponent::Class();
}


bool CButton::Save(CObjectWriter* pcFile)
{
	return false;
}


bool CButton::Load(CObjectReader* pcFile)
{
	return false;
}


void CNamed::Class(void)
{
	CComponent::Class();
}


bool CNamed::Save(CObjectWriter* pcFile)
{
	return false;
}


bool CNamed::Save(const char* szFileName)
{
	return false;
}


void CPanel::Class(void)
{
	CObject::Class();
}


void CPanelChild::Class(void)
{
	CPanel::Class();
}


void CSaver::Class(void)
{
	CComponent::Class();
}


bool CSaver::Save(CObjectWriter* pcFile)
{
	return pcFile != 0;
}


void CPicture::Class(void)
{
	CRecord::Class();
}


//noinspection TransientMark: a database object, saved with the drawing it is in.
void CDrawing::Class(void)
{
	CRecord::Class();
}
