#include "encounter/EncounterController.hpp"
#include "encounter/HorrorAI.hpp"
#include "encounter/World3D.hpp"
#include "encounter/Navigation3D.hpp"
#include "encounter/WorldGeometry3D.hpp"
#include "encounter/SceneLifecycle.hpp"
#include "encounter/MysteryNotebook.hpp"
#include "encounter/AncientWritingArchive.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <limits>
#include <vector>

using nightmare::EncounterController;
using nightmare::EncounterEvent;
using nightmare::EncounterStage;

int main() {
    // 3D camera projection: centered target, depth rejection, and bad input.
    nightmare::world3d::Camera3D camera3d;
    camera3d.setPosition({0.0f, 0.0f, 5.0f});
    camera3d.setTarget({0.0f, 0.0f, 0.0f});
    camera3d.setPerspective(70.0f, 16.0f / 9.0f, 0.1f, 500.0f);
    const auto centerProjection = camera3d.project({0.0f, 0.0f, 0.0f}, 1600.0f, 900.0f);
    assert(centerProjection.visible);
    assert(std::abs(centerProjection.x - 800.0f) < 0.01f);
    assert(std::abs(centerProjection.y - 450.0f) < 0.01f);
    assert(centerProjection.depth > 4.9f && centerProjection.depth < 5.1f);
    assert(!camera3d.project({0.0f, 0.0f, 6.0f}, 1600.0f, 900.0f).visible);
    assert(!camera3d.project({0.0f, 0.0f, 0.0f}, 0.0f, 900.0f).visible);
    camera3d.setPosition({0.0f, 0.0f, 5.0f});
    camera3d.setTarget({0.0f, 0.0f, 0.0f});
    assert(nightmare::world3d::distance({0.0f, 0.0f, 0.0f}, {3.0f, 4.0f, 0.0f}) == 5.0f);

    // Indexed 3D primitives must contain finite vertices and valid triangles.
    using nightmare::world3d::Color;
    const auto ground3d = nightmare::world3d::GeometryBuilder::makeGround(
        30.0f, Color{0.08f, 0.19f, 0.12f, 1.0f});
    const auto tree3d = nightmare::world3d::GeometryBuilder::makeTree(
        {-4.0f, 0.0f, -6.0f}, 3.5f, 5.0f, 1.8f,
        Color{0.2f,0.1f,0.05f,1.0f}, Color{0.04f,0.24f,0.1f,1.0f});
    const auto pillar3d = nightmare::world3d::GeometryBuilder::makePillar(
        {2.0f,0.0f,-8.0f}, 1.5f, 4.0f, Color{0.3f,0.31f,0.28f,1.0f});
    assert(ground3d.valid() && ground3d.indices.size() == 6u);
    assert(tree3d.valid() && tree3d.vertices.size() > 30u);
    assert(pillar3d.valid() && pillar3d.indices.size() > 36u);
    assert(!nightmare::world3d::GeometryBuilder::makeGround(-1.0f, {}).valid());
    assert(!nightmare::world3d::GeometryBuilder::makeTree(
        {}, 0.0f, 1.0f, 1.0f, {}, {}).valid());
    const auto landmarks3d = nightmare::world3d::makeForestLandmarks();
    assert(landmarks3d.size() >= 8u);
    bool hasTree = false;
    bool hasRuins = false;
    for (const auto& landmark : landmarks3d) {
        hasTree = hasTree || landmark.kind == nightmare::world3d::WorldLandmark::Kind::Tree;
        hasRuins = hasRuins || landmark.kind == nightmare::world3d::WorldLandmark::Kind::RuinedPillar;
    }
    assert(hasTree && hasRuins);

    // Only one arena may be open at a time; closing permits a fresh open.
    assert(nightmare::SceneLifecycle::tryOpen());
    assert(!nightmare::SceneLifecycle::tryOpen());
    nightmare::SceneLifecycle::markClosed();
    assert(nightmare::SceneLifecycle::tryOpen());
    nightmare::SceneLifecycle::markClosed();

    // Return is idempotent; a failed transition can be retried safely.
    nightmare::SceneLifecycle firstScene;
    assert(!firstScene.isLeaving());
    assert(firstScene.beginLeaving());
    assert(firstScene.isLeaving());
    assert(!firstScene.beginLeaving());
    firstScene.cancelLeaving();
    assert(!firstScene.isLeaving());
    assert(firstScene.beginLeaving());
    assert(!firstScene.beginLeaving());

    // Exit guards belong to each scene instance.
    nightmare::SceneLifecycle secondScene;
    assert(secondScene.beginLeaving());
    assert(firstScene.isLeaving());
    assert(secondScene.isLeaving());

    EncounterController first;
    EncounterController second;
    first.start(12345u);
    second.start(12345u);

    assert(first.snapshot().stage == EncounterStage::Signal);
    assert(!first.snapshot().finished);

    // Same seed and frame timeline must produce the same events and state.
    for (int i = 0; i < 600; ++i) {
        first.update(1.0f / 60.0f);
        second.update(1.0f / 60.0f);
        assert(first.snapshot().stage == second.snapshot().stage);
        assert(first.snapshot().attackIndex == second.snapshot().attackIndex);
        assert(first.snapshot().telegraphActive == second.snapshot().telegraphActive);
        assert(first.snapshot().attackActive == second.snapshot().attackActive);
        assert(first.consumeEvents() == second.consumeEvents());
    }

    // Large frame stalls are clamped so warning windows cannot be skipped.
    EncounterController clamped;
    clamped.start(1u);
    clamped.update(1000.0f);
    assert(clamped.snapshot().elapsedSeconds <= 0.1001f);

    // Invalid and negative frame deltas must not mutate controller time or state.
    EncounterController invalidDeltas;
    invalidDeltas.start(9u);
    invalidDeltas.update(std::numeric_limits<float>::quiet_NaN());
    invalidDeltas.update(std::numeric_limits<float>::infinity());
    invalidDeltas.update(-1.0f);
    assert(invalidDeltas.snapshot().elapsedSeconds == 0.0f);
    assert(invalidDeltas.snapshot().stageElapsedSeconds == 0.0f);
    assert(invalidDeltas.snapshot().attackIndex == 0);
    assert(invalidDeltas.consumeEvents().empty());

    // Reset clears all transient encounter state and queued events.
    clamped.reset();
    const auto reset = clamped.snapshot();
    assert(reset.stage == EncounterStage::Signal);
    assert(reset.elapsedSeconds == 0.0f);
    assert(reset.stageElapsedSeconds == 0.0f);
    assert(reset.attackIndex == 0);
    assert(!reset.telegraphActive);
    assert(!reset.attackActive);
    assert(!reset.finished);
    assert(clamped.consumeEvents().empty());

    // Starting a new run after progress must clear all prior controller state.
    EncounterController restarted;
    restarted.start(123u);
    for (int i = 0; i < 250; ++i) restarted.update(0.1f);
    assert(restarted.snapshot().elapsedSeconds > 0.0f);
    restarted.start(123u);
    assert(restarted.snapshot().stage == EncounterStage::Signal);
    assert(restarted.snapshot().elapsedSeconds == 0.0f);
    assert(restarted.snapshot().stageElapsedSeconds == 0.0f);
    assert(restarted.snapshot().attackIndex == 0);
    assert(!restarted.snapshot().telegraphActive);
    assert(!restarted.snapshot().attackActive);
    assert(restarted.consumeEvents().empty());

    // Attack phases must be mutually exclusive and progress in order.
    EncounterController phaseChecks;
    phaseChecks.start(0xBEEFu);
    bool reachedTelegraph = false;
    for (int i = 0; i < 2000 && !reachedTelegraph; ++i) {
        phaseChecks.update(0.05f);
        const auto state = phaseChecks.snapshot();
        assert(!(state.telegraphActive && state.attackActive));
        reachedTelegraph = state.telegraphActive;
    }
    assert(reachedTelegraph);
    const auto telegraphStart = phaseChecks.snapshot();
    phaseChecks.update(std::numeric_limits<float>::quiet_NaN());
    assert(phaseChecks.snapshot().telegraphActive);
    assert(phaseChecks.snapshot().attackIndex == telegraphStart.attackIndex);

    bool reachedAttack = false;
    for (int i = 0; i < 40 && !reachedAttack; ++i) {
        phaseChecks.update(0.05f);
        const auto state = phaseChecks.snapshot();
        assert(!(state.telegraphActive && state.attackActive));
        reachedAttack = state.attackActive;
    }
    assert(reachedAttack);
    assert(phaseChecks.snapshot().attackIndex == telegraphStart.attackIndex + 1u);

    bool reachedRecovery = false;
    for (int i = 0; i < 30 && !reachedRecovery; ++i) {
        phaseChecks.update(0.05f);
        const auto state = phaseChecks.snapshot();
        assert(!(state.telegraphActive && state.attackActive));
        reachedRecovery = !state.attackActive && !state.telegraphActive;
    }
    assert(reachedRecovery);

    // Event consumption is destructive and cannot replay stale events.
    EncounterController eventQueue;
    eventQueue.start(1u);
    for (int i = 0; i < 100; ++i) eventQueue.update(0.1f);
    const auto drainedEvents = eventQueue.consumeEvents();
    assert(!drainedEvents.empty());
    assert(eventQueue.consumeEvents().empty());

    // Reset works from every reachable stage, not just the opening state.
    const EncounterStage stages[] = {
        EncounterStage::Signal,
        EncounterStage::FirstContact,
        EncounterStage::Collapse,
        EncounterStage::Corruption,
        EncounterStage::Hunt,
        EncounterStage::Afterimage,
        EncounterStage::Finished
    };
    for (const auto target : stages) {
        EncounterController controller;
        controller.start(77u);
        for (int i = 0; i < 6000 && controller.snapshot().stage != target; ++i) {
            controller.update(0.1f);
        }
        assert(controller.snapshot().stage == target);
        controller.reset();
        assert(controller.snapshot().stage == EncounterStage::Signal);
        assert(controller.snapshot().elapsedSeconds == 0.0f);
        assert(controller.snapshot().attackIndex == 0);
        assert(!controller.snapshot().finished);
        assert(controller.consumeEvents().empty());
    }

    // Full run: stages finish in order and every attack has a warning first.
    EncounterController fullRun;
    fullRun.start(0xC0FFEEu);
    std::vector<EncounterEvent> events;
    for (int i = 0; i < 5000 && !fullRun.snapshot().finished; ++i) {
        fullRun.update(0.05f);
        auto next = fullRun.consumeEvents();
        events.insert(events.end(), next.begin(), next.end());
    }
    assert(fullRun.snapshot().stage == EncounterStage::Finished);
    assert(fullRun.snapshot().finished);
    assert(fullRun.snapshot().attackIndex > 0);

    bool sawWarning = false;
    bool sawAttack = false;
    bool sawRecovery = false;
    for (const auto event : events) {
        if (event == EncounterEvent::ShowTelegraph) {
            sawWarning = true;
            sawAttack = false;
            sawRecovery = false;
        } else if (event == EncounterEvent::BeginAttack) {
            assert(sawWarning);
            sawAttack = true;
        } else if (event == EncounterEvent::EndAttack) {
            assert(sawAttack);
            sawRecovery = true;
        }
    }
    assert(sawWarning && sawAttack && sawRecovery);

    // All 63 writings are individually tracked. The account cannot be
    // connected until every fragment has been discovered.
    nightmare::MysteryNotebook notebook;
    using nightmare::AncientWriting;
    using nightmare::Deduction;
    assert(nightmare::MysteryNotebook::writingCount == 63);
    assert(nightmare::ancientWritingTitles.size() == 13);
    assert(nightmare::ancientWritingTexts.size() == 13);
    for (std::size_t i = 0; i < 12; ++i) {
        const std::string passage = nightmare::ancientWritingTexts[i];
        assert(passage.find("weapon") == std::string::npos);
        assert(passage.find("Weapon") == std::string::npos);
    }
    assert(std::string(nightmare::ancientWritingTexts[12]).find("weapon") != std::string::npos);

    assert(notebook.readCount() == 0);
    assert(!notebook.connectStory());
    assert(notebook.read(AncientWriting::FirstAccount));
    assert(!notebook.read(AncientWriting::FirstAccount));
    assert(notebook.read(AncientWriting::ThirdFragment));
    assert(notebook.read(AncientWriting::SecondFragment));
    assert(notebook.readCount() == 3);
    assert(!notebook.connectStory());
    assert(!notebook.storyConnected());
    for (std::uint8_t id = 3; id < 63; ++id) {
        assert(notebook.read(static_cast<AncientWriting>(id)));
    }
    assert(notebook.readCount() == 63);
    assert(notebook.connectStory());
    assert(notebook.storyConnected());
    assert(notebook.hasDeduction(Deduction::ReconstructedAccount));
    assert(!notebook.connectStory());
    assert(!notebook.read(static_cast<AncientWriting>(255)));
    notebook.reset();
    assert(notebook.readCount() == 0);
    assert(!notebook.hasRead(AncientWriting::FirstAccount));
    assert(!notebook.storyConnected());
    assert(!notebook.hasDeduction(Deduction::ReconstructedAccount));

    // The Horror's local AI is deterministic for a fixed seed and reacts to
    // player movement, approaches through distinct states, then vanishes.
    nightmare::HorrorAI horrorA;
    nightmare::HorrorAI horrorB;
    horrorA.reset(0x1234u, {700.0f, 700.0f});
    horrorB.reset(0x1234u, {700.0f, 700.0f});
    bool sawStalking = false;
    bool sawFeinting = false;
    bool sawVanishing = false;
    for (int frame = 0; frame < 1800; ++frame) {
        const nightmare::HorrorPoint player{1000.0f + static_cast<float>(frame % 240), 800.0f};
        const nightmare::HorrorPoint velocity{60.0f, 0.0f};
        const nightmare::HorrorPoint facing{1.0f, 0.0f};
        const auto a = horrorA.update(1.0f / 60.0f, player, velocity, facing, true);
        const auto b = horrorB.update(1.0f / 60.0f, player, velocity, facing, true);
        assert(a.behavior == b.behavior);
        assert(a.position.x == b.position.x);
        assert(a.position.y == b.position.y);
        assert(a.opacity == b.opacity);
        assert(a.position.x >= 90.0f && a.position.x <= 2110.0f);
        assert(a.position.y >= 90.0f && a.position.y <= 1410.0f);
        sawStalking = sawStalking || a.behavior == nightmare::HorrorBehavior::Stalking;
        sawFeinting = sawFeinting || a.behavior == nightmare::HorrorBehavior::Feinting;
        sawVanishing = sawVanishing || a.behavior == nightmare::HorrorBehavior::Vanishing;
    }
    assert(sawStalking);
    assert(sawFeinting);
    assert(sawVanishing);

    const auto beforeInactive = horrorA.snapshot();
    for (int frame = 0; frame < 120; ++frame) {
        horrorA.update(1.0f / 60.0f, {1000.0f, 800.0f}, {0.0f, 0.0f},
                       {0.0f, -1.0f}, false);
    }
    assert(horrorA.snapshot().opacity <= beforeInactive.opacity);
    const auto stable = horrorA.snapshot();
    horrorA.update(std::numeric_limits<float>::quiet_NaN(), {0.0f, 0.0f},
                   {0.0f, 0.0f}, {0.0f, 0.0f}, true);
    assert(horrorA.snapshot().position.x == stable.position.x);
    assert(horrorA.snapshot().position.y == stable.position.y);

    // 3D Horror navigation routes around solid world obstacles and refuses
    // invalid, blocked, or disconnected destinations.
    nightmare::world3d::NavigationGrid nav(12, 10, -6.0f, -5.0f, 1.0f);
    assert(nav.valid());
    for (int z=1; z<9; ++z) nav.setBlocked(5,z);
    const auto route=nav.findPath({-5.5f,0.0f,-4.5f},{5.5f,0.0f,4.5f});
    assert(!route.empty());
    assert(route.front().x==-5.5f && route.front().z==-4.5f);
    assert(route.back().x==5.5f && route.back().z==4.5f);
    for (const auto& point:route) {
        const int cx=static_cast<int>(std::floor(point.x+6.0f));
        const int cz=static_cast<int>(std::floor(point.z+5.0f));
        assert(!nav.isBlocked(cx,cz));
    }
    assert(!nav.hasLineOfSight({-5.5f,0.0f,-4.5f},{5.5f,0.0f,4.5f}));
    assert(nav.hasLineOfSight({-5.5f,0.0f,-4.5f},{-3.5f,0.0f,4.5f}));
    assert(!nav.hasLineOfSight({-50.0f,0.0f,0.0f},{-3.5f,0.0f,4.5f}));
    nav.setBlocked(5,0);
    nav.setBlocked(5,9);
    assert(nav.findPath({-5.5f,0.0f,-4.5f},{5.5f,0.0f,4.5f}).empty());
    assert(nav.findPath({-100.0f,0.0f,0.0f},{5.5f,0.0f,4.5f}).empty());
    nav.setBlocked(0,0);
    assert(nav.findPath({-5.5f,0.0f,-4.5f},{-5.5f,0.0f,-4.5f}).empty());
    nightmare::world3d::NavigationGrid invalidNav(0,10,0.0f,0.0f,1.0f);
    assert(!invalidNav.valid());

    std::cout << "Encounter and HorrorAI tests passed\\n";
    return 0;
}
