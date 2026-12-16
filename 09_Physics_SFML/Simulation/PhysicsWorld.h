#pragma once

#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "Common/SfmlHud.h"
#include "Common/ThreadPool.h"

#include "CollisionDetector.h"
#include "ContactSolver.h"
#include "MaterialLibrary.h"
#include "PhysicsTypes.h"

using namespace std;

/*
* ============================================================
* SUJET 3 - PHYSIQUE : LE MONDE (MONO-THREAD et MULTI-THREAD)
* ============================================================
*
* Des milliers de balles tombent d'un silo (à gauche) à travers une forêt de picots et s'entassent au fond.
* Un vrai petit moteur à impulsions, propre, mais sur UN thread : ça rame.
* Votre travail : le rendre multithread, sans changer le résultat.
*
* Une frame = 4 sous-pas. Chaque sous-pas suit le pipeline d'un moteur physique :
*   1. Integration   : la gravité et la souris changent les vitesses
*   2. Broad phase   : une grille donne les paires de corps PROCHES (CollisionDetector)
*   3. Narrow phase  : pour chaque paire, le contact exact (CollisionDetector)
*   4. Solveur       : 10 passes sur tous les contacts, chacune corrige les vitesses (ContactSolver)
*   5. Integration   : les vitesses déplacent les balles, les murs les retiennent
* Le dessin est fait par BodyRenderer.
*
* Attention : chaque étape dépend de la précédente. Et le solveur écrit dans les DEUX corps d'un contact.
*/
class PhysicsWorld
{
public:
	PhysicsWorld(const PhysicsSettings& _settings, const unsigned int _seed);

	void Reset(const int _ballCount);
	void AddBalls(const int _count);

	/* Le mode et le nombre de threads choisis au clavier. À VOUS de vous en servir */
	void SetThreading(const bool _multithreaded, const int _threadCount);
	string GetModeLabel() const;

	void Step(const float _deltaTime, const MouseInput& _mouse, FrameProfile& _profile);

	const vector<Body>& GetBodies() const
	{
		return bodies;
	}

	int GetBallCount() const
	{
		return static_cast<int>(bodies.size()) - pegCount;
	}

	int GetContactCount() const
	{
		return detector.GetContactCount();
	}

	uint64_t GetChecksum() const;

private:
	void AddPegs();
	void IntegrateVelocities(const float _subDeltaTime, const MouseInput& _mouse);
	void IntegratePositions(const float _subDeltaTime);

	PhysicsSettings settings;
	unsigned int seed;
	mt19937 random;
	MaterialLibrary materials;
	vector<Body> bodies; // Les picots d'abord, puis les balles
	int pegCount = 0;
	CollisionDetector detector;
	ContactSolver solver;

	unique_ptr<ThreadPool> pool = make_unique<ThreadPool>(0);

	bool multithreaded = false;
	int threadCount = 1;
};
