#include "utilityFunctions.h"
#include <Colour.h>
#include <ModelTriangle.h>
#include "Model.h"
#include <Utils.h>
#include <DrawingWindow.h>
#include <map>
#include <vector>
#include <glm/glm.hpp>

#include "Renderer.h"

std::map<std::string, Colour> utilityFunctions::readMatFile(std::string filename, std::map<std::string,Colour> &colourMap) {
	std::ifstream file(filename); // read file
	std::string currentLine; // string to store each line
	std::string nameOfColour; // key Colour

	bool isLineRGB = false;

	while (getline (file, currentLine)) {

		std::vector<std::string> tokens = split(currentLine, ' '); // gets the first character after space of each line.

		if (isLineRGB) {
			Colour colour;
			// --> first number red , second number green, third number blue
			colour.red = std::round(std::stof(tokens[1]) *255.0f); // indexing starts at 1.
			colour.green = std::round(std::stof(tokens[2])*255.0f); // indexing starts at 2.
			colour.blue = std::round(std::stof(tokens[3])*255.0f); // indexing starts at 3.

			isLineRGB = false;
			colourMap.emplace(nameOfColour,colour);
		}
		// is a new colour being declared?
		if (tokens[0] == "newmtl") {
			// create new colour
			nameOfColour = tokens[1];
			isLineRGB = true;
		}
	}
	return colourMap;
}

