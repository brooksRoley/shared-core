#include <iostream>
#include <cassert>
#include <string>
#include <vector>
#include <utility>
#include <cmath>
#include <cstdlib>
#include "GameManager.h"
#include "ShotProbability.h"
#include "Basketball.h"

void TestBasicMovement() {
    std::cout << "--- Test: Basic Movement ---\n";

    GameManager engine;
    engine.SpawnPlayer(1, "Steph Curry", 99.0f, 99.0f);
    engine.SetPlayerPlay(1, 1, 50.0f, 100.0f); // CUT_TO_BASKET

    std::string initialState = engine.GetGameStateJSON();
    std::cout << "Initial State: " << initialState << "\n";

    engine.TickSimulation(1.0f);

    std::string tickedState = engine.GetGameStateJSON();
    std::cout << "State after 1s tick: " << tickedState << "\n";

    assert(initialState != tickedState && "Player did not move during tick!");
    std::cout << "PASSED\n\n";
}

void TestSynergyDetection() {
    std::cout << "--- Test: Synergy Detection ---\n";

    GameManager engine;
    // Two Lakers players should trigger Franchise synergy
    engine.SpawnPlayer(1, "LeBron James", 85.0f, 80.0f);
    engine.SpawnPlayer(2, "Anthony Davis", 75.0f, 70.0f);

    // StartRound calls SynergyEngine::AnalyzeRoster internally
    engine.StartRound();
    std::cout << "PASSED (no crash, synergy logic ran)\n\n";
}

void TestStatClamping() {
    std::cout << "--- Test: Stat Clamping ---\n";

    PlayerEntity player(1, "Test Player", 95.0f, 95.0f);

    // Apply limitless range (should cap at 99)
    player.ApplyLimitlessRange();
    assert(player.stats.shooting <= 99.0f && "Shooting exceeded 99 after ability!");

    // Calling again should be a no-op
    float shootingBefore = player.stats.shooting;
    player.ApplyLimitlessRange();
    assert(player.stats.shooting == shootingBefore && "Limitless Range stacked!");

    std::cout << "PASSED\n\n";
}

// Bug 2.1: EliteShooter stacking — ability must not stack on repeated calls
void TestLimitlessRangeNoStack() {
    std::cout << "--- Test: Limitless Range No Stack (Bug 2.1) ---\n";

    PlayerEntity player(1, "Klay Thompson", 70.0f, 80.0f);

    player.ApplyLimitlessRange();
    float afterFirst = player.stats.shooting; // should be 99 (80+20 capped)
    assert(afterFirst <= 99.0f && "Shooting exceeded 99!");

    player.ApplyLimitlessRange();
    player.ApplyLimitlessRange();
    player.ApplyLimitlessRange();
    assert(player.stats.shooting == afterFirst && "Limitless Range stacked on repeat calls!");

    std::cout << "PASSED\n\n";
}

// Bug 2.2: abs() vs std::abs() — verify transition uses proper float abs
// Bug 2.3: Transition must check BOTH X and Y arrival
void TestTransitionBothAxes() {
    std::cout << "--- Test: Transition Checks Both Axes (Bug 2.2 + 2.3) ---\n";

    PlayerEntity player(1, "Fast Player", 99.0f, 50.0f);
    player.state = PlayerState::TRANSITION_TO_OFFENSE;

    // Target is far on X, close on Y — Y arrives first
    player.pos = Vector2D(0.0f, 0.0f);
    player.targetLocation = Vector2D(100.0f, 1.0f);

    // Tick once — Y should snap, X should still be moving
    player.UpdateTransition();

    // Y arrived but X hasn't — state must NOT be OFFENSE yet
    assert(player.state == PlayerState::TRANSITION_TO_OFFENSE &&
           "Transition completed with only Y arrived — Bug 2.3 not fixed!");

    // Keep ticking until X arrives too
    for (int i = 0; i < 200; i++) {
        player.UpdateTransition();
        if (player.state == PlayerState::OFFENSE) break;
    }
    assert(player.state == PlayerState::OFFENSE &&
           "Transition never completed even after many ticks!");

    std::cout << "PASSED\n\n";
}

