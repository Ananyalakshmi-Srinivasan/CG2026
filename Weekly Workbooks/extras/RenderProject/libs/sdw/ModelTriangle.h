#pragma once

#include <glm/glm.hpp>
#include <string>
#include <array>
#include <vector>
#include "Colour.h"
#include "TexturePoint.h"

struct ModelTriangle {
	std::array<glm::vec3, 3> vertices{};
	std::array<TexturePoint, 3> texturePoints{};
	std::array<glm::vec3, 3> vertexNormals{};

	// bool applyHardShadows = true; // toggle to false for sphere and bunny.
	bool applyShading = false; // toggle true for cornell box.
	int modelID;

	Colour colour{};
	glm::vec3 normal{};
	// std::vector<glm::vec3> vertexNormals{glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f)};
	// initialises the array with three 0.0f,0.0f,0.0f verticies

	ModelTriangle();
	ModelTriangle(const glm::vec3 &v0, const glm::vec3 &v1, const glm::vec3 &v2, Colour trigColour);
	friend std::ostream &operator<<(std::ostream &os, const ModelTriangle &triangle);
};
