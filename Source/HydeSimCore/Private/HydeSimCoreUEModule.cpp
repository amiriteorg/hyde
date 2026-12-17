// Unreal Engine 5.9 module registration for HydeSimCore.
// Compiled out cleanly when building standalone via CMake or Xcode iPadOS app.
#if defined(UE_BUILD_DEVELOPMENT) || defined(UE_BUILD_DEBUG) || defined(UE_BUILD_SHIPPING) || defined(WITH_EDITOR)
#include "Modules/ModuleManager.h"
IMPLEMENT_MODULE(FDefaultModuleImpl, HydeSimCore);
#endif