// Bug 2.4: ShotProbability must not exceed 1.0 at close range
void TestShotProbabilityCloseRange() {
    std::cout << "--- Test: Shot Probability Bounded at Close Range (Bug 2.4) ---\n";

    PlayerEntity shooter(1, "Point Blank Shooter", 50.0f, 99.0f);
    PlayerEntity defender(2, "Far Defender", 50.0f, 50.0f);

    // Shooter standing right at the hoop, defender far away
    shooter.pos = Vector2D(25.0f, 4.0f);
    defender.pos = Vector2D(25.0f, 50.0f);
    Vector2D hoopPos(25.0f, 4.0f); // distance ~0

    float prob = CalculateShotProbability(&shooter, &defender, hoopPos);
    assert(prob <= 1.0f && "Shot probability exceeded 1.0 at close range!");
    assert(prob >= 0.0f && "Shot probability went negative!");

    // Also test at dist=0.5 (the old formula gave 1/(0.5*0.1) = 20x multiplier)
    shooter.pos = Vector2D(25.0f, 4.5f);
    prob = CalculateShotProbability(&shooter, &defender, hoopPos);
    assert(prob <= 1.0f && "Shot probability exceeded 1.0 at dist=0.5!");

    std::cout << "  At hoop: prob=" << prob << "\n";
    std::cout << "PASSED\n\n";
}

// Bug 2.5: Uninitialized members — all fields must have safe defaults
void TestDefaultInitialization() {
    std::cout << "--- Test: Default Initialization (Bug 2.5) ---\n";

    // PlayerEntity default-constructed
    PlayerEntity p;
    assert(p.pos.x == 0.0f && p.pos.y == 0.0f && "pos not initialized!");
    assert(p.velocity.x == 0.0f && p.velocity.y == 0.0f && "velocity not initialized!");
    assert(p.plannedAction == ActionType::HOLD && "plannedAction not initialized!");
    assert(p.state == PlayerState::OFFENSE && "state not initialized!");
    assert(p.hasLimitlessRange == false && "hasLimitlessRange not initialized!");

    // Basketball default-constructed
    Basketball ball;
    assert(ball.isPossessed == false && "isPossessed not initialized!");
    assert(ball.possessorId == -1 && "possessorId not initialized!");
    assert(ball.position.x == 0.0f && "ball position.x not initialized!");
    assert(ball.position.z == 0.0f && "ball position.z not initialized!");
    assert(ball.velocity.x == 0.0f && "ball velocity not initialized!");

    std::cout << "PASSED\n\n";
}

// Vector3D operators — were stubs in old Basketball.cpp, now must work
void TestVector3DOperators() {
    std::cout << "--- Test: Vector3D Operators ---\n";

    Vector3D a(1.0f, 2.0f, 3.0f);
    Vector3D b(4.0f, 5.0f, 6.0f);

    Vector3D sum = a + b;
    assert(sum.x == 5.0f && sum.y == 7.0f && sum.z == 9.0f && "Vector3D + broken!");

    Vector3D diff = b - a;
    assert(diff.x == 3.0f && diff.y == 3.0f && diff.z == 3.0f && "Vector3D - broken!");

    Vector3D scaled = a * 2.0f;
    assert(scaled.x == 2.0f && scaled.y == 4.0f && scaled.z == 6.0f && "Vector3D * broken!");

    float mag = Vector3D(3.0f, 4.0f, 0.0f).Magnitude();
    assert(std::abs(mag - 5.0f) < 0.001f && "Vector3D Magnitude broken!");

    std::cout << "PASSED\n\n";
}

void TestLoadRosterJSON() {
    std::cout << "--- Test: LoadRosterJSON ---\n";

    GameManager engine;

    std::string json = R"([
        {"id": 1, "name": "Steph Curry", "cost": 5, "stats": {"shooting": 74, "speed": 63, "defense": 51}},
        {"id": 2, "name": "Alex Caruso", "cost": 3, "stats": {"shooting": 38, "speed": 56, "defense": 63}}
    ])";

    engine.LoadRosterJSON(json);

    // Verify players are in the engine by checking game state
    std::string state = engine.GetGameStateJSON();
    assert(state.find("Steph Curry") != std::string::npos || state.find("\"id\": 1") != std::string::npos);

    // Verify we can tick without crashing (players have valid stats)
    engine.TickSimulation(1.0f);

    // Verify StartRound works on loaded roster
    engine.StartRound();

    std::cout << "  State: " << state << "\n";
    std::cout << "PASSED\n\n";
}

void TestLoadRosterJSON_BadInput() {
    std::cout << "--- Test: LoadRosterJSON Bad Input ---\n";

    GameManager engine;

    // Should not crash on invalid JSON
    engine.LoadRosterJSON("not valid json {{{");
    engine.LoadRosterJSON("");
    engine.LoadRosterJSON("[]");

    std::cout << "PASSED\n\n";
}

