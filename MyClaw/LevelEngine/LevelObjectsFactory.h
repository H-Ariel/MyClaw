#pragma once

#include "Objects/BasePlaneObject.h"


class LevelObjectsFactory {
public:
	enum class ObjectCategory : uint8_t
	{
		None,
		Standard,
		PowderKeg,
		Checkpoint,
		Enemy,
		Damage,
		Projectile,
		Boss,
		BossObject
	};

	struct ObjectCreation
	{
		BasePlaneObject* object = nullptr;
		ObjectCategory category = ObjectCategory::None;
	};

	LevelObjectsFactory(WapWwd* wwd) : _wwd(wwd) {}

	BasePlaneObject* createObject(const WwdObject& obj);
	ObjectCreation createObjectWithCategory(const WwdObject& obj);
	ObjectCategory classifyObject(const WwdObject& obj) const;

private:
	WapWwd* _wwd;
};
