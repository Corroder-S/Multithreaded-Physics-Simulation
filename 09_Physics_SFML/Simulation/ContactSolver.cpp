#include "ContactSolver.h"

#include <algorithm>
#include <cmath>

namespace
{
	float Dot(const sf::Vector2f _a, const sf::Vector2f _b)
	{
		return _a.x * _b.x + _a.y * _b.y;
	}
}

void ContactSolver::Solve(vector<Contact>& _contacts, vector<Body>& _bodies, const int _iterations) const
{
	for (int _iteration = 0; _iteration < _iterations; ++_iteration)
	{
		for (Contact& _contact : _contacts)
		{
			SolveContact(_contact, _bodies);
		}
	}
}

void ContactSolver::SolveContact(Contact& _contact, vector<Body>& _bodies) const
{
	Body& _a = _bodies[_contact.a];
	Body& _b = _bodies[_contact.b];

	/* Impulsion normale : cumulée et jamais négative (un contact pousse, il ne tire pas) */
	const float _normalSpeed = Dot(_b.velocity - _a.velocity, _contact.normal);
	const float _oldNormal = _contact.normalImpulse;
	_contact.normalImpulse = max(0.0f, _oldNormal + _contact.normalMass * (_contact.bias - _normalSpeed));
	const sf::Vector2f _normalImpulse = _contact.normal * (_contact.normalImpulse - _oldNormal);

	if (_a.inverseMass > 0.0f)
	{
		_a.velocity -= _normalImpulse * _a.inverseMass;
	}
	if (_b.inverseMass > 0.0f)
	{
		_b.velocity += _normalImpulse * _b.inverseMass;
	}

	/* Frottement : limité par l'impulsion normale (loi de Coulomb), coefficient précalculé */
	const sf::Vector2f _tangent(-_contact.normal.y, _contact.normal.x);
	const float _tangentSpeed = Dot(_b.velocity - _a.velocity, _tangent);
	const float _maxFriction = _contact.friction * _contact.normalImpulse;
	const float _oldTangent = _contact.tangentImpulse;
	_contact.tangentImpulse = clamp(_oldTangent - _contact.normalMass * _tangentSpeed, -_maxFriction, _maxFriction);
	const sf::Vector2f _tangentImpulse = _tangent * (_contact.tangentImpulse - _oldTangent);

	if (_a.inverseMass > 0.0f)
	{
		_a.velocity -= _tangentImpulse * _a.inverseMass;
	}
	if (_b.inverseMass > 0.0f)
	{
		_b.velocity += _tangentImpulse * _b.inverseMass;
	}
}