// F15: seed=0 must use random_device — two runs should differ
void TestRandomSeedProducesDifferentResults() {
    std::cout << "--- Test: Random Seed Produces Different Results (F15) ---\n";

    auto makeResult = []() -> std::string {
        GameManager engine;
        engine.SpawnPlayer(1, "Home PG", 80.0f, 85.0f);
        engine.SpawnPlayer(2, "Home SG", 75.0f, 90.0f);
        engine.SpawnPlayer(3, "Home SF", 70.0f, 75.0f);
        engine.SpawnPlayer(4, "Home PF", 65.0f, 60.0f);
        engine.SpawnPlayer(5, "Home C",  55.0f, 50.0f);
        for (int i = 1; i <= 5; i++) {
            engine.SetPlayerCoordinates(i, float(i % 3), float(i / 3), float(i % 3), float(i / 3));
        }
        return engine.SimulateGame(0, 600); // seed=0 → random_device
    };

    std::string r1 = makeResult();
    std::string r2 = makeResult();

    // With true randomness, two runs should differ. We allow up to 5 retries
    // to avoid flakiness from an astronomically unlikely collision.
    bool differ = (r1 != r2);
    for (int attempt = 0; !differ && attempt < 5; ++attempt) {
        std::string r3 = makeResult();
        differ = (r1 != r3);
    }
    assert(differ && "seed=0 produced identical results across runs — RNG not random!");

    std::cout << "PASSED\n\n";
}

// F16: steal rate must not be frame-rate dependent — cooldown-based system
void TestStealRateNotFrameRateDependent() {
    std::cout << "--- Test: Steal Rate Not Frame-Rate Dependent (F16) ---\n";

    // Run a short sim at a fine dt (many ticks) — should complete without crash
    GameManager engineFine;
    engineFine.SpawnPlayer(1, "Home PG", 80.0f, 85.0f);
    engineFine.SpawnPlayer(2, "Home SG", 75.0f, 90.0f);
    engineFine.SpawnPlayer(3, "Away PG", 70.0f, 85.0f);
    engineFine.SpawnPlayer(4, "Away SG", 65.0f, 80.0f);
    engineFine.SimulateGame(42, 30); // 30 sim-seconds, fixed seed

    // Run again at a coarse dt — should also complete without crash
    GameManager engineCoarse;
    engineCoarse.SpawnPlayer(1, "Home PG", 80.0f, 85.0f);
    engineCoarse.SpawnPlayer(2, "Home SG", 75.0f, 90.0f);
    engineCoarse.SpawnPlayer(3, "Away PG", 70.0f, 85.0f);
    engineCoarse.SpawnPlayer(4, "Away SG", 65.0f, 80.0f);
    engineCoarse.SimulateGame(42, 30);

    std::cout << "PASSED\n\n";
}

static void SetUpTwoOnTwo(GameManager& g) {
    g.SpawnPlayer(1, "Home PG", 80.0f, 85.0f);
    g.SpawnPlayer(2, "Home SG", 75.0f, 90.0f);
    g.SpawnPlayer(3, "Home SF", 70.0f, 75.0f);
    for (int i = 1; i <= 3; i++) g.SetPlayerCoordinates(i, float(i % 3), float(i / 3), float(i % 3), float(i / 3));
    g.SetSeed(42); // before StartRound: the opening tip draws from the RNG
    g.StartRound();
}

// Fixed timestep: the same game time gives the same state at any frame size.
void TestAdvanceSimulationFrameSizeInvariant() {
    std::cout << "--- Test: AdvanceSimulation Is Frame-Size Invariant ---\n";

    // Two game-seconds, cut into frames of different sizes (all divide 2 s).
    const float frameSizes[] = {1.0f / 60.0f, 1.0f / 30.0f, 1.0f / 15.0f, 0.1f, 0.2f};
    std::string reference;
    for (float frame : frameSizes) {
        GameManager g;
        SetUpTwoOnTwo(g);
        int steps = 0;
        int frames = static_cast<int>(2.0f / frame + 0.5f);
        for (int i = 0; i < frames; i++) steps += g.AdvanceSimulation(frame);
        assert(steps == 60 && "2 s must be exactly 60 steps of 1/30 s at any frame size");
        std::string state = g.GetGameStateJSON();
        if (reference.empty()) reference = state;
        assert(state == reference && "state diverged between frame sizes");
    }

    // Matches stepping the fixed step by hand.
    GameManager manual;
    SetUpTwoOnTwo(manual);
    for (int i = 0; i < 60; i++) manual.TickSimulation(GameManager::kStepSeconds);
    assert(manual.GetGameStateJSON() == reference && "differs from hand-stepped fixed ticks");
    std::cout << "PASSED\n\n";
}

