#include "PhysicsWorld.h"

#include <algorithm>
#include <cmath>

PhysicsWorld::PhysicsWorld(const PhysicsSettings& _settings, const unsigned int _seed)
	: settings(_settings), seed(_seed), random(_seed), detector(settings)
{
}

void PhysicsWorld::Reset(const int _ballCount)
{
	random.seed(seed); // Même graine = même scène : indispensable pour comparer mono et multi
	bodies.clear();
	AddPegs();
	AddBalls(_ballCount);
}

void PhysicsWorld::AddPegs()
{
	/* Les picots : fixes (masse infinie), en quinconce */
	int _row = 0;
	for (float _y = settings.pegTop; _y <= settings.pegBottom; _y += settings.pegSpacing * 0.87f, ++_row)
	{
		const float _offset = (_row % 2 == 0) ? 0.0f : settings.pegSpacing * 0.5f;
		for (float _x = settings.pegSpacing * 0.5f + _offset; _x < settings.worldWidth; _x += settings.pegSpacing)
		{
			Body _peg;
			_peg.position = { _x, _y };
			_peg.radius = settings.pegRadius;
			_peg.inverseMass = 0.0f;
			_peg.material = materials.GetSteel();
			_peg.color = _peg.material->color;
			bodies.push_back(_peg);
		}
	}
	pegCount = static_cast<int>(bodies.size());
}

void PhysicsWorld::AddBalls(const int _count)
{
	/*
	* Les balles apparaissent dans le silo (en haut à gauche), rangées en lignes sans se chevaucher
	* (au-dessus des picots, puis en dessous).
	* La couleur dépend de la colonne de départ : on voit les balles se mélanger en traversant les picots.
	*/
	const float _spacing = settings.maxRadius * 2.0f + 0.5f;
	const int _columns = static_cast<int>((settings.worldWidth * settings.spawnFraction - _spacing) / _spacing);
	const int _topRows = static_cast<int>((settings.pegTop - settings.pegRadius - _spacing) / _spacing);
	const int _bottomRows = static_cast<int>((settings.worldHeight - settings.pegBottom - settings.pegRadius - _spacing) / _spacing);
	uniform_real_distribution<float> _radius(settings.minRadius, settings.maxRadius);
	uniform_real_distribution<float> _speed(-20.0f, 20.0f);

	for (int _index = 0; _index < _count; ++_index)
	{
		const int _column = _index % _columns;
		const int _row = (_index / _columns) % (_topRows + _bottomRows);
		float _y = _spacing * (0.5f + _row);
		if (_row >= _topRows)
		{
			_y = settings.pegBottom + settings.pegRadius + _spacing * (0.5f + _row - _topRows);
		}

		Body _ball;
		_ball.position = { _spacing * (1.0f + _column), _y };
		_ball.velocity = { _speed(random), _speed(random) };
		_ball.radius = _radius(random);
		_ball.inverseMass = 1.0f / (_ball.radius * _ball.radius); // Masse proportionnelle à la surface
		_ball.material = _ball.radius < (settings.minRadius + settings.maxRadius) * 0.5f ? materials.GetRubber() : materials.GetWood();
		const float _hue = static_cast<float>(_column) / _columns;
		_ball.color = sf::Color(static_cast<uint8_t>(91 + 164 * _hue), static_cast<uint8_t>(200 - 62 * _hue), static_cast<uint8_t>(238 - 147 * _hue));
		bodies.push_back(_ball);
	}
}

void PhysicsWorld::SetThreading(const bool _multithreaded, const int _threadCount)
{
	const int _targetWorkers = (_multithreaded && _threadCount > 1) ? _threadCount : 0;
	if (!pool || pool->GetThreadCount() != _targetWorkers)
	{
		pool = make_unique<ThreadPool>(_targetWorkers);
	}
	multithreaded = _targetWorkers > 0;
	threadCount = _threadCount;
}

