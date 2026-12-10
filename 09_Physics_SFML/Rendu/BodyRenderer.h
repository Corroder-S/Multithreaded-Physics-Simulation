#pragma once

#include <SFML/Graphics.hpp>

#include "../Common/SfmlHud.h"
#include "Simulation/PhysicsWorld.h"

/*
* Fabrique les sommets à dessiner : un carré texturé par un disque, teinté de la couleur du corps.
* Un carré texturé coûte moins cher qu'un cercle en triangles.
* Le dessin lui-même (window.draw) reste sur le thread principal : SFML l'exige.
*/
class BodyRenderer
{
public:
	static const unsigned int textureSize = 64;

	BodyRenderer();

	bool IsTextureReady() const
	{
		return textureReady;
	}

	const sf::Texture& GetTexture() const
	{
		return disc;
	}

	void BuildVertices(const PhysicsWorld& _world, sf::VertexArray& _vertices, FrameProfile& _profile) const;

private:
	sf::Texture disc;
	bool textureReady = false;
};
