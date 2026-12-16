#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

#include "Common/ThreadPool.h"
#include "PhysicsTypes.h"

using namespace std;

/*
* Le solveur à impulsions parallélisé par coloration de graphe :
* les contacts sont regroupés par couleurs (aucune balle mobile partagée dans une même couleur),
* ce qui permet de résoudre chaque couleur en parallèle sans verrou ni changement de résultat.
*/
class ContactSolver
{
public:
	void Solve(const vector<Contact>& _contacts, vector<Body>& _bodies, int _iterations, ThreadPool& _pool);

private:
	static constexpr int ChunkSize = 128;

	struct SolverBody
	{
		sf::Vector2f velocity;
		float inverseMass = 0.0f;
	};

	struct alignas(64) StepSync
	{
		atomic<int> nextIndex{ 0 };
		atomic<int> arrived{ 0 };

		void Reset()
		{
			nextIndex.store(0, memory_order_relaxed);
			arrived.store(0, memory_order_relaxed);
		}

		void ArriveAndWait(int _totalThreads);
	};

	void BuildColoredContacts(const vector<Contact>& _contacts, const vector<Body>& _bodies);
	void SolveMono(int _iterations);
	void SolveMulti(int _iterations, ThreadPool& _pool);
	void SolveColor(int _color, StepSync& _sync);
	void SolveRange(int _begin, int _end);
	void SolveContact(Contact& _contact);
	void EnsureStepSyncs(int _totalSteps);

	vector<uint64_t> bodyColorMasks;
	vector<int> contactColors;
	vector<int> colorCounts;
	vector<int> colorOffsets;
	vector<Contact> coloredContacts;
	vector<SolverBody> solverBodies;

	unique_ptr<StepSync[]> stepSyncs;
	int stepSyncCapacity = 0;
};