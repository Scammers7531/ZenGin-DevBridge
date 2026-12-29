// Portable combat logic is included before the engine namespaces so its standard headers
// are never first-included inside HOOKSPACE.
#include "combat/AutonomousCombat.hpp"
#include "combat/CombatControllerCore.hpp"
#include "combat/CombatTactics.hpp"
#include "gameplay/BodyState.hpp"
#include "gameplay/EngineHookGuard.hpp"
#include "gameplay/StackRemoval.hpp"
#include "ipc/OperationResults.hpp"
#include "ipc/Publication.hpp"
#include "ipc/WindowsFiles.hpp"
#include "navigation/RoutePlanner.hpp"
#include "navigation/RouteSupervisor.hpp"
#include "navigation/Follow.hpp"
#include "navigation/LocalPlanner.hpp"
#include "navigation/LocalAvoidance.hpp"
#include "navigation/Ledge.hpp"
#include "navigation/NavigationCoordinates.hpp"
#include "script/ParserFrames.hpp"
#include "script/ParserHook.hpp"
#include "script/ScriptTrace.hpp"
#include "visual/VisualFindings.hpp"
#include "visual/ResourceName.hpp"
#include <array>
#include <functional>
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
