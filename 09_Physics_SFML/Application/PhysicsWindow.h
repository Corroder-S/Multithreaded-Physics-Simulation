#pragma once

#include <SFML/Graphics.hpp>

#include <chrono>
#include <string>

#include "../Common/SfmlHud.h"
#include "../Common/TraceRecorder.h"
#include "Rendu/BodyRenderer.h"
#include "PhysicsAppSettings.h"
#include "Simulation/PhysicsWorld.h"

using namespace std;

/*
* La fenêtre : clavier, souris, simulation, rendu, HUD et défi.
* Touches : M mono/multi, Haut/Bas threads, C défi, T trace, R reset, Espace pause, F12 capture.
* Souris : clic gauche attire, clic droit repousse.
*/
class PhysicsWindow
{
public:
	explicit PhysicsWindow(const PhysicsAppSettings& _settings);

	/* _autoCaptureFrame > 0 : capture l'écran à cette frame puis ferme */
	int Run(const int _autoCaptureFrame);

private:
	void HandleEvents();
	void HandleKey(const sf::Keyboard::Key _key);
	MouseInput ReadMouse() const;
	void Render(const int _autoCaptureFrame);
	void EndFrame();
	void ApplyThreading();

	const PhysicsAppSettings& settings;
	PhysicsWorld world;
	sf::RenderWindow window;
	BodyRenderer renderer; // Après la fenêtre : sa texture a besoin d'un contexte OpenGL
	Hud hud;
	FrameProfile profile;
	Challenge challenge;
	TraceRecorder trace;
	sf::VertexArray vertices;

	bool multithreaded = false;
	int threadCount = 1;
	bool paused = false;
	bool screenshotRequested = false;
	int frameIndex = 0;
	string message;
	chrono::steady_clock::time_point frameStart;
};
