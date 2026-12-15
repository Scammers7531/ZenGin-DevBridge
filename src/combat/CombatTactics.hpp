// ZenGin DevBridge — przenośna warstwa taktyczna walki (v0.4.5).
//
// Czysta logika bez nagłówków silnika: klasyfikacja ruchów bojowych na fazy ataku,
// pasma dystansu, wybór akcji, wybór i zmiana celu, wykrywanie zakleszczenia oraz
// profile broni i przeciwników. Adapter w Lifecycle.ipp mapuje oCNpc::NPC_FIGHTMOVE_*
// na FightMoveKind i wykonuje wybrane akcje przez istniejące mechanizmy wejścia.
//
// Status: napisany, skompilowany (g++/clang++/MSVC x86 w dev-build), zweryfikowany
// testami jednostkowymi. Zachowanie w Gothic II NIE jest zweryfikowane: mapowanie faz
// i wartości profili to założenia do potwierdzenia (patrz docs/V0.4.5-CLOUD-PLAN.md).

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace devbridge::combat {

// Kategorie ruchów bojowych niezależne od numeracji enum silnika.
enum class FightMoveKind {
    Unknown,
    Idle,
    Locomotion,   // RUN, RUNBACK, TURN, STRAFE, JUMPBACK
    Windup,       // TURNTOHIT, PREHIT, STORMPREHIT
    Strike,       // ATTACK, SIDEATTACK, FRONTATTACK, TRIPLEATTACK, WHIRLATTACK, MASTERATTACK
    ComboWindow,  // COMBOZONE
    Recovery,     // POSTHIT
    Parade,       // PARADE
    Stumble,      // STUMBLE
    Downed,       // ONGROUND, STANDUP
    Wait,         // WAIT, WAIT_LONG, WAIT_EXT, SKIP
};

enum class AttackPhase { None, Windup, Strike, Recovery };

AttackPhase attackPhaseOf(FightMoveKind kind);
// Windup lub Strike: ruch, na który warto reagować obroną.
bool isThreatening(FightMoveKind kind);
// Ruch gracza, podczas którego nie należy zaczynać nowej akcji (poza oknem kombinacji).
bool isBusyMove(FightMoveKind kind);
std::string_view toString(FightMoveKind kind);

enum class DistanceBand { TooClose, InRange, Approach };

// closeFraction: poniżej tej części zasięgu walki cel jest zbyt blisko.
// approachMargin: tolerancja ponad zasięg walki (w silniku istniejący kontroler używa +50).
DistanceBand classifyDistance(float distance, int fightRange, float closeFraction = 0.35f,
                              float approachMargin = 50.0f);

enum class WeaponClass { None, Fist, OneHanded, TwoHanded, Ranged };
enum class EnemyClass { Humanoid, Beast, Other };

// Parametry zależne od broni i przeciwnika. Wartości domyślne są założeniami.
struct TacticalProfile {
    int attackDelayMs = 750;      // przerwa po ataku (wartość legacy)
    int attackRangeMargin = 0;    // dodatkowy zakres wejścia ataku; obrażenia nadal rozstrzyga silnik
    int maxComboSteps = 2;        // maksymalna liczba ataków w jednym łańcuchu
    bool preferDodge = false;     // unik zamiast bloku przy zagrożeniu
    bool strafeUseful = true;     // czy okrążanie ma sens
    int lowHealthThreshold = 0;   // 0 = wyłączone; poniżej tej wartości HP rozważ odwrót
};

TacticalProfile profileFor(WeaponClass weapon, EnemyClass enemy);

struct TacticalOptions {
    bool allowBlock = true;
    bool allowDodge = true;
    bool allowRetreat = true;
    bool allowStrafe = true;
    bool allowCombo = true;
    bool allowCounterattack = true;
    int comboMaxSteps = 2;        // 1..4, ogranicza profile.maxComboSteps
};

enum class Action {
    Wait,
    Approach,
    Attack,
    ComboAttack,
    Counterattack,
    Block,
    Dodge,
    Retreat,
    StrafeLeft,
    StrafeRight,
};

std::string_view toString(Action action);

struct TacticalInput {
    std::uint64_t nowMs = 0;
    float distance = 0.0f;
    int fightRange = 100;
    float threatRange = 0.0f; // Defensive reaction envelope; does not extend the player's attack range.
    bool weaponReady = true;
    FightMoveKind playerMove = FightMoveKind::Idle;
    FightMoveKind targetMove = FightMoveKind::Idle;
    bool targetCanBeParried = true; // Live CanParade eligibility; false is not an attack-type classification.
    int playerHealth = 0;
    bool guardActive = false;
    int comboStep = 0;                // liczba ataków już wykonanych w bieżącym łańcuchu
    int deadlockLevel = 0;            // 0 brak, 1 okrążaj, 2 odwrót
    int strafeSide = 1;               // +1 prawo, -1 lewo; adapter zmienia przy każdym użyciu
    TacticalProfile profile;
    TacticalOptions options;
};

struct Decision {
    Action action = Action::Wait;
    std::string_view reason;
};

// Wybiera akcję. Nie wykonuje żadnych wywołań silnika.
Decision decide(const TacticalInput& in);

// ---- Wybór i zmiana celu ----

struct TargetCandidate {
    std::string id;
    float distance = 0.0f;
    int health = 0;
    bool alive = true;            // żywy i przytomny
    bool targetsPlayer = false;   // czy przeciwnik obiera gracza za wroga
    bool hostileToPlayer = false; // engine hostility, even before an enemy pointer is assigned
    FightMoveKind move = FightMoveKind::Idle;
};

struct TargetSelectionOptions {
    // Keep a live target through small distance-score swings in a moving group. A dead or
    // invalid focus still switches immediately in selectTarget.
    float switchMargin = 400.0f;                 // wymagana wyraźna przewaga, by zmienić żywy cel
    std::uint64_t minMsBetweenSwitches = 2000;
};

struct TargetSelection {
    int index = -1;               // wybrany kandydat; -1 gdy brak żywych
    bool switched = false;        // czy różni się od currentIndex
    std::string_view reason;
};

// Mniejszy wynik = lepszy cel. Zagrażający atakujący gracza jest preferowany.
float targetScore(const TargetCandidate& candidate);

TargetSelection selectTarget(const std::vector<TargetCandidate>& candidates, int currentIndex,
                             std::uint64_t nowMs, std::uint64_t lastSwitchAtMs,
                             const TargetSelectionOptions& options = {});

// Preserve a pending guard only while its current target is still usable.
bool shouldKeepAdaptiveGuard(bool blockAttemptPending, bool focusNeedsImmediateRetarget);
// Upgrade an adaptive defend overlay when ZenGin opens a live native-parade window.
bool shouldPromoteAdaptiveDefendToParade(bool adaptive, bool blockAttemptPending,
    bool liveCanParade, bool queuedDefendOverlay, bool paradeAlreadyLatched);
// Prefer movement over a passive defend overlay when an incoming attack is
// outside the observed guard range and ZenGin has not opened CanParade.
bool shouldDodgeOutsideGuardRange(bool adaptive, bool incomingAttack,
    bool liveCanParade, bool inGuardRange, bool dodgeAllowed);
// StartParadeEffects can also be observed while the opponent is parrying the
// player's attack. Attribute the callback to player defense only when the
// player is in a defensive state and the tracked opponent is not parading.
bool isPlayerParadeEffectAttributableToDefense(bool playerDefendingBefore,
    bool playerParadeMoveBefore, bool playerDefendingAfter, bool playerParadeMoveAfter,
    bool targetParadeMove);
// Match the runtime threat policy: engine hostility OR an explicit enemy link.
bool isAdaptiveThreatToPlayer(bool hostileToPlayer, bool enemyTargetsPlayer);

// ---- Wykrywanie zakleszczenia ----

// Poziomy eskalacji uzupełniają istniejący limit no_progress, nie zastępują go.
class DeadlockDetector {
public:
    explicit DeadlockDetector(std::uint64_t windowMs = 4000) : windowMs_(windowMs) {}
    void reset(std::uint64_t nowMs, int hits, int playerHealth, int targetHealth, float distance);
    // Zwraca bieżący poziom eskalacji (0, 1 lub 2). Poziom rośnie po każdym oknie bez zmian
    // i spada do 0, gdy wykryto postęp (trafienie, zmiana HP lub istotna zmiana dystansu).
    int observe(std::uint64_t nowMs, int hits, int playerHealth, int targetHealth, float distance);
    int level() const { return level_; }

private:
    std::uint64_t windowMs_;
    std::uint64_t windowStartMs_ = 0;
    int hits_ = 0;
    int playerHealth_ = 0;
    int targetHealth_ = 0;
    float distance_ = 0.0f;
    int level_ = 0;
    bool initialized_ = false;
};

}  // namespace devbridge::combat
