#pragma once

#include <memory>

#include "GameEngine/BaseEngine.h"
#include "LevelHUD.h"
#include "InputController.h"


class LevelPlane;
class ActionPlane;
class ClawLevelEngineState;


class ClawLevelEngine : public BaseEngine
{
public:
	static shared_ptr<ClawLevelEngine> create(int levelNumber, int checkpoint);

	~ClawLevelEngine();

	void Logic(uint32_t elapsedTime) override;
	void Draw() override;

	void OnKeyUp(int key) override;
	void OnKeyDown(int key) override;

	void OnResize() override;

	// the warp player will be teleported to
	void playerEnterWrap(Warp* DestinationWarp);

	ClawLevelEngineState* getState() const { return _state.get(); }
	void switchState(unique_ptr<ClawLevelEngineState> newState);

	ActionPlane* getActionPlane() const { return actionPlane; }
	void addTimer(Timer* timer);

	static shared_ptr<ClawLevelEngine> getInstance() { return _instance; }
	static void destroyInstance();


private:
	ClawLevelEngine(int levelNumber, int checkpoint); // private c'tor, because `create` method sets `_instance`

	float getMaximalHoleRadius() const; // used for DeathClose and DeathOpen

	static shared_ptr<ClawLevelEngine> _instance;

	shared_ptr<WapWwd> _wwd;
	vector<shared_ptr<LevelPlane>> _planes;
	unique_ptr<InputController> _inputController;
	ActionPlane* actionPlane;
	unique_ptr<LevelHUD> _hud;
	ColorF _saveBgColor;
	float _saveWindowScale;
	
	unique_ptr<ClawLevelEngineState> _state, _nextState;


	friend class PlayState;
	friend class DeathFallState;
	friend class DeathCloseState;
	friend class DeathOpenState;
	friend class WrapCloseState;
	friend class WrapOpenState;
	friend class GameOverState;
};
