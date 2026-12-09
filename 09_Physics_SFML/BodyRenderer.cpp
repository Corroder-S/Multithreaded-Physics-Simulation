#include "BodyRenderer.h"

#include <algorithm>
#include <cmath>

BodyRenderer::BodyRenderer()
{
	/* Un disque blanc au bord adouci, teinté par la couleur de chaque corps */
	sf::Image _image({ textureSize, textureSize }, sf::Color::Transparent);
	const float _center = textureSize * 0.5f;
	for (unsigned int y = 0; y < textureSize; ++y)
	{
		for (unsigned int x = 0; x < textureSize; ++x)
		{
			const float _dx = x + 0.5f - _center;
			const float _dy = y + 0.5f - _center;
			const float _edge = _center - sqrt(_dx * _dx + _dy * _dy); // > 0 : dans le disque
			const float _alpha = clamp(_edge, 0.0f, 1.0f);              // Bord adouci sur un pixel
			_image.setPixel({ x, y }, sf::Color(255, 255, 255, static_cast<uint8_t>(255 * _alpha)));
		}
	}
	textureReady = disc.loadFromImage(_image);
	disc.setSmooth(true);
}

void BodyRenderer::BuildVertices(const PhysicsWorld& _world, sf::VertexArray& _vertices, FrameProfile& _profile) const
{
	StageScope _scope(_profile, "Sommets");

	const vector<Body>& _bodies = _world.GetBodies();
	const float _size = static_cast<float>(textureSize);
	_vertices.setPrimitiveType(sf::PrimitiveType::Triangles);
	_vertices.resize(_bodies.size() * 6);

	for (size_t _index = 0; _index < _bodies.size(); ++_index)
	{
		const Body& _body = _bodies[_index];
		const float _left = _body.position.x - _body.radius;
		const float _right = _body.position.x + _body.radius;
		const float _top = _body.position.y - _body.radius;
		const float _bottom = _body.position.y + _body.radius;
		_vertices[_index * 6 + 0] = sf::Vertex{ { _left, _top }, _body.color, { 0.0f, 0.0f } };
		_vertices[_index * 6 + 1] = sf::Vertex{ { _right, _top }, _body.color, { _size, 0.0f } };
		_vertices[_index * 6 + 2] = sf::Vertex{ { _right, _bottom }, _body.color, { _size, _size } };
		_vertices[_index * 6 + 3] = sf::Vertex{ { _left, _top }, _body.color, { 0.0f, 0.0f } };
		_vertices[_index * 6 + 4] = sf::Vertex{ { _right, _bottom }, _body.color, { _size, _size } };
		_vertices[_index * 6 + 5] = sf::Vertex{ { _left, _bottom }, _body.color, { 0.0f, _size } };
	}
}
