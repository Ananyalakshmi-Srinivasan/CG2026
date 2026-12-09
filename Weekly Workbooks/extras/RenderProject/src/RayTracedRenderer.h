#pragma once
#include "utilityFunctions.h"
#include "Renderer.h"
#include "Model.h"
#include <Colour.h>
#include <map>
#include "../libs/sdw/RayTriangleIntersection.h"
#include <glm/glm.hpp>
#include <glm/gtx/io.hpp>

#include "TextureMap.h"


class RayTracedRenderer: public Renderer {
   public:
      glm::vec3& cameraPosition;
      glm::vec3& lightPosition;
      std::vector<glm::vec3> lightArray;
      glm::mat3& cameraOrientation;

      const float& focalLength;
      const std::map<std::string, Colour>& colourPalette;
      const std::vector<ModelTriangle>& triangles;
      const std::vector<Model>& models;
      std::vector <glm::vec3> lightPositions;
      const TextureMap& textureMap;
      const TextureMap& envMap;
      int cornellBoxEnd;
      int sphereEnd;

      const double PI = 2*acos(0.0);

      bool orbit;
      bool lookAt;
      bool enableReflection = false;
      bool enableEnvMap = false;

      // bool shadowRegion = true; // enable shadows
      bool useSoftShadows = false;
      bool gourardShade; // enable gourard shading
      bool phongShade; // enable phong shading
      // const double PI = 3.141592653589793;

      void draw(DrawingWindow &window) override;
      RayTriangleIntersection getClosestIntersection(glm::vec3 rayDirection, glm::vec3 cameraPosition, std::vector<ModelTriangle> triangles);

      //Colour castSoftShadows(glm::vec3 lightPosition, RayTriangleIntersection intersection, float brightness, float minBrightness,Colour intensityAdjustedColour);



      std::vector<RayTriangleIntersection> sortPointsByT(std::vector<RayTriangleIntersection>  unsortedIntersections);
      glm::vec3 transposePlaneCoordsToRay(glm::vec3 planePoint, float scaleFactor );
      //diffuse lighting + support functions
      float diffuseLighting(glm::vec3 lightPosition, glm::vec3 intersection, glm::vec3 normal);
      float getPointBrightness(glm::vec3 lightPosition, glm::vec3 intersectionPoint);
      float getAngleOfIncidence(glm::vec3 lightPosition, glm::vec3 intersectionPoint, glm::vec3 normal);
      // specular lighting
      double specularLighting(glm::vec3 lightToVector, glm::vec3 intersectionPoint, glm::vec3 viewVector, glm::vec3 normal);

      float phongShading(glm::vec3 lightPosition, RayTriangleIntersection intersection, glm::vec3 rayDirection);
      float gourardShading(glm::vec3 lightPosition, RayTriangleIntersection intersection);
      bool isInShadow(glm::vec3 lightPosition, RayTriangleIntersection intersection);
      void initialiseLightArray(glm::vec3 lightPosition, int numberOfLights);
      Colour castSoftShadows(RayTriangleIntersection intersection, float minBrightness, float brightness);


      uint32_t textureTriangle(RayTriangleIntersection intersection);
      RayTriangleIntersection  reflection(RayTriangleIntersection intersection, glm::vec3 rayDirection);
      uint32_t environmentMap(glm::vec3 rayOrigin, glm::vec3 rayDirection, RayTriangleIntersection intersection);




    // constructor of raytraced renderer
      RayTracedRenderer(glm::vec3 &cameraPosition_, glm::vec3 &lightPosition_, glm::mat3 &cameraOrientation_, float &focalLength_,
                       const std::map<std::string, Colour> &colourPalette_, const std::vector<ModelTriangle> &triangles_, const std::vector<Model> models_, const TextureMap &textureMap_, const TextureMap &envMap_ ) :
                       cameraPosition(cameraPosition_), lightPosition(lightPosition_), cameraOrientation(cameraOrientation_),
                       focalLength(focalLength_), colourPalette(colourPalette_),triangles(triangles_), models(models_), textureMap(textureMap_), envMap(envMap_) ,orbit(false), lookAt(false)  {}

};