string PhysicsWorld::GetModeLabel() const
{
	if (!multithreaded)
	{
		return "Mono";
	}
	return "Multi, " + to_string(threadCount) + " threads (a coder : tout tourne encore sur 1 thread)";
}

void PhysicsWorld::Step(const float _deltaTime, const MouseInput& _mouse, FrameProfile& _profile)
{
	/*
	* TODO : quand multithreaded est vrai, répartir le travail sur threadCount threads.
	* Le mode mono doit rester disponible : le test compare les deux.
	*/
	const float _subDeltaTime = _deltaTime / settings.substeps;

	for (int _substep = 0; _substep < settings.substeps; ++_substep)
	{
		{
			StageScope _scope(_profile, "Integration");
			IntegrateVelocities(_subDeltaTime, _mouse);
		}
		{
			StageScope _scope(_profile, "Broad phase");
			detector.BroadPhase(bodies, pegCount, *pool);
		}
		{
			StageScope _scope(_profile, "Narrow phase");
			detector.NarrowPhase(bodies, _subDeltaTime, *pool);
		}
		{
			StageScope _scope(_profile, "Solveur");
			solver.Solve(detector.GetContacts(), bodies, settings.solverIterations, *pool);
		}
		{
			StageScope _scope(_profile, "Integration");
			IntegratePositions(_subDeltaTime);
		}
	}
}

void PhysicsWorld::IntegrateVelocities(const float _subDeltaTime, const MouseInput& _mouse)
{
	const float _mouseRadiusSquared = settings.mouseRadius * settings.mouseRadius;

	for (int _index = pegCount; _index < static_cast<int>(bodies.size()); ++_index)
	{
		Body& _body = bodies[_index];
		sf::Vector2f _acceleration(0.0f, settings.gravity);

		if (_mouse.direction != 0)
		{
			const sf::Vector2f _toMouse = _mouse.position - _body.position;
			const float _distanceSquared = _toMouse.x * _toMouse.x + _toMouse.y * _toMouse.y;
			if (_distanceSquared < _mouseRadiusSquared && _distanceSquared > 1.0f)
			{
				_acceleration += _toMouse / sqrt(_distanceSquared) * settings.mouseForce * static_cast<float>(_mouse.direction);
			}
		}
		_body.velocity += _acceleration * _subDeltaTime;
	}
}

void PhysicsWorld::IntegratePositions(const float _subDeltaTime)
{
	for (int _index = pegCount; _index < static_cast<int>(bodies.size()); ++_index)
	{
		Body& _body = bodies[_index];
		_body.velocity *= 0.999f; // Frottement de l'air
		_body.position += _body.velocity * _subDeltaTime;

		/* Les murs : on replace la balle et on inverse sa vitesse, avec une perte */
		const float _radius = _body.radius;
		const float _restitution = _body.material->restitution;
		if (_body.position.x < _radius || _body.position.x > settings.worldWidth - _radius)
		{
			_body.position.x = clamp(_body.position.x, _radius, settings.worldWidth - _radius);
			_body.velocity.x *= -_restitution;
		}
		if (_body.position.y < _radius || _body.position.y > settings.worldHeight - _radius)
		{
			_body.position.y = clamp(_body.position.y, _radius, settings.worldHeight - _radius);
			_body.velocity.y *= -_restitution;
		}
	}
}

uint64_t PhysicsWorld::GetChecksum() const
{
	/* FNV-1a sur les positions et vitesses : le moindre bit différent change l'empreinte */
	uint64_t _hash = 1469598103934665603ull;
	for (const Body& _body : bodies)
	{
		const float _values[4] = { _body.position.x, _body.position.y, _body.velocity.x, _body.velocity.y };
		const unsigned char* _bytes = reinterpret_cast<const unsigned char*>(_values);
		for (size_t _index = 0; _index < sizeof(_values); ++_index)
		{
			_hash = (_hash ^ _bytes[_index]) * 1099511628211ull;
		}
	}
	return _hash;
}