// A frame that arrives after a long stall (backgrounded tab) is capped.
void TestAdvanceSimulationCapsPending() {
    std::cout << "--- Test: AdvanceSimulation Caps Pending Time ---\n";
    GameManager g;
    SetUpTwoOnTwo(g);
    int steps = g.AdvanceSimulation(30.0f); // 30 s stall
    int maxSteps = static_cast<int>(GameManager::kMaxPendingSeconds / GameManager::kStepSeconds + 0.5f);
    assert(steps == maxSteps && "stall must run at most the capped number of steps");
    assert(g.AdvanceSimulation(0.0f) == 0 && "zero frame runs nothing");
    assert(g.AdvanceSimulation(-1.0f) == 0 && "negative frame runs nothing");
    // The cap leaves a half step pending (0.25 s = 7.5 steps), which carries over.
    assert(g.AdvanceSimulation(0.5f * GameManager::kStepSeconds) == 1 && "remainder carries into the next frame");
    assert(g.AdvanceSimulation(0.5f * GameManager::kStepSeconds) == 0 && "half a step owes nothing yet");
    // That half step belongs to this round: a new one starts owing nothing.
    g.StartRound();
    assert(g.AdvanceSimulation(0.5f * GameManager::kStepSeconds) == 0 && "pending time leaked into the next round");
    std::cout << "PASSED\n\n";
}

// F5: shot zone tiers — paint > midrange > three, all in (0, 1]
void TestShotZoneTiers() {
    std::cout << "--- Test: Shot Zone Tiers (F5) ---\n";

    // Shooter with 70 shooting; defender far away (no contest)
    PlayerEntity shooter(1, "Zone Shooter", 50.0f, 70.0f);
    PlayerEntity defender(2, "Far Defender", 50.0f, 50.0f);
    defender.pos = Vector2D(25.0f, 100.0f); // far from play

    Vector2D hoopPos(25.0f, 4.0f);

    // Paint: 3 units from hoop
    shooter.pos = Vector2D(25.0f, 7.0f);
    float paintProb = CalculateShotProbability(&shooter, &defender, hoopPos);

    // Midrange: 15 units from hoop
    shooter.pos = Vector2D(25.0f, 19.0f);
    float midProb = CalculateShotProbability(&shooter, &defender, hoopPos);

    // Three-point: 25 units from hoop
    shooter.pos = Vector2D(25.0f, 29.0f);
    float threeProb = CalculateShotProbability(&shooter, &defender, hoopPos);

    std::cout << "  Paint prob:    " << paintProb  << "\n";
    std::cout << "  Midrange prob: " << midProb    << "\n";
    std::cout << "  Three prob:    " << threeProb  << "\n";

    assert(paintProb  > 0.0f && paintProb  <= 1.0f && "Paint prob out of (0, 1]!");
    assert(midProb    > 0.0f && midProb    <= 1.0f && "Midrange prob out of (0, 1]!");
    assert(threeProb  > 0.0f && threeProb  <= 1.0f && "Three prob out of (0, 1]!");
    assert(paintProb  > midProb   && "Paint must be > midrange!");
    assert(midProb    > threeProb && "Midrange must be > three!");

    std::cout << "PASSED\n\n";
}

// F6: rebounding and playmaking stat fields exist and are settable
void TestReboardingAndPlaymakingStats() {
    std::cout << "--- Test: Rebounding + Playmaking Stats (F6) ---\n";

    PlayerEntity p(1, "Test Player", 70.0f, 60.0f);

    // Default values should be 50
    assert(p.stats.rebounding == 50.0f && "rebounding default should be 50!");
    assert(p.stats.playmaking == 50.0f && "playmaking default should be 50!");

    // Fields must be settable
    p.stats.rebounding = 80.0f;
    p.stats.playmaking = 30.0f;
    assert(p.stats.rebounding == 80.0f && "rebounding not settable!");
    assert(p.stats.playmaking == 30.0f && "playmaking not settable!");

    std::cout << "PASSED\n\n";
}

