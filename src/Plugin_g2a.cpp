// Portable combat logic is included before the engine namespaces so its standard headers
// are never first-included inside HOOKSPACE.
#include "combat/CombatControllerCore.hpp"
#include "combat/CombatTactics.hpp"
#include "combat/CombatTelemetry.hpp"
#include "diagnostics/SampleStats.hpp"
#include "gameplay/BodyState.hpp"
#include "gameplay/NpcBehavior.hpp"
#include "protocol/ConfigCheck.hpp"
#include "navigation/Follow.hpp"
#include "navigation/RoutePlanner.hpp"
#include "navigation/RouteSupervisor.hpp"
#include "protocol/RequestEnvelope.hpp"
#include "script/ScriptTrace.hpp"
#include "visual/VisualFindings.hpp"
#include <windows.h>
#include <psapi.h>
#include <Union/Hook.h>
#include <ZenGin/zGothicAPI.h>

#ifndef __G2A
#error "ZenGin DevBridge is built for Gothic II: Night of the Raven only."
#endif

#define GOTHIC_NAMESPACE Gothic_II_Addon
HOOKSPACE(Gothic_II_Addon, GetGameVersion() == Engine_G2A);
#include "Plugin.ipp"
#undef GOTHIC_NAMESPACE

HOOKSPACE(Global, true);
