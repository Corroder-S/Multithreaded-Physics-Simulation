#include "ContactSolver.h"

#include <algorithm>
#include <bit>
#include <cmath>

namespace
{
	float Dot(const sf::Vector2f _a, const sf::Vector2f _b)
	{
		return _a.x * _b.x + _a.y * _b.y;
	}
}

void ContactSolver::Solve(const vector<Contact>& _contacts, vector<Body>& _bodies, const int _iterations, ThreadPool& _pool)
{
	if (_contacts.empty() || _iterations <= 0)
	{
		return;
	}

	BuildColoredContacts(_contacts, _bodies);

	const int _colorCount = static_cast<int>(colorOffsets.size()) - 1;
	const int _workerCount = _pool.GetThreadCount();

	for (int _iteration = 0; _iteration < _iterations; ++_iteration)
	{
		for (int _c = 0; _c < _colorCount; ++_c)
		{
			const int _begin = colorOffsets[_c];
			const int _end = colorOffsets[_c + 1];
			const int _count = _end - _begin;
			if (_count <= 0)
			{
				continue;
			}
			if (_c >= 64 || _workerCount <= 0 || _count < 512)
			{
				for (int _i = _begin; _i < _end; ++_i)
				{
					SolveContact(coloredContacts[_i], _bodies);
				}
			}
			else
			{
				const int _totalChunks = min(_workerCount + 1, (_count + 255) / 256);
				const int _chunkSize = (_count + _totalChunks - 1) / _totalChunks;

				for (int _chunk = 1; _chunk < _totalChunks; ++_chunk)
				{
					const int _chunkBegin = _begin + _chunk * _chunkSize;
					const int _chunkEnd = min(_end, _chunkBegin + _chunkSize);
					if (_chunkBegin < _chunkEnd)
					{
						_pool.Submit([this, _chunkBegin, _chunkEnd, &_bodies]()
							{
								for (int _i = _chunkBegin; _i < _chunkEnd; ++_i)
								{
									SolveContact(coloredContacts[_i], _bodies);
								}
							});
					}
				}

				const int _mainEnd = min(_end, _begin + _chunkSize);
				for (int _i = _begin; _i < _mainEnd; ++_i)
				{
					SolveContact(coloredContacts[_i], _bodies);
				}

				_pool.WaitIdle();
			}
		}
	}
}

void ContactSolver::BuildColoredContacts(const vector<Contact>& _contacts, const vector<Body>& _bodies)
{
	const int _contactCount = static_cast<int>(_contacts.size());
	const int _bodyCount = static_cast<int>(_bodies.size());

	bodyColorMasks.resize(_bodyCount);
	fill(bodyColorMasks.begin(), bodyColorMasks.end(), 0ull);

	contactColors.resize(_contactCount);
	fill(colorCounts.begin(), colorCounts.end(), 0);

	int _maxColor = 0;
	for (int _i = 0; _i < _contactCount; ++_i)
	{
		const int _a = _contacts[_i].a;
		const int _b = _contacts[_i].b;
		const bool _aMoving = _bodies[_a].inverseMass > 0.0f;
		const bool _bMoving = _bodies[_b].inverseMass > 0.0f;

		const uint64_t _maskA = _aMoving ? bodyColorMasks[_a] : 0ull;
		const uint64_t _maskB = _bMoving ? bodyColorMasks[_b] : 0ull;
		const int _color = countr_one(_maskA | _maskB);

		if (_color < 64)
		{
			const uint64_t _bit = 1ull << _color;
			if (_aMoving)
			{
				bodyColorMasks[_a] |= _bit;
			}
			if (_bMoving)
			{
				bodyColorMasks[_b] |= _bit;
			}
		}

		contactColors[_i] = _color;
		if (_color >= static_cast<int>(colorCounts.size()))
		{
			colorCounts.resize(_color + 1, 0);
		}
		++colorCounts[_color];
		if (_color > _maxColor)
		{
			_maxColor = _color;
		}
	}

	const int _colorCount = _maxColor + 1;
	colorOffsets.resize(_colorCount + 1);
	colorOffsets[0] = 0;
	for (int _c = 0; _c < _colorCount; ++_c)
	{
		colorOffsets[_c + 1] = colorOffsets[_c] + colorCounts[_c];
	}

	copy(colorOffsets.begin(), colorOffsets.begin() + _colorCount, colorCounts.begin());
	coloredContacts.resize(_contactCount);
	for (int _i = 0; _i < _contactCount; ++_i)
	{
		const int _c = contactColors[_i];
		coloredContacts[colorCounts[_c]++] = _contacts[_i];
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