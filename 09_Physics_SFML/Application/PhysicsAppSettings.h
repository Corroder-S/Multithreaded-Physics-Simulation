#pragma once

#include <string>
#include <vector>

#include "Simulation/PhysicsTypes.h"

using namespace std;

/* Les réglages du programme (fenêtre, test, bench) : un seul endroit, aucune variable globale */
struct PhysicsAppSettings
{
	string title = "Physique";
	PhysicsSettings physics;
	unsigned int seed = 42;
	float deltaTime = 1.0f / 60.0f; // Pas fixe : si le programme rame, la simulation ralentit (c'est voulu, ça se voit)

	int windowCount = 20'000;
	int challengeStartCount = 2'000;
	int challengeMinimumStep = 500;
	int traceFrames = 60;       // Une seconde de trace, à 60 FPS
	int captureFrame = 120;     // --capture : 2 secondes, puis capture et fermeture

	int testCount = 8'000;
	int testFrames = 300;

	int benchCount = 20'000;
	int benchWarmupFrames = 30; // Les premières frames chauffent les caches et le pool : on ne les compte pas
	int benchMeasuredFrames = 120;
	vector<int> benchThreadCounts = { 1, 2, 4, 8 };
};