std::vector<ModelTriangle> utilityFunctions::readObjFile(std::string filename, std::vector<ModelTriangle>& savedTriangle, float scaleFactor, std::map<std::string,Colour>& colourMap, int modelID, std::vector<Model> &models) {

	std::ifstream file(filename); // read file
	std::string currentLine; // string to store each line
	std::vector<glm::vec3> verticesList; // stores verticies
	std::vector<glm::vec2> vertexTextures;
	std::vector<glm::vec3> normalsList; // stores vertex normals.
	bool fileHasNormals = false;
	std::vector<float> vertexList;

	Colour currentColour = Colour(255,255,255);
	std::map<std::vector<int>, Colour> faces;
	std::map<std::vector<int>, std::vector<int>> faceTextures; // face textures
	std::map<std::vector<int>, std::vector<int>> faceToNormalMap; // vertex normal

	std::vector<std::string> objectNames;
	int modelStartPointer = savedTriangle.size();
	int triangleCount = 0;


	while (getline (file, currentLine)) {

		std::vector<std::string> tokens = split(currentLine, ' '); // gets the first character after space of each line

		if (tokens[0] == "usemtl") {
			// set the current colour being processed from the colour table
			currentColour = colourMap.find(tokens[1])->second;
		}

		if (tokens[0] == "o") {
			objectNames.push_back(tokens[1]);
		}

		if (currentLine[0] == 'v') {
			if (currentLine[1] == 't') { // texture line. add textures
				glm::vec2 textures;
				std::vector<std::string> lineTokens = split(currentLine, ' ');
				for (int i = 1; i <= lineTokens.size(); i++) { // should always be 3.
					if (lineTokens[i] == "t") continue;  // avoid first letter
					if (i == 1) textures.x = std::stof(lineTokens[i]);
					if (i == 2) textures.y = std::stof(lineTokens[i]);
				}
				vertexTextures.push_back(textures);

			} else if (currentLine[1] == 'n') { // add normal to normals list!!! --> can just index from this with vertex index to get vertex norm!!
				fileHasNormals = true;

				glm::vec3 normals;
				std::vector<std::string> lineTokens = split(currentLine, ' ');
				for (int i = 1; i <= lineTokens.size(); i++) {
					if (lineTokens[i] == "n") continue; // avoids first letter
					if (i == 1) normals.x = std::stof(lineTokens[i]);
					if (i == 2) normals.y = std::stof(lineTokens[i]);
					if (i == 3) normals.z = std::stof(lineTokens[i]);
				}
				normalsList.push_back(normals);
			}
			else {
				glm::vec3 vertices;

				std::vector<std::string> lineTokens = split(currentLine, ' ');

				for (int i = 1; i <= lineTokens.size(); i++) { // should always be 3.
					if (lineTokens[i] == "v") continue;  // avoid first letter
					// stof --> string to float.
					// scale factor --> avoids bunnyzilla

					if (i == 1) vertices.x = std::stof(lineTokens[i]) * scaleFactor;
					if (i == 2) vertices.y = std::stof(lineTokens[i]) * scaleFactor;
					if (i == 3) vertices.z = std::stof(lineTokens[i]) * scaleFactor;
				}
				verticesList.push_back(vertices);
			}

		} else if (currentLine[0] == 'f') {
			std::vector<int> newFace;
			std::vector<int> faceText;
			std::vector<std::string> lineTokens = split(currentLine, ' ');

			// tokens are formatted like '2/'; make sure we only get the number
			for (const auto& token : lineTokens) {
				if (token == "f") continue;  // avoid first letter
				// must split tokens again to get rid of //
				// std::cout << token << std::endl;
				std::vector<std::string> splitToken = split(token, '/');
				if (!splitToken.empty() && !splitToken[0].empty()) {
					int vertexNumber = std::stoi(splitToken[0]);
					//vertices in OBJ are indexed from 1 --> hence when fetching the vertices from vertex list, subtract one from the index stored in the face list.
					newFace.push_back(vertexNumber-1); // push the index of the side to the vectorList

					if (!splitToken[1].empty()) {
						// for a texture format is: f/texture index --> so splitToken[1] won't be empty.
						int textNumber = std::stoi(splitToken[1]);
						faceText.push_back(textNumber-1);
						faceTextures.insert({newFace, faceText});
					}
					else { // for no texture and no normal. --> file has normal won't be set true therefore don't need to add anything for normals here.
						faceText.push_back(-1);
						faceTextures.insert({newFace, faceText});
					}

				}
			}
			faces.insert({newFace, currentColour});
		}
	}

	if (fileHasNormals == false) {
		int n = int(verticesList.size());
		for (int item = 0; item < n; item++) {
			glm::vec3 normal = glm::vec3(0.0,0.0,0.0);
			normalsList.push_back(normal);
		}
	}
	// go through all faces and create model triangles based on vertex information -- AFTER reading thru file
	for (const auto& [face, colour] : faces) {

		ModelTriangle modelTriangle;
		int counter = 0; // adds vertices to model triangle
		// iterate through all vertices in a face and find in vertex list
		for (const auto& vertexIndex : face) {
			modelTriangle.vertices[counter] = verticesList[vertexIndex];
			if (fileHasNormals) modelTriangle.vertexNormals[counter] = normalsList[vertexIndex]; // please work :o
			counter++;
		}

		std::vector<int> textures = faceTextures.find(face)->second;
		if (textures[0] != -1) {
			int texCounter = 0;
			for (const auto& textIndex : textures) {
				TexturePoint texPoint = TexturePoint(vertexTextures[textIndex].x, vertexTextures[textIndex].y);
				modelTriangle.texturePoints[texCounter] = texPoint;
				texCounter++;
			}
			modelTriangle.applyTexture = true;
		}

		modelTriangle.normal = glm::normalize(glm::cross((modelTriangle.vertices[1]-modelTriangle.vertices[0]),modelTriangle.vertices[2]-modelTriangle.vertices[0]));
		modelTriangle.colour = colour;


		if (fileHasNormals == false) {
			for (const auto& vertexIndex : face) {
				normalsList[vertexIndex] += modelTriangle.normal; // calculated the sum of vertexNormals for each vertex MUST normalise after.
			}
		}
		savedTriangle.push_back(modelTriangle);
		triangleCount++;
	}

	if (fileHasNormals == false) {
		for (auto & triangle : savedTriangle) {
			for (int v=0; v < 3; v++) {
				for (int t = 0; t < verticesList.size(); t++) {
					if (triangle.vertices[v] == verticesList[t]) {
						triangle.vertexNormals[v] = glm::normalize(normalsList[t]);
					}
				}
			}
		}
	} else {

	}

    int modelEndPointer = modelStartPointer + triangleCount -1;

	if (objectNames.size() > 1) {
		Model currentModel = Model("Room", savedTriangle, modelStartPointer, modelEndPointer, triangleCount);
		// std::cout << currentModel.modelName << std::endl;
		// std::cout << currentModel.modelStartPointer << std::endl;
		// std::cout << currentModel.modelEndPointer << std::endl;
		// std::cout << currentModel.countTriangles << std::endl;
		currentModel.modelID = modelID;

		models.push_back(currentModel);
	} else {
		Model currentModel = Model(objectNames[0], savedTriangle, modelStartPointer, modelEndPointer,triangleCount);
		currentModel.modelID = modelID;
		models.push_back(currentModel);
		// std::cout << currentModel.modelName << std::endl;
		// std::cout << currentModel.modelStartPointer << std::endl;
		// std::cout << currentModel.modelEndPointer << std::endl;
		// std::cout << currentModel.countTriangles << std::endl;
	}
	return savedTriangle;
}

