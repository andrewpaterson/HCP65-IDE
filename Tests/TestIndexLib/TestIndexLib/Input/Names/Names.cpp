#include "Names.h"


CLamp::CLamp(void) { miLevel = LS_Off; }
void CLamp::Set(int iLevel) { miLevel = iLevel; }
void CLamp::Set(const char* szLevel, int iLevel) { miLevel = iLevel + szLevel[0]; }
int CLamp::Get(void) const { return miLevel; }
void CLamp::OnlyHere(void) { int OnlyInside = LAMP_COUNT; Set(OnlyInside); }
int CDeskLamp::Get(int iWhich) { return CLamp::Get() + iWhich; }
void Red::Shine(void) { struct SInside { int Shine; }; SInside sInside; sInside.Shine = 1; }
void Blue::Shine(int iTimes) { Red::Shine(); }
void Red::CBulb::Glow(void) { }
void Blue::CBulb::Glow(void) { Shine(LS_On); }
void Light(CTinyDeskLamp* pcLamp) { pcLamp->Set(Dim(2)); pcLamp->Take(); }
