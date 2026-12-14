#include "ContactSolver.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <thread>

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

	const size_t _bodyCount = _bodies.size();
	solverBodies.resize(_bodyCount);
	for (size_t _i = 0; _i < _bodyCount; ++_i)
	{
		solverBodies[_i] = { _bodies[_i].velocity, _bodies[_i].inverseMass };
	}

	if (_pool.GetThreadCount() > 0)
	{
		SolveMulti(_iterations, _pool);
	}
	else
	{
		SolveMono(_iterations);
	}

	for (size_t _i = 0; _i < _bodyCount; ++_i)
	{
		if (solverBodies[_i].inverseMass > 0.0f)
		{
			_bodies[_i].velocity = solverBodies[_i].velocity;
		}
	}
}

void ContactSolver::SolveMono(const int _iterations)
{
	const int _contactCount = static_cast<int>(coloredContacts.size());
	for (int _iteration = 0; _iteration < _iterations; ++_iteration)
	{
		for (int _i = 0; _i < _contactCount; ++_i)
		{
			SolveContact(coloredContacts[_i]);
		}
	}
}

void ContactSolver::SolveMulti(const int _iterations, ThreadPool& _pool)
{
	const int _colorCount = static_cast<int>(colorOffsets.size()) - 1;
	int _maxColorSize = 0;
	for (int _c = 0; _c < _colorCount; ++_c)
	{
		_maxColorSize = max(_maxColorSize, colorOffsets[_c + 1] - colorOffsets[_c]);
	}

	constexpr int _chunkSize = 128;
	const int _totalThreads = min(_pool.GetThreadCount(), (_maxColorSize + _chunkSize - 1) / _chunkSize);
	if (_totalThreads <= 1)
	{
		SolveMono(_iterations);
		return;
	}

	const int _totalSteps = _iterations * _colorCount;
	EnsureStepSyncs(_totalSteps);
	for (int _s = 0; _s < _totalSteps; ++_s)
	{
		stepSyncs[_s].nextIndex.store(0, memory_order_relaxed);
		stepSyncs[_s].arrived.store(0, memory_order_relaxed);
	}

	auto _workerLoop = [this, _iterations, _colorCount, _totalThreads]()
		{
			int _step = 0;
			for (int _iteration = 0; _iteration < _iterations; ++_iteration)
			{
				for (int _c = 0; _c < _colorCount; ++_c, ++_step)
				{
					const int _begin = colorOffsets[_c];
					const int _end = colorOffsets[_c + 1];
					const int _count = _end - _begin;

					if (_count > 0)
					{
						if (_c >= 64)
						{
							if (stepSyncs[_step].nextIndex.fetch_add(1, memory_order_relaxed) == 0)
							{
								for (int _i = _begin; _i < _end; ++_i)
								{
									SolveContact(coloredContacts[_i]);
								}
							}
						}
						else
						{
							while (true)
							{
								const int _offset = stepSyncs[_step].nextIndex.fetch_add(_chunkSize, memory_order_relaxed);
								if (_offset >= _count)
								{
									break;
								}
								const int _chunkBegin = _begin + _offset;
								const int _chunkEnd = min(_end, _chunkBegin + _chunkSize);
								for (int _i = _chunkBegin; _i < _chunkEnd; ++_i)
								{
									SolveContact(coloredContacts[_i]);
								}
							}
						}
					}

					stepSyncs[_step].arrived.fetch_add(1, memory_order_release);
					int _spins = 0;
					while (stepSyncs[_step].arrived.load(memory_order_acquire) < _totalThreads)
					{
						if (++_spins > 64)
						{
							this_thread::yield();
						}
					}
				}
			}
		};

	for (int _t = 1; _t < _totalThreads; ++_t)
	{
		_pool.Submit(_workerLoop);
	}
	_workerLoop();
	_pool.WaitIdle();
}

void ContactSolver::EnsureStepSyncs(const int _totalSteps)
{
	if (_totalSteps > stepSyncCapacity)
	{
		stepSyncs = make_unique<StepSync[]>(_totalSteps);
		stepSyncCapacity = _totalSteps;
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

void ContactSolver::SolveContact(Contact& _contact)
{
	SolverBody& _a = solverBodies[_contact.a];
	SolverBody& _b = solverBodies[_contact.b];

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