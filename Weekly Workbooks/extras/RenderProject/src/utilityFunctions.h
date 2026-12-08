#pragma once

#include "CanvasPoint.h"
#include <Colour.h>
#include <map>
#include <vector>
#include <ModelTriangle.h>
#include "Model.h"

#include <glm/glm.hpp>
#include <glm/gtx/io.hpp>


class utilityFunctions {
   public:
      static std::vector<ModelTriangle> readObjFile(std::string filename, std::vector<ModelTriangle>& triangles, float scaleFactor,std::map<std::string,Colour>& colourMap, int modelID, std::vector<Model> &model);

      Model getModelFromTriangleIndex(int index, std::vector<Model> models, std::vector<ModelTriangle> triangles);

      static std::map<std::string, Colour> readMatFile(std::string filename, std::map<std::string,Colour>& colourTable);
      static void loadModel(std::string objFile, std::string matFile, std::vector<ModelTriangle> &triangles, std::map<std::string,Colour> &colourMap, float scaleFactor, int modelID, std::vector<Model> &model);
      static std::vector<float> interpolateSingleFloats(float from, float to, int numberOfValues);
      static std::vector<glm::vec3> interpolateThreeElementValues(glm::vec3 from, glm::vec3 to, int numberOfValues);
      static uint32_t convertColourToUint32(const Colour& colour);

      static Colour convertUint32ToColour(uint32_t uIntColour);

      static float getCosAngle(glm::vec3 cameraPosition, glm::vec3 sceneVector);
      static float getSinAngle(glm::vec3 cameraPosition, glm::vec3 sceneVector);
      static glm::vec3 translateCameraPosition(glm::vec3 cameraPosition, glm::vec3 translationVector);
      static std::vector<float> clearDepthBuffer(std::vector<float> depthBuffer);
      static glm::mat3 panMatrix(float angle);
      static glm::mat3 tiltMatrix(float angle);
      static glm::mat3 rollMatrix(float angle);

      // static Model getModelByID(std::vector<Model> &models, int modelID);
      static glm::mat3 rotateOrientation(glm::mat3 rotationMatrix, glm::mat3 cameraOrientation);
      static glm::vec3 orbit(glm::vec3 cameraPosition, glm::vec3 axisVector ,glm::mat3 rotationMatrix);
      static glm::mat3 lookAt(glm::vec3 cameraPosition ,glm::vec3 centreOfScene, glm::mat3 cameraOrientation);
      static bool triangleOffScreen(CanvasPoint p1, CanvasPoint p2, CanvasPoint p3);

      // static bool activateOrbit(bool orbit);
      // static bool activateLookAt(bool lookAt);
      const double PI = 3.141592653589793;

};