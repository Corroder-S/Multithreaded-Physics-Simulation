#include "PhysicsBench.h"

#include <chrono>
#include <cstdlib>

#include "../Common/BenchReport.h"
#include "../Common/Profiler.h"
#include "Rendu/BodyRenderer.h"
#include "Simulation/PhysicsWorld.h"

PhysicsBench::PhysicsBench(const PhysicsAppSettings& _settings)
	: settings(_settings)
{
}

int PhysicsBench::Run() const
{
	BenchReport _report("bench_physique.csv");
	const BodyRenderer _renderer;

	for (const int _threads : settings.benchThreadCounts)
	{
		PhysicsWorld _world(settings.physics, settings.seed);
		_world.Reset(settings.benchCount);
		_world.SetThreading(_threads > 1, _threads);
		FrameProfile _profile;
		sf::VertexArray _vertices;

		for (int _frame = 0; _frame < settings.benchWarmupFrames + settings.benchMeasuredFrames; ++_frame)
		{
			const auto _start = chrono::steady_clock::now();
			_world.Step(settings.deltaTime, MouseInput(), _profile);
			_renderer.BuildVertices(_world, _vertices, _profile);
			const double _frameMs = chrono::duration<double, milli>(chrono::steady_clock::now() - _start).count();
			_profile.EndFrame(_frameMs);
			Profiler::Clear();

			if (_frame >= settings.benchWarmupFrames)
			{
				_report.AddFrame(_profile, _frameMs);
			}
		}
		_report.EndRun(_threads);
	}
	_report.Finish();
	return EXIT_SUCCESS;
}
