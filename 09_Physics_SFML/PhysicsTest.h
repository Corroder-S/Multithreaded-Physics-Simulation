#pragma once

#include "PhysicsAppSettings.h"

/*
* Le test : le monde multi doit donner EXACTEMENT le même résultat que le mono, frame par frame.
* La souris attire au centre pendant un moment : le test couvre aussi ce chemin.
*/
class PhysicsTest
{
public:
	explicit PhysicsTest(const PhysicsAppSettings& _settings);

	int Run() const;

private:
	const PhysicsAppSettings& settings;
};
