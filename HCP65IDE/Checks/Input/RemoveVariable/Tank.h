#ifndef __TANK_H__
#define __TANK_H__


//A file's header: its size is written to the file.
struct SHeader
{
	int		miMagic;
	int		miSpare;
};


class CTank
{
public:
	int		miSize;
	//How full it is, measured.
	float	mfLevel;
	int		miVolume;
	int		miTicks;
	int		miFlag;
	int		miLast;

	CTank(int iSize);

	void	Fill(int iAmount);
	void	Tick(int iTimes, bool bFlag);
	float	Measure(void);
	int		Next(void);
	int		Size(void);
};


struct SRecord
{
	int		miKind;
	int		miUnused;
};


struct SLink
{
	SLink*	mpsNext;
	int		miUnused;
};


int		Count(int iFrom);
int		WriteHeader(SHeader* psHeader);
int		RecordSize(SRecord* psRecord);
int		LinkSize(SLink* psLink);


#endif // __TANK_H__

