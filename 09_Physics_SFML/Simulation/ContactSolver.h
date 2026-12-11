#pragma once

#include <cstdint>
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
	void Solve(const vector<Contact>& _contacts, vector<Body>& _bodies, const int _iterations, ThreadPool& _pool);

private:
	void BuildColoredContacts(const vector<Contact>& _contacts, const vector<Body>& _bodies);
	void SolveContact(Contact& _contact, vector<Body>& _bodies) const;

	vector<uint64_t> bodyColorMasks;
	vector<int> contactColors;
	vector<int> colorCounts;
	vector<int> colorOffsets;
	vector<Contact> coloredContacts;
};