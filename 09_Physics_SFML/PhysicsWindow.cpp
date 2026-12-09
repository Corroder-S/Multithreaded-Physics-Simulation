#include "PhysicsWindow.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>

#include "../Common/HardwareInfo.h"
#include "../Common/Profiler.h"
#include "../Common/ScreenCapture.h"

PhysicsWindow::PhysicsWindow(const PhysicsAppSettings& _settings)
	: settings(_settings),
	world(_settings.physics, _settings.seed),
	window(sf::VideoMode({ static_cast<unsigned int>(_settings.physics.worldWidth), static_cast<unsigned int>(_settings.physics.worldHeight) }),
		_settings.title + " - Multithreading C++", sf::Style::Titlebar | sf::Style::Close),
	challenge("balles", _settings.challengeMinimumStep),
	trace("trace_physique.json", _settings.traceFrames),
	threadCount(HardwareInfo::DefaultThreadCount())
{
	window.setVerticalSyncEnabled(false); // Sinon les FPS sont bloqués à la fréquence de l'écran
	if (!hud.Load())
	{
		cout << "Police introuvable : HUD desactive" << endl;
	}
	if (!renderer.IsTextureReady())
	{
		cout << "Texture des balles : echec" << endl;
	}
	world.Reset(settings.windowCount);
	ApplyThreading();
}

int PhysicsWindow::Run(const int _autoCaptureFrame)
{
	Profiler::SetThreadName("Main");
	frameStart = chrono::steady_clock::now();

	while (window.isOpen())
	{
		HandleEvents();
		if (!paused)
		{
			world.Step(settings.deltaTime, ReadMouse(), profile);
		}
		renderer.BuildVertices(world, vertices, profile);
		Render(_autoCaptureFrame);
		EndFrame();
	}

	if (challenge.GetBest() > 0)
	{
		cout << "Record du defi : " << challenge.GetBest() << " balles a 60 FPS" << endl;
	}
	return EXIT_SUCCESS;
}

void PhysicsWindow::HandleEvents()
{
	while (const optional<sf::Event> _event = window.pollEvent())
	{
		if (_event->is<sf::Event::Closed>())
		{
			window.close();
		}
		else if (const sf::Event::KeyPressed* _key = _event->getIf<sf::Event::KeyPressed>())
		{
			HandleKey(_key->code);
		}
	}
}

void PhysicsWindow::HandleKey(const sf::Keyboard::Key _key)
{
	switch (_key)
	{
	case sf::Keyboard::Key::Escape:
		window.close();
		break;
	case sf::Keyboard::Key::M:
		multithreaded = !multithreaded;
		ApplyThreading();
		break;
	case sf::Keyboard::Key::Up:
	case sf::Keyboard::Key::Add:
		threadCount = min(threadCount + 1, 64);
		ApplyThreading();
		break;
	case sf::Keyboard::Key::Down:
	case sf::Keyboard::Key::Subtract:
		threadCount = max(threadCount - 1, 1);
		ApplyThreading();
		break;
	case sf::Keyboard::Key::R:
		world.Reset(settings.windowCount);
		challenge.Stop();
		break;
	case sf::Keyboard::Key::C:
		if (challenge.IsActive())
		{
			challenge.Stop();
		}
		else
		{
			world.Reset(settings.challengeStartCount); // Le défi part de peu et monte
			challenge.Start();
		}
		break;
	case sf::Keyboard::Key::T:
		message = trace.Start();
		break;
	case sf::Keyboard::Key::Space:
		paused = !paused;
		break;
	case sf::Keyboard::Key::F12:
		screenshotRequested = true;
		break;
	default:
		break;
	}
}

MouseInput PhysicsWindow::ReadMouse() const
{
	MouseInput _mouse;
	const sf::Vector2i _pixel = sf::Mouse::getPosition(window);
	_mouse.position = { static_cast<float>(_pixel.x), static_cast<float>(_pixel.y) };
	if (window.hasFocus() && sf::Mouse::isButtonPressed(sf::Mouse::Button::Left))
	{
		_mouse.direction = 1;
	}
	else if (window.hasFocus() && sf::Mouse::isButtonPressed(sf::Mouse::Button::Right))
	{
		_mouse.direction = -1;
	}
	return _mouse;
}

void PhysicsWindow::Render(const int _autoCaptureFrame)
{
	/* SFML dessine depuis le thread principal uniquement */
	StageScope _scope(profile, "Rendu");
	window.clear(sf::Color(15, 35, 64));
	window.draw(vertices, sf::RenderStates(&renderer.GetTexture()));

	HudInfo _info;
	_info.title = settings.title;
	_info.lines.push_back(to_string(world.GetBallCount()) + " balles, " + to_string(world.GetContactCount()) + " contacts   " + challenge.GetStatus());
	_info.lines.push_back("Mode : " + world.GetModeLabel());
	if (!message.empty())
	{
		_info.lines.push_back(message);
	}
	_info.controls = "M mono/multi   Haut/Bas threads   C defi   T trace   R reset\nEspace pause   F12 capture   Clic gauche attire, clic droit repousse";
	hud.Draw(window, _info, profile);

	++frameIndex;
	if (screenshotRequested || frameIndex == _autoCaptureFrame)
	{
		screenshotRequested = false;
		message = ScreenCapture::Save(window, "capture_physique.png");
		if (frameIndex == _autoCaptureFrame)
		{
			window.close();
		}
	}
	window.display();
}

void PhysicsWindow::EndFrame()
{
	const auto _now = chrono::steady_clock::now();
	const double _frameMs = chrono::duration<double, milli>(_now - frameStart).count();
	frameStart = _now;
	profile.EndFrame(_frameMs);

	const int _toAdd = challenge.Update(_frameMs, world.GetBallCount());
	if (_toAdd > 0)
	{
		world.AddBalls(_toAdd);
	}

	const string _traceMessage = trace.EndFrame();
	if (!_traceMessage.empty())
	{
		message = _traceMessage;
	}
}

void PhysicsWindow::ApplyThreading()
{
	world.SetThreading(multithreaded, threadCount);
}