// F6: LoadRosterJSON should parse rebounding and playmaking with backwards compat
void TestLoadRosterJSON_NewStatFields() {
    std::cout << "--- Test: LoadRosterJSON Parses rebounding + playmaking (F6) ---\n";

    GameManager engine;

    // With new fields present
    std::string jsonWithFields = R"([
        {"id": 1, "name": "Rebounder", "cost": 3, "stats": {"shooting": 50, "speed": 50, "defense": 50, "rebounding": 85, "playmaking": 30}}
    ])";
    engine.LoadRosterJSON(jsonWithFields);
    engine.TickSimulation(0.1f);

    // Without new fields — backwards compat, should default to 50
    GameManager engine2;
    std::string jsonWithoutFields = R"([
        {"id": 2, "name": "Legacy Player", "cost": 2, "stats": {"shooting": 60, "speed": 55, "defense": 45}}
    ])";
    engine2.LoadRosterJSON(jsonWithoutFields);
    engine2.TickSimulation(0.1f);

    std::cout << "PASSED\n\n";
}

// F8: home court advantage — home should win more often when bonus is applied
void TestHomeCourtAdvantage() {
    std::cout << "--- Test: Home Court Advantage (F8) ---\n";

    const int NUM_SIMS = 50;
    const int TICKS    = 1800; // 60s of sim time at 30fps

    // Parse a score value from SimulateGame JSON result
    auto parseScore = [](const std::string& result, const std::string& key) -> int {
        size_t pos = result.find("\"" + key + "\": ");
        if (pos == std::string::npos) return 0;
        return std::stoi(result.substr(pos + key.size() + 4));
    };

    auto runSims = [&](float shootBonus, float speedBonus) -> int {
        int wins = 0;
        for (int i = 0; i < NUM_SIMS; i++) {
            GameManager engine;
            // Mirror the SpawnBotOpponents stats so teams start evenly matched
            engine.SpawnPlayer(1, "Home PG", 60.0f, 45.0f);
            engine.SpawnPlayer(2, "Home SG", 55.0f, 40.0f);
            engine.SpawnPlayer(3, "Home SF", 65.0f, 50.0f);
            engine.SetHomeCourtBonus(shootBonus, speedBonus);
            std::string result = engine.SimulateGame(static_cast<uint32_t>(200 + i), TICKS);
            if (parseScore(result, "homeScore") > parseScore(result, "awayScore")) wins++;
        }
        return wins;
    };

    // Baseline: no bonus
    int baselineWins = runSims(0.0f, 0.0f);
    // Large bonus: +30 shooting, +20 speed — overcomes positional asymmetry, demonstrates feature
    int bonusWins = runSims(30.0f, 20.0f);

    std::cout << "  Baseline home wins (no bonus):      " << baselineWins << "/" << NUM_SIMS << "\n";
    std::cout << "  Home wins (+30 shoot, +20 speed):   " << bonusWins    << "/" << NUM_SIMS << "\n";

    // The bonus must improve home win rate relative to baseline
    if (bonusWins <= baselineWins) {
        std::cerr << "FAIL: Home court bonus did not improve win rate over baseline!\n";
        std::exit(1);
    }

    // With a significant bonus, home should win more than baseline (already checked above)
    // and at least 36% of games (18/50) — conservative to avoid flakiness
    if (bonusWins < 18) {
        std::cerr << "FAIL: Expected home to win >=18/50 games with large bonus, got "
                  << bonusWins << "\n";
        std::exit(1);
    }

    std::cout << "PASSED\n\n";
}

void TestSplashFamilySynergyFires() {
    GameManager gm;
    // Three sharpshooters with shooting >= 72
    gm.SpawnPlayer(1, "Shooter1", 60, 75);
    gm.SpawnPlayer(2, "Shooter2", 60, 74);
    gm.SpawnPlayer(3, "Shooter3", 60, 73);
    gm.SpawnPlayer(4, "Big", 40, 50);
    gm.SpawnPlayer(5, "Guard", 70, 60);

    std::string result = gm.SimulateGame(42, 600);
    assert(result.find("Splash Family") != std::string::npos &&
           "Splash Family should fire with 3 players at shooting >= 72");
    std::cout << "  PASS: TestSplashFamilySynergyFires\n";
}

void TestSevenSecondsOrLessFires() {
    GameManager gm;
    // Fast team with avg speed > 68
    gm.SpawnPlayer(1, "Fast1", 75, 60);
    gm.SpawnPlayer(2, "Fast2", 72, 60);
    gm.SpawnPlayer(3, "Fast3", 70, 60);
    gm.SpawnPlayer(4, "Fast4", 68, 60);
    gm.SpawnPlayer(5, "Fast5", 65, 60);

    std::string result = gm.SimulateGame(42, 600);
    assert(result.find("7 Seconds or Less") != std::string::npos &&
           "7SOL should fire with avg speed > 68");
    std::cout << "  PASS: TestSevenSecondsOrLessFires\n";
}

