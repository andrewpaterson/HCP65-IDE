#define SHARED_WIDE
#include "../Shared/Shared.h"
long SecondA(SShared* psShared) { return psShared->mlWide + psShared->msInner.miValue; }
