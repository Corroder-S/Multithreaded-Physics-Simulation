#pragma once

#include <memory>

#include "PhysicsTypes.h"

using namespace std;

/* Les matériaux du monde, créés une fois. Les corps en gardent un pointeur partagé */
class MaterialLibrary
{
public:
	MaterialLibrary();

	shared_ptr<const Material> GetSteel() const // Les picots
	{
		return steel;
	}

	shared_ptr<const Material> GetRubber() const // Les petites balles
	{
		return rubber;
	}

	shared_ptr<const Material> GetWood() const // Les grosses balles
	{
		return wood;
	}

private:
	static shared_ptr<const Material> Make(const string& _name, const float _restitution, const float _friction, const sf::Color _color);

	shared_ptr<const Material> steel;
	shared_ptr<const Material> rubber;
	shared_ptr<const Material> wood;
};
