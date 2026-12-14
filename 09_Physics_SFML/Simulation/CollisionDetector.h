#pragma once

#include <vector>

#include "Common/UniformGrid.h"
#include "PhysicsTypes.h"
#include "Common/ThreadPool.h"

using namespace std;

/*
* La détection des collisions, en deux étapes :
*   - Broad phase  : une grille donne les paires de corps PROCHES (leurs boîtes se touchent) ;
*   - Narrow phase : pour chaque paire, le contact exact (normale, pénétration, masses, rebond).
*/
class CollisionDetector
{
public:
	explicit CollisionDetector(const PhysicsSettings& _settings);

	/* _firstMoving : les corps d'avant sont fixes (les picots) et ne cherchent pas de paires eux-mêmes */
	void BroadPhase(const vector<Body>& _bodies, int first_moving, ThreadPool& pool);
	void NarrowPhase(const vector<Body>& _bodies, float _subDeltaTime, ThreadPool& _pool);


	vector<Contact>& GetContacts()
	{
		return contacts;
	}

	int GetContactCount() const
	{
		return static_cast<int>(contacts.size());
	}

private:

	const PhysicsSettings& settings;
	UniformGrid grid; // Taille de cellule = diamètre du plus gros corps : deux corps en contact sont dans des cellules voisines
	vector<Pair> pairs;
	vector<int> pairsBatchIndex;
	vector<Contact> contacts;


	struct BroadBody
	{
		float x = 0.0f;
		float y = 0.0f;
		float radius = 0.0f;
	};
	std::vector<BroadBody> broadBodies;

	int _maxRow = 0;
	int _maxCol = 0;

private:
	vector<Pair> FindPairs(int IndexStart, int IndexEnd, int firstMoving);

};
