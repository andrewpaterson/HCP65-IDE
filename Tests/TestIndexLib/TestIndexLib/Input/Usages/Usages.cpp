#include "Usages.h"


void CLamp::Init(void) { mbOn = true; }
void CLamp::Switch(void) { mbOn = !mbOn; }
void CLamp::Switch(bool bOn) { mbOn = bOn; }
bool CLamp::IsOn(void) { return mbOn; }
int CLamp::Glow(void) { return 1; }
int CBrightLamp::Glow(void) { return 2; }
int CRoom::Light(CLamp* pcLamp) { pcLamp->Switch(true); return pcLamp->IsOn() ? pcLamp->Glow() : 0; }
int Count(CLamp* pcLamp) { pcLamp->Switch(); return pcLamp->IsOn() ? 1 : 0; }