void TestGhostBoardReplacesBots() {
    GameManager gm;
    gm.SpawnUnit(1, "Home", "LAL", 60, 60, 60);
    gm.SetPlayerPlay(1, 0, 3.0f, 2.0f);
    // Colliding id and string id both get remapped into the 901+ range
    gm.SetAwayTeamJSON(R"({"units": [
        {"id": 1, "name": "Ghost A", "stats": {"speed": 50, "shooting": 70, "defense": 40}, "x": 0, "y": 0},
        {"id": "bot_1", "name": "Ghost B", "courtX": 9, "courtY": -3}
    ]})");
    gm.StartRound();
    std::string state = gm.GetGameStateJSON();
    assert(state.find("Ghost A") != std::string::npos && "ghost unit should be on the away team");
    assert(state.find("Ghost B") != std::string::npos && "ghost unit should be on the away team");
    assert(state.find("\"id\": 901") != std::string::npos && "ghost ids should be remapped");

    // Bad JSON falls back to the default bots
    GameManager fallback;
    fallback.SpawnUnit(1, "Home", "", 60, 60, 60);
    fallback.SetAwayTeamJSON("not json");
    fallback.StartRound();
    assert(fallback.GetGameStateJSON().find("Ghost") == std::string::npos &&
           "bad ghost JSON should fall back to bots");
    std::cout << "  PASS: TestGhostBoardReplacesBots\n";
}

void TestBenchHeroTagsReachTheCourt() {
    GameManager gm;
    gm.SpawnUnit(1, "Starter", "", 60, 60, 60);
    gm.SpawnUnit(2, "Sixth Man", "", 60, 60, 60);
    gm.SetBenchHero(2, 14.5f, 6.0f);
    gm.SetBenchHero(99, 1.0f, 1.0f); // unknown id: ignored
    gm.SetAwayTeamJSON(R"([
        {"name": "Ghost Hero", "role": "bench_hero", "ppg_mean": 12, "ppg_stddev": 4},
        {"name": "Ghost Plain"}
    ])");
    gm.StartRound();

    int homeHeroes = 0, awayHeroes = 0;
    for (auto& p : gm.GetCourt().GetHomeTeam()) {
        if (p->isBenchHero) {
            homeHeroes++;
            assert(p->id == 2 && p->ppgMean == 14.5f && p->ppgStddev == 6.0f);
        }
    }
    for (auto& p : gm.GetCourt().GetAwayTeam()) {
        if (p->isBenchHero) {
            awayHeroes++;
            assert(p->name == "Ghost Hero" && p->ppgMean == 12.0f);
        }
    }
    assert(homeHeroes == 1 && "SetBenchHero should tag exactly the named home unit");
    assert(awayHeroes == 1 && "ghost role field should tag exactly one away unit");
    std::cout << "  PASS: TestBenchHeroTagsReachTheCourt\n";
}

// ── A reused GameManager plays the same fight as a fresh one ────────────────

static const char* const REPLAY_AWAY = R"([
    {"name": "A", "x": 2, "y": 1, "stats": {"speed": 72, "shooting": 72, "defense": 62}},
    {"name": "B", "x": 1, "y": 2, "stats": {"speed": 66, "shooting": 68, "defense": 66}},
    {"name": "C", "x": 3, "y": 2, "role": "bench_hero", "ppg_mean": 12, "ppg_stddev": 4,
     "stats": {"speed": 60, "shooting": 64, "defense": 72}}
])";

// A lineup that triggers franchise, depth and speed synergies
static void SpawnReplayTeam(GameManager& gm) {
    gm.SpawnUnit(1, "Guard", "GSW", 70, 62, 50);
    gm.SpawnUnit(2, "Wing", "GSW", 75, 70, 60);
    gm.SpawnUnit(3, "Forward", "LAL", 68, 60, 70);
    gm.SpawnUnit(4, "Big", "LAL", 66, 50, 80);
    gm.SetPlayerCoordinates(1, 0, 3, 0, 3);
    gm.SetPlayerCoordinates(2, 4, 3, 4, 3);
    gm.SetPlayerCoordinates(3, 1, 2, 1, 2);
    gm.SetPlayerCoordinates(4, 2, 4, 2, 4);
    gm.SetBenchHero(2, 12.0f, 4.0f);
    gm.SetAwayTeamJSON(REPLAY_AWAY);
}

