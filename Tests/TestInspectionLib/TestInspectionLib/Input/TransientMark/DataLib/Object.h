#ifndef __OBJECT_H__
#define __OBJECT_H__


class CObjectWriter;
class CObjectReader;


class CObject
{
public:
	void			Transient(void);
	virtual void	Class(void);
	virtual bool	Save(CObjectWriter* pcFile);
	virtual bool	Load(CObjectReader* pcFile);
};


class CRecord : public CObject
{
public:
	void	Class(void) override;
	bool	Save(CObjectWriter* pcFile) override;
};


#endif // __OBJECT_H__
