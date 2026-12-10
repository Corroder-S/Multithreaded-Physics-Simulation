#pragma once

#include <vector>

#include "PhysicsTypes.h"

using namespace std;


/*
* Le solveur à impulsions : plusieurs passes sur tous les contacts, chacune corrige les vitesses.
* Gauss-Seidel : chaque contact voit les vitesses déjà corrigées par les contacts d'avant.
* Attention : un contact écrit dans les DEUX corps qu'il relie.
*/
class ContactSolver
{
public:
	void Solve(vector<Contact>& _contacts, vector<Body>& _bodies, const int _iterations) const;

private:
	void SolveContact(Contact& _contact, vector<Body>& _bodies) const;
};