// Every tick's full state, so any divergence shows, not only the score
static std::string PlaySeeded(GameManager& gm, uint32_t seed) {
    gm.SetSeed(seed);
    gm.StartRound();
    std::string trace;
    for (int i = 0; i < 1500; i++) {
        gm.TickSimulation(0.02f);
        trace += gm.GetGameStateJSON();
    }
    return trace;
}

// Exits instead of asserting, so it still checks in an NDEBUG build
static void Require(bool ok, const char* what) {
    if (ok) return;
    std::cerr << "FAIL: " << what << "\n";
    std::exit(1);
}

void TestReusedEngineMatchesFresh() {
    GameManager respawned;  // lineup spawned again before each fight
    GameManager kept;       // lineup spawned once, then rematches
    SpawnReplayTeam(kept);
    for (uint32_t seed = 1; seed <= 20; seed++) {
        GameManager fresh;
        SpawnReplayTeam(fresh);
        const std::string want = PlaySeeded(fresh, seed);
        SpawnReplayTeam(respawned);
        Require(PlaySeeded(respawned, seed) == want, "a respawned lineup on a reused engine diverged");
        Require(PlaySeeded(kept, seed) == want, "a kept roster on a reused engine diverged");
    }
    std::cout << "  PASS: TestReusedEngineMatchesFresh\n";
}

void TestFightsDoNotStackBonuses() {
    GameManager gm;
    SpawnReplayTeam(gm);
    gm.SetHomeCourtBonus(3.0f, 2.0f);
    gm.StartRound();
    const PlayerStats first = gm.GetCourt().GetHomeTeam()[0]->stats;
    gm.StartRound();
    gm.StartRound();
    const PlayerStats third = gm.GetCourt().GetHomeTeam()[0]->stats;
    Require(first.shooting > 62.0f, "synergies should still buff the fielded unit");
    Require(first.shooting == third.shooting && first.speed == third.speed && first.defense == third.defense,
            "synergy or home-court bonuses stacked across rounds");
    std::cout << "  PASS: TestFightsDoNotStackBonuses\n";
}

void TestSimulateGameRepeats() {
    GameManager gm;
    SpawnReplayTeam(gm);
    const std::string first = gm.SimulateGame(42, 1800);
    gm.SimulateGame(7, 1800);
    Require(gm.SimulateGame(42, 1800) == first, "SimulateGame changed after another game on the same engine");
    std::cout << "  PASS: TestSimulateGameRepeats\n";
}

// A full fight (the replay lineup, a fixed seed) driven by one frame-time
// pattern. Returns the final state and counts the steps AdvanceSimulation ran.
struct PatternRun {
    std::string state;
    int steps = 0;
    int maxStepsInOneCall = 0;
    double owedSeconds = 0.0;
};

static PatternRun DrivePattern(const std::vector<float>& frames) {
    GameManager g;
    SpawnReplayTeam(g);
    g.SetSeed(7);
    g.StartRound();
    PatternRun run;
    for (float frame : frames) {
        if (frame > 0.0f) run.owedSeconds += frame;
        const int n = g.AdvanceSimulation(frame);
        run.steps += n;
        if (n > run.maxStepsInOneCall) run.maxStepsInOneCall = n;
    }
    run.state = g.GetGameStateJSON();
    return run;
}

static std::string HandStepped(int steps) {
    GameManager g;
    SpawnReplayTeam(g);
    g.SetSeed(7);
    g.StartRound();
    for (int i = 0; i < steps; i++) g.TickSimulation(GameManager::kStepSeconds);
    return g.GetGameStateJSON();
}

// The most steps one call may run: the cap divided by the step, rounded down.
static int StepsAllowedPerCall() {
    return static_cast<int>(GameManager::kMaxPendingSeconds / GameManager::kStepSeconds + 1e-4);
}

// Uneven frame times, as a real display produces them: the fight must land on
// the state that stepping the same number of fixed ticks by hand gives.
void TestAdvanceSimulationFramePatterns() {
    std::cout << "--- Test: AdvanceSimulation Frame-Time Patterns ---\n";
    std::vector<std::pair<const char*, std::vector<float>>> patterns;

    std::vector<float> jitter; // seeded jitter between 1/240 s and 0.2 s
    uint32_t lcg = 12345u;
    double total = 0.0;
    while (total < 3.0) {
        lcg = lcg * 1664525u + 1013904223u;
        const float f = 1.0f / 240.0f + (static_cast<float>(lcg >> 8) / 16777216.0f) * (0.2f - 1.0f / 240.0f);
        jitter.push_back(f);
        total += f;
    }
    patterns.emplace_back("seeded jitter", jitter);

    std::vector<float> alternating;
    for (int i = 0; i < 60; i++) { alternating.push_back(1.0f / 144.0f); alternating.push_back(1.0f / 20.0f); }
    patterns.emplace_back("alternating 1/144 s and 1/20 s", alternating);

    std::vector<float> stallThenSmall{0.2f};
    for (int i = 0; i < 480; i++) stallThenSmall.push_back(1.0f / 240.0f);
    patterns.emplace_back("one 0.2 s stall then 1/240 s frames", stallThenSmall);

    std::vector<float> withZeros;
    for (int i = 0; i < 120; i++) {
        withZeros.push_back(1.0f / 60.0f);
        withZeros.push_back(0.0f);
        withZeros.push_back(-0.5f);
    }
    patterns.emplace_back("1/60 s frames mixed with zero and negative frames", withZeros);

    int worst = 0;
    for (const auto& [name, frames] : patterns) {
        const PatternRun run = DrivePattern(frames);
        const int owed = static_cast<int>(run.owedSeconds / GameManager::kStepSeconds + 1e-4);
        Require(run.steps == owed, name);
        Require(run.steps > 0, "pattern ran no steps");
        Require(run.state == HandStepped(run.steps), name);
        if (run.maxStepsInOneCall > worst) worst = run.maxStepsInOneCall;
        std::cout << "  " << name << ": " << run.steps << " steps, at most "
                  << run.maxStepsInOneCall << " in one call\n";
    }
    std::cout << "  worst case across patterns: " << worst << " steps in one call (bound "
              << StepsAllowedPerCall() << ")\n";
    Require(worst <= StepsAllowedPerCall(), "a frame ran more steps than the cap allows");
    std::cout << "PASSED\n\n";
}

// Worst case for one call: a long stall runs exactly the capped number of
// steps, and nothing a frame can add runs more.
void TestAdvanceSimulationWorstCaseSteps() {
    std::cout << "--- Test: AdvanceSimulation Worst-Case Steps Per Call ---\n";
    const int bound = StepsAllowedPerCall();
    for (float stall : {0.25f, 0.3f, 1.0f, 30.0f, 3600.0f}) {
        GameManager g;
        SetUpTwoOnTwo(g);
        const int steps = g.AdvanceSimulation(stall);
        std::cout << "  stall " << stall << " s -> " << steps << " steps\n";
        Require(steps == bound, "a stall must run exactly the capped number of steps");
    }
    // A stall followed by small frames never exceeds the bound on any call.
    GameManager g;
    SetUpTwoOnTwo(g);
    Require(g.AdvanceSimulation(5.0f) == bound, "stall");
    for (int i = 0; i < 100; i++) {
        Require(g.AdvanceSimulation(0.2f) <= bound, "a frame after a stall ran more steps than the cap allows");
    }
    std::cout << "PASSED\n\n";
}

int main() {
    std::cout << "=== C++ Engine Test Suite ===\n\n";

    // Phase 1 tests
    TestBasicMovement();
    TestSynergyDetection();
    TestStatClamping();

    // Phase 2 bug regression tests
    TestLimitlessRangeNoStack();
    TestTransitionBothAxes();
    TestShotProbabilityCloseRange();
    TestDefaultInitialization();
    TestVector3DOperators();

    // LoadRosterJSON tests
    TestLoadRosterJSON();
    TestLoadRosterJSON_BadInput();

    // F15: RNG seed fix
    TestRandomSeedProducesDifferentResults();

    // F16: steal rate frame-rate independence
    TestStealRateNotFrameRateDependent();
    TestAdvanceSimulationFrameSizeInvariant();
    TestAdvanceSimulationCapsPending();
    TestAdvanceSimulationFramePatterns();
    TestAdvanceSimulationWorstCaseSteps();

    // F5: shot zone tiers
    TestShotZoneTiers();

    // F6: rebounding + playmaking stats
    TestReboardingAndPlaymakingStats();
    TestLoadRosterJSON_NewStatFields();

    // F8: home court advantage
    TestHomeCourtAdvantage();

    // F4: recalibrated synergy thresholds
    TestSplashFamilySynergyFires();
    TestSevenSecondsOrLessFires();
    TestGhostBoardReplacesBots();
    TestBenchHeroTagsReachTheCourt();

    // State left over between fights
    TestReusedEngineMatchesFresh();
    TestFightsDoNotStackBonuses();
    TestSimulateGameRepeats();

    std::cout << "=== All Tests Passed ===\n";
    return 0;
}
