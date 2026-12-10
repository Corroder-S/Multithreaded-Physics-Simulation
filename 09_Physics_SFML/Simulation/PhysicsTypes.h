#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>

#include <memory>
#include <string>

using namespace std;

/*
* ============================================================
* SUJET 3 - PHYSIQUE : LES DONNÉES
* ============================================================
*/

/* Ce dont un corps est fait. Partagé entre tous les corps du même matériau */
struct Material
{
	string name;
	float restitution = 0.3f; // 0 : mou, 1 : rebondit sans perte
	float friction = 0.2f;
	sf::Color color;
};

struct Body
{
	sf::Vector2f position;
	sf::Vector2f velocity;
	float radius = 1.0f;
	float inverseMass = 0.0f; // 0 : objet fixe (les picots)
	sf::Color color;
	shared_ptr<const Material> material; // Partagé : le matériau vit tant qu'un corps l'utilise
};

/* Deux corps assez proches pour peut-être se toucher (sortie de la broad phase) */
struct Pair
{
	int a = 0;
	int b = 0;
};

/* Un vrai contact (sortie de la narrow phase), avec ce que le solveur a déjà appliqué */
struct Contact
{
	int a = 0;
	int b = 0;
	sf::Vector2f normal;         // De a vers b
	float normalMass = 0.0f;     // 1 / (1/ma + 1/mb)
	float bias = 0.0f;           // Vitesse de séparation visée (rebond + correction de pénétration)
	float friction = 0.0f;       // Frottement précalculé en narrow phase
	float normalImpulse = 0.0f;  // Cumul des passes du solveur
	float tangentImpulse = 0.0f;
};

struct MouseInput
{
	sf::Vector2f position;
	int direction = 0; // 1 : attire, -1 : repousse, 0 : rien
};

struct PhysicsSettings
{
	float worldWidth = 1600.0f;
	float worldHeight = 900.0f;
	float gravity = 700.0f;          // Pixels / s²
	int substeps = 4;
	int solverIterations = 10;
	float minRadius = 1.5f;
	float maxRadius = 3.0f;
	float spawnFraction = 0.4f;      // Le silo : les balles apparaissent dans les 40 % de gauche
	float pegRadius = 5.0f;
	float pegSpacing = 40.0f;
	float pegTop = 220.0f;           // Bande de picots entre pegTop et pegBottom
	float pegBottom = 520.0f;
	float positionCorrection = 0.2f; // Part de la pénétration corrigée à chaque sous-pas
	float mouseForce = 5000.0f;
	float mouseRadius = 160.0f;
};
