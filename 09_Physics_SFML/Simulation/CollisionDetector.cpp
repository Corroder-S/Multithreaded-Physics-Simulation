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
	grid.Configure(settings.worldWidth, settings.worldHeight, 0.0f, 0.0f, 2.0f * max(settings.maxRadius, settings.pegRadius));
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

void CollisionDetector::BroadPhase(const vector<Body>& _bodies, const int _firstMoving, ThreadPool& _pool)
{
	const int _bodyCount = static_cast<int>(_bodies.size());

	float _maxGridPosX = 0, _maxGridPosY = 0;
	float _minGridPosX = numeric_limits<float>::max(), _minGridPosY = numeric_limits<float>::max();
	for (int _i = 0; _i < _bodyCount; ++_i)
	{
		_minGridPosX = min(_minGridPosX, _bodies[_i].position.x - _bodies[_i].radius);
		_maxGridPosX = max(_maxGridPosX, _bodies[_i].position.x + _bodies[_i].radius);
		_minGridPosY = min(_minGridPosY, _bodies[_i].position.y - _bodies[_i].radius);
		_maxGridPosY = max(_maxGridPosY, _bodies[_i].position.y + _bodies[_i].radius);
	}

	grid.Configure(_maxGridPosX - _minGridPosX, _maxGridPosY - _minGridPosY, _minGridPosX, _minGridPosY, 2.0f * max(settings.maxRadius, settings.pegRadius));
	grid.Build(_bodyCount, [&](const int _index) { return sf::Vector2f(_bodies[_index].position.x, _bodies[_index].position.y); });

	broadBodies.resize(_bodyCount);
	for (int _i = 0; _i < _bodyCount; ++_i)
	{
		broadBodies[_i].x = _bodies[grid.ItemAt(_i)].position.x;
		broadBodies[_i].y = _bodies[grid.ItemAt(_i)].position.y;
		broadBodies[_i].radius = _bodies[grid.ItemAt(_i)].radius;
	}


	maxRow = grid.GetRowCount() - 1;
	maxCol = grid.GetColumnCount() - 1;

	pairs.clear();

	const int _batchSize = 512;
	const int _batchCount = (_bodyCount + _batchSize - 1) / _batchSize;
	vector<vector<Pair>> _localPairs(_batchCount);
	_pool.ParallelFor(_bodyCount, _batchSize, [this, _firstMoving, &_localPairs](int _batch, int _begin, int _end)
		{
			_localPairs[_batch] = FindPairs(_begin, _end, _firstMoving);
		});

	size_t _localPairsSize = 0;
	for (auto& _local : _localPairs)
	{
		_localPairsSize += _local.size();
	}
	pairs.resize(_localPairsSize);
	size_t _offset = 0;
	for (const auto& _local : _localPairs)
	{
		memcpy(pairs.data() + _offset, _local.data(), _local.size() * sizeof(Pair));
		_offset += _local.size();
	}
}

vector<Pair> CollisionDetector::FindPairs(const int _indexStart, const int _indexEnd, const int _firstMoving) const
{
	std::vector<Pair> _localPairs;
	for (int _index = _indexStart; _index < _indexEnd; ++_index)
	{
		int _original = grid.ItemAt(_index);
		const float _bx = broadBodies[_index].x;
		const float _by = broadBodies[_index].y;
		const float _br = broadBodies[_index].radius;

		const int _cellIndex = grid.CellOf(_original);
		const int _cellX = grid.CellX(_cellIndex);
		const int _cellY = grid.CellY(_cellIndex);

		const int _yEnd = min(_cellY + 1, maxRow);
		const int _xStart = max(_cellX - 1, 0);
		const int _xEnd = min(_cellX + 1, maxCol);
		const unsigned int _movingRange = static_cast<unsigned int>(_original - _firstMoving);

		for (int _y = max(_cellY - 1, 0); _y <= _yEnd; ++_y)
		{
			const int _cellAtY = _y * grid.GetColumnCount();
			for (int _x = _xStart; _x <= _xEnd; ++_x)
			{
				const int _cell = _cellAtY + _x;
				const int _slotEnd = grid.CellEnd(_cell);
				for (int _slot = grid.CellBegin(_cell); _slot < _slotEnd; ++_slot)
				{
					const int _other = grid.ItemAt(_slot);
					if (static_cast<unsigned int>(_other - _firstMoving) <= _movingRange)
					{
						continue;
					}

					const BroadBody& _otherBody = broadBodies[_slot];
					const float _reach = _br + _otherBody.radius;
					if (abs(_bx - _otherBody.x) < _reach && abs(_by - _otherBody.y) < _reach)
					{
						_localPairs.push_back({ _original, _other });
					}
				}
			}
		}
	}
	return _localPairs;
}