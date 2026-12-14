#include "CollisionDetector.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <mutex>

namespace
{
	float Dot(const sf::Vector2f _a, const sf::Vector2f _b)
	{
		return _a.x * _b.x + _a.y * _b.y;
	}
}

CollisionDetector::CollisionDetector(const PhysicsSettings& _settings)
	: settings(_settings)
{
	grid.Configure(settings.worldWidth, settings.worldHeight, 2.0f * max(settings.maxRadius, settings.pegRadius));
}


void CollisionDetector::NarrowPhase(const vector<Body>& _bodies, const float _subDeltaTime, ThreadPool& _pool)
{
	contacts.clear();
	for (const Pair& _pair : pairs)
	{
		const Body& _a = _bodies[_pair.a];
		const Body& _b = _bodies[_pair.b];
		const sf::Vector2f _delta = _b.position - _a.position;
		const float _distanceSquared = Dot(_delta, _delta);
		const float _reach = _a.radius + _b.radius;
		if (_distanceSquared >= _reach * _reach || _distanceSquared < 1e-8f)
		{
			continue; // Boîtes qui se touchent, cercles qui ne se touchent pas
		}

		const Material& _materialA = *_a.material;
		const Material& _materialB = *_b.material;
		const float _restitution = max(_materialA.restitution, _materialB.restitution);

		const float _distance = sqrt(_distanceSquared);
		Contact _contact;
		_contact.a = _pair.a;
		_contact.b = _pair.b;
		_contact.normal = _delta / _distance;
		_contact.normalMass = 1.0f / (_a.inverseMass + _b.inverseMass);
		_contact.friction = sqrt(_materialA.friction * _materialB.friction);

		/* Vitesse de séparation visée : rebond si le choc est franc, sinon on corrige doucement la pénétration */
		const float _approachSpeed = -Dot(_b.velocity - _a.velocity, _contact.normal);
		const float _bounce = _approachSpeed > 30.0f ? _restitution * _approachSpeed : 0.0f;
		const float _penetration = _reach - _distance;
		const float _push = settings.positionCorrection * max(0.0f, _penetration - 0.2f) / _subDeltaTime;
		_contact.bias = max(_bounce, _push);
		contacts.push_back(_contact);
	}
}

void CollisionDetector::BroadPhase(const vector<Body> &_bodies,const int first_moving, ThreadPool& pool)
{
	const int _bodyCount = static_cast<int>(_bodies.size());
	broadBodies.resize(_bodyCount);
	for (int _i = 0; _i < _bodyCount; ++_i)
	{
		broadBodies[_i] = { _bodies[_i].position.x, _bodies[_i].position.y, _bodies[_i].radius };
	}

	grid.Build(_bodyCount, [this](const int _index) { return sf::Vector2f(broadBodies[_index].x, broadBodies[_index].y); });

	_maxRow = grid.GetRowCount() - 1;
	_maxCol = grid.GetColumnCount() - 1;

	pairs.clear();


	const int threadCount = pool.GetThreadCount();

	int startIndex = 0;
	int endIndex = 0;

	for (int i = 1; i < threadCount; ++i)
	{
		startIndex = i * (_bodyCount /threadCount);
		endIndex = (i + 1) * (_bodyCount / threadCount);
		if (i == threadCount - 1)
		{
			endIndex = _bodyCount;
		}
		pool.Submit([this, first_moving, startIndex, endIndex]()
		{
			auto localPairs = FindPairs(startIndex, endIndex, first_moving);
			pairs.insert(pairs.end(), localPairs.begin(), localPairs.end());
		});
	}

	if (threadCount <= 0)
	{
		endIndex = _bodyCount;
	}
	else
	{
		endIndex = _bodyCount / threadCount;
	}

	std::vector<Pair> localPairs = FindPairs(0, endIndex, first_moving);

	pairs.insert(pairs.end(), localPairs.begin(), localPairs.end());

	pool.WaitIdle();

}

vector<Pair> CollisionDetector::FindPairs(const int IndexStart, const int IndexEnd, const int firstMoving)
{
	std::vector<Pair> localPairs;
	for (int _index = IndexStart; _index < IndexEnd; ++_index)
	{
		const float _bx = broadBodies[_index].x;
		const float _by = broadBodies[_index].y;
		const float _br = broadBodies[_index].radius;

		const int _cellIndex = grid.CellOf(_index);
		const int _cellX = grid.CellX(_cellIndex);
		const int _cellY = grid.CellY(_cellIndex);

		const int _yEnd = min(_cellY + 1, _maxRow);
		const int _xStart = max(_cellX - 1, 0);
		const int _xEnd = min(_cellX + 1, _maxCol);
		const unsigned int _movingRange = static_cast<unsigned int>(_index - firstMoving);

		for (int _y = max(_cellY - 1, 0); _y <= _yEnd; ++_y)
		{
			const int _CellAtY = _y * grid.GetColumnCount();
			for (int _x = _xStart; _x <= _xEnd; ++_x)
			{
				const int _cell = _CellAtY + _x;
				const int _slotEnd = grid.CellEnd(_cell);
				for (int _slot = grid.CellBegin(_cell); _slot < _slotEnd; ++_slot)
				{
					const int _other = grid.ItemAt(_slot);
					if (static_cast<unsigned int>(_other - firstMoving) <= _movingRange)
					{
						continue;
					}

					const BroadBody& _otherBody = broadBodies[_other];
					const float _reach = _br + _otherBody.radius;
					if (abs(_bx - _otherBody.x) < _reach && abs(_by - _otherBody.y) < _reach)
					{
						localPairs.push_back({ _index, _other });
					}
				}
			}
		}
	}
	return localPairs;
}
