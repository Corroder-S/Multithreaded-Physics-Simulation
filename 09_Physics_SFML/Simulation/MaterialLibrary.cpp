#include "MaterialLibrary.h"

MaterialLibrary::MaterialLibrary()
	: steel(Make("Acier", 0.3f, 0.1f, sf::Color(169, 192, 214))),
	rubber(Make("Caoutchouc", 0.5f, 0.3f, sf::Color(255, 140, 90))),
	wood(Make("Bois", 0.25f, 0.4f, sf::Color(91, 200, 238)))
{
}

shared_ptr<const Material> MaterialLibrary::Make(const string& _name, const float _restitution, const float _friction, const sf::Color _color)
{
	auto _material = make_shared<Material>();
	_material->name = _name;
	_material->restitution = _restitution;
	_material->friction = _friction;
	_material->color = _color;
	return _material;
}
