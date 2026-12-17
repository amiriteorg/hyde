#pragma once

#include "Modules/ModuleManager.h"

class FHydeModule : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;
};
