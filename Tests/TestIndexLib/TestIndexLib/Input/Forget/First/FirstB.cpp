#include "../Shared/Shared.h"
int FirstB(SShared* psShared) { return SharedCount(psShared) - psShared->msInner.miValue; }
