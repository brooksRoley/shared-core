#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "PlayerEntity.h"
#include "SynergyEngine.h"
#include "Court.h"

class GameManager {
public:
    GameManager() = default;

    void SpawnPlayer(int id, std::string name, float speed, float shooting);
    // Full-stat spawn used by the autochess client: includes team (for
    // franchise synergies) and defense so home units carry real stats.
    void SpawnUnit(int id, std::string name, std::string team,
                   float speed, float shooting, float defense);
    // Load the ghost opponent board (JSON array of units, or an object with a
    // "units" array). Replaces the hardcoded bot opponents on the next
    // StartRound(). Pass "[]" / bad JSON to fall back to default bots.
    void SetAwayTeamJSON(std::string jsonData);
    // Tag a spawned home unit as a bench hero (roster role "bench_hero") so
    // the escalation in Court::AttemptShot can fire for it.
    void SetBenchHero(int playerId, float ppgMean, float ppgStddev);
    // Read-only view of the live court (tests, tooling)
    const Court& GetCourt() const { return court; }
    void SetPlayerPlay(int playerId, int actionTypeInt, float targetX, float targetY);
    void TickSimulation(float deltaTime);

    // Fixed-timestep driver for a render loop. Adds frameSeconds to a pending
    // counter and runs TickSimulation(kStepSeconds) once per whole step owed,
    // carrying the remainder to the next call, so the same game time gives the
    // same result at any frame rate. Pending time is capped at
    // kMaxPendingSeconds (a backgrounded tab must not owe thousands of steps);
    // the excess is dropped. Returns the number of steps run.
    // The web game and its server replay step at 1/60 s (roundRef.js), so a
    // fight driven here is not the same fight as theirs.
    static constexpr float kStepSeconds = 1.0f / 30.0f;
    static constexpr float kMaxPendingSeconds = 0.25f;
    int AdvanceSimulation(float frameSeconds);
    std::string GetGameStateJSON();
    // Start a fight with the current roster. The fight plays on copies, so
    // the roster keeps its base stats and roster changes made during a fight
    // apply from the next StartRound.
    void StartRound();
    // Seed the court's RNG before StartRound so a fight is a pure function of
    // (engine build, seed, boards): the same inputs replay the same game.
    // 0 means unpredictable.
    void SetSeed(uint32_t seed) { court.Reseed(seed); }
    void LoadRosterJSON(std::string jsonData);
    void SetPlayerCoordinates(int playerId, float offX, float offY, float defX, float defY);
    void RemovePlayer(int playerId);

    // seriesState: 0=NORMAL, 1=ELIMINATION_GAME, 2=CLOSEOUT_GAME, 3=GAME_7
    // seriesTeam:  0=home, 1=away, -1=none. missingStars: count of OUT star cards.
    void SetSeriesContext(int seriesState, int seriesTeam, int missingStars);

    // Run a full game simulation. Returns JSON: {homeScore, awayScore, simTicks, synergies}
    // seed: RNG seed for determinism. ticks: number of simulation steps to run.
    std::string SimulateGame(uint32_t seed, int ticks);

    // Apply a home court advantage: boosts shooting and speed for home team players.
    void SetHomeCourtBonus(float shootingBonus, float speedBonus);

private:
    struct AwayUnitDef {
        int id = 0;
        std::string name = "Ghost";
        float speed = 45.0f;
        float shooting = 45.0f;
        float defense = 45.0f;
        float gridX = 2.0f; // planning-grid coords (0-4), mirrored to right half
        float gridY = 2.0f;
        bool  isBenchHero = false;
        float ppgMean = 0.0f;
        float ppgStddev = 0.0f;
    };

    static Vector2D PlanningToCourt(float gridX, float gridY, float towardHoop);

    std::map<int, std::shared_ptr<PlayerEntity>> activeRoster;
    std::vector<AwayUnitDef> pendingAwayTeam;
    SynergyEngine synergyEngine;
    Court court;
    double pendingSeconds = 0.0; // owed to AdvanceSimulation; StartRound clears it

    std::vector<std::shared_ptr<PlayerEntity>> GetActiveFloorPlayers();
    // Put a copy of each roster player on the court as the home team, with
    // this round's synergy buffs applied. `place` gives his opening position.
    // Copies, because the roster outlives the fight: buffs, the home-court
    // bonus, velocity and positions must not carry into the next one.
    template <typename Place> void FieldHomeTeam(Place place);
    void SpawnBotOpponents();
};
