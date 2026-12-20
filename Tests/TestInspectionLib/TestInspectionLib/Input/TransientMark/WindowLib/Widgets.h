#ifndef __WIDGETS_H__
#define __WIDGETS_H__
#include "DataLib/Object.h"


class CComponent : public CObject
{
public:
	void	Class(void) override;
};


class CButton : public CComponent
{
public:
	void	Class(void) override;
	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;
};


class CNamed : public CComponent
{
public:
	void	Class(void) override;
	bool	Save(CObjectWriter* pcFile) override;
	bool	Save(const char* szFileName);
};


class CPanel : public CObject
{
public:
	void	Class(void) override;
};


class CPanelChild : public CPanel
{
public:
	void	Class(void) override;
};


class CSaver : public CComponent
{
public:
	void	Class(void) override;
	bool	Save(CObjectWriter* pcFile) override;
};


class CPicture : public CRecord
{
public:
	void	Class(void) override;
};


class CDrawing : public CRecord
{
public:
	void	Class(void) override;
};


#endif // __WIDGETS_H__