Model utilityFunctions::getModelFromTriangleIndex(int index, std::vector<Model> models, std::vector<ModelTriangle> triangles) {
	for (auto& model : models) {
		if ((model.modelStartPointer >= index) && (index <= model.modelEndPointer)) {
			return model;
		}
	}
	return Model("no model exists", triangles, -1,-1,0);
}

void utilityFunctions::loadModel(std::string objFile, std::string matFile, std::vector<ModelTriangle> &triangles, std::map<std::string,Colour> &colourMap, float scaleFactor, int modelID, std::vector<Model> &models) {
	colourMap = readMatFile(matFile, colourMap);
	triangles = readObjFile(objFile, triangles, scaleFactor, colourMap,modelID,models);
}

std::vector<float> utilityFunctions::interpolateSingleFloats(float from, float to, int numberOfValues) {

	float difference = to-from; // find the difference between start and end/
	int intervals = numberOfValues -1;  // find the number of intervals
	float cDifference = difference/float(intervals); // find common difference between vector values.

	if (intervals == 0 ) {cDifference = 1.0;}

	std::vector <float> result;
	for (int i = 0; i < numberOfValues; i++) {
		result.push_back(from + cDifference*float(i)); // start + c.difference gives colour at different pixel
	}

	return result;
}

std::vector<glm::vec3> utilityFunctions::interpolateThreeElementValues(glm::vec3 from, glm::vec3 to, int numberOfValues) {

	glm::vec3 difference = to-from;
	glm::vec3 intervals((numberOfValues-1.0),(numberOfValues-1.0),(numberOfValues-1.0));
	glm::vec3 cDifference = difference/intervals;

	std::vector <glm::vec3> result;

	for (int i = 0; i < numberOfValues; i++) {
		glm::vec3 p = glm::vec3(i,i,i); // can only multiply by a vec3, hence make a vector p
		result.push_back(from + cDifference*p);
	}
	return result;
}

uint32_t utilityFunctions::convertColourToUint32(const Colour& colour) {
	uint32_t uIntColour = (255 << 24) + (colour.red << 16) + (colour.green << 8) + colour.blue; // UNSIGNED INTEGER (THEREFORE, NEGATIVE INTEGER)
	return uIntColour;
}

Colour utilityFunctions::convertUint32ToColour(uint32_t uIntColour) {
	Colour colour = Colour(((uIntColour >> 16) & 0xFF), ((uIntColour >> 8) & 0xFF), ((uIntColour) & 0xFF));
	return colour;
}

glm::vec3 utilityFunctions::translateCameraPosition(glm::vec3 cameraPosition, glm::vec3 translationVector) {
    if (glm::normalize(translationVector) == glm::vec3(0.0,0.0,0.0)) return cameraPosition;

	cameraPosition = cameraPosition + translationVector;
	return cameraPosition;
}

