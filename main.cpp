#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/loader/Event.hpp>
#include "../include/Keybinds.hpp"
#include <chrono>

using namespace geode::prelude;
using namespace keybinds;

static constexpr const char* JUMP_ACTION = "robtop.geometry-dash/jump-p1";

static bool g_dead = false;
static std::chrono::steady_clock::time_point g_deathTime;

static double getCooldown() {
    return Mod::get()->getSettingValue<double>("restart-cooldown");
}

class $modify(PlayerObject) {
    void playerDestroyed(bool noEffects) {
        g_dead = true;
        g_deathTime = std::chrono::steady_clock::now();
        PlayerObject::playerDestroyed(noEffects);
    }
};

class $modify(PlayLayer) {
    void resetLevel() {
        g_dead = false;
        PlayLayer::resetLevel();
    }
};

static bool cooldownPassed() {
    return std::chrono::duration<double>(
        std::chrono::steady_clock::now() - g_deathTime
    ).count() >= getCooldown();
}

static bool isJumpBind(decltype(std::declval<PressBindEvent*>()->getBind()) b) {
    if (!b) return false;
    for (auto const& jb : BindManager::get()->getBindsFor(JUMP_ACTION)) {
        if (jb && jb->isEqual(b)) return true;
    }
    return false;
}

$execute {
    new EventListener<PressBindFilter>(
        +[](PressBindEvent* e) {
            if (!e->isDown())
                return ListenerResult::Propagate;

            auto bind = e->getBind();
            if (!isJumpBind(bind))
                return ListenerResult::Propagate;

            if (g_dead && cooldownPassed()) {
                if (auto pl = PlayLayer::get()) {
                    pl->resetLevel();
                }
                return ListenerResult::Stop; // consume jump
            }

            return ListenerResult::Propagate;
        }
    );
};
