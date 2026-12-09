#pragma once

#include "PhysicsAppSettings.h"

/* Le bench : le temps de chaque étape à 1, 2, 4 et 8 threads, sans fenêtre. Écrit bench_physique.csv */
class PhysicsBench
{
public:
	explicit PhysicsBench(const PhysicsAppSettings& _settings);

	int Run() const;

private:
	const PhysicsAppSettings& settings;
};