// get's cos theta between camera and a scene vector.
float utilityFunctions::getCosAngle(glm::vec3 cameraPosition, glm::vec3 sceneVector) {
    float dot = glm::dot(cameraPosition, sceneVector);
	float magCamera = length(cameraPosition);
	float magScene = length(sceneVector);
	float angle = dot/(magCamera*magScene);
	return angle;
}

float utilityFunctions::getSinAngle(glm::vec3 cameraPosition, glm::vec3 sceneVector) {
	glm::vec3 crossVec = glm::cross(cameraPosition, sceneVector);
	float cross = glm::length(crossVec);
	float magCamera = length(cameraPosition);
	float magScene = length(sceneVector);
	float angle = cross/(magCamera*magScene);
	return angle;
}

glm::mat3 utilityFunctions::panMatrix(float angle) {
	glm::vec3 col1(cos(angle), 0.0, -sin(angle));
	glm::vec3 col2(0.0, 1.0, 0.0);
	glm::vec3 col3(sin(angle), 0.0, cos(angle));
	glm::mat3 rotationMatrix = glm::mat3(col1, col2, col3);
	return rotationMatrix;
}

glm::mat3 utilityFunctions::rollMatrix(float angle) {
	glm::vec3 col1(cos(angle), sin(angle), 0.0);
	glm::vec3 col2(-sin(angle), cos(angle), 0.0);
	glm::vec3 col3(0.0, 0.0, 1.0);
	glm::mat3 rotationMatrix = glm::mat3(col1, col2, col3);
	return rotationMatrix;
}

glm::mat3 utilityFunctions::tiltMatrix(float angle) {
	glm::vec3 col1(1.0, 0.0, 0.0);
	glm::vec3 col2(0.0, cos(angle), sin(angle));
	glm::vec3 col3(0.0, -sin(angle), cos(angle));
	glm::mat3 rotationMatrix = glm::mat3(col1, col2, col3);
	return rotationMatrix;
}

glm::mat3 utilityFunctions::rotateOrientation(glm::mat3 rotationMatrix, glm::mat3 cameraOrientation) {
	glm::mat3 newCameraOrientation = rotationMatrix*cameraOrientation;
	return newCameraOrientation;
}

glm::vec3 utilityFunctions::orbit(glm::vec3 cameraPosition, glm::vec3 axisVector ,glm::mat3 rotationMatrix){
	glm::vec3 cameraRelative = cameraPosition - axisVector;
	cameraRelative = rotationMatrix*cameraRelative;
	cameraPosition = cameraRelative+axisVector;
	return cameraPosition;
}

glm::mat3 utilityFunctions::lookAt(glm::vec3 cameraPosition,glm::vec3 centreOfScene, glm::mat3 cameraOrientation) {

	glm::vec3 forwardVector = centreOfScene - cameraPosition;
		// centre (0,0,0) , camera (0,0,4) , forward(direction) (0,0,-4)
	forwardVector = glm::normalize(forwardVector);
	glm::vec3 vertical(0.0,1.0,0.0);
	glm::vec3 rightVector =  glm::cross(forwardVector,vertical); // slides have these the other way
	glm::vec3 upVector = glm::cross(rightVector,forwardVector); // slide had this the other way.

	cameraOrientation = glm::mat3(rightVector, upVector, forwardVector);
	return cameraOrientation;
}

bool utilityFunctions::triangleOffScreen(CanvasPoint p1, CanvasPoint p2, CanvasPoint p3) {
	bool triangleOffScreen = false;
	if (p1.x < 0 && p2.x < 0 && p3.x < 0) triangleOffScreen = true;
	if (p1.x > WIDTH && p2.x >WIDTH && p3.x >WIDTH) triangleOffScreen = true;
	if (p1.y < 0 && p2.y < 0 && p3.y < 0) triangleOffScreen = true;
	if (p1.y >HEIGHT && p2.y >HEIGHT&& p3.y >HEIGHT) triangleOffScreen = true;
	return triangleOffScreen;
}

std::vector<float> utilityFunctions::clearDepthBuffer(std::vector<float> depthBuffer) {
	for (float & i : depthBuffer) {
		i = 0.0;
	}
	return depthBuffer;
}