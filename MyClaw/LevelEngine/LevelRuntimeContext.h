#pragma once

#include "GameEngine/GameEngineFramework.hpp"


class Player;
class PhysicsManager;
class CheatsManager;
class ClawLevelEngine;
class ActionPlane;


class LevelRuntimeContext
{
public:
	static LevelRuntimeContext& current();

	shared_ptr<Player> player;
	shared_ptr<PhysicsManager> physics;
	shared_ptr<CheatsManager> cheats;
	ClawLevelEngine* levelEngine = nullptr;
	ActionPlane* actionPlane = nullptr;
};
