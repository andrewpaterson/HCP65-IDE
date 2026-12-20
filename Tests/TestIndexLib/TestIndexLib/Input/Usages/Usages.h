#ifndef __USAGES_H__
#define __USAGES_H__


class CLamp
{
protected:
	bool	mbOn;

public:
	void		Init(void);
	void		Switch(void);
	void		Switch(bool bOn);
	bool		IsOn(void);
	virtual int	Glow(void);
};


class CBrightLamp : public CLamp
{
public:
	int		Glow(void) override;
};


class CRoom
{
public:
	int		Light(CLamp* pcLamp);
};


int Count(CLamp* pcLamp);


#endif // __USAGES_H__

