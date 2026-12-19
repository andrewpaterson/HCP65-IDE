#include "../Shared/Shared.h"
int FirstA(SShared* psShared) { return SharedCount(psShared) + psShared->msInner.miValue; }
