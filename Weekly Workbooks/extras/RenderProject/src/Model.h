#pragma once


#include <Colour.h>
#include <map>
#include <vector>
#include <ModelTriangle.h>

#include <glm/glm.hpp>
#include <glm/gtx/io.hpp>
#include "DrawingWindow.h"

class Model {
   public:
      std::string modelName; // names the object we're storing
      std::vector<ModelTriangle>& triangles; // stores the triangles for it
      std::vector<Colour> colours;
      int modelStartPointer; // stores the index at which this model starts
      int modelEndPointer; // stores the index at which this model starts

      int countTriangles; //total triangles in the model.
      bool reflectModel; // turns reflection on for just this model
      bool textureModel; // turns texture on for just this model.

      bool toggleSoftShadows; // toggles soft shadows on and off for model
      bool toggleHardShadows; // toggles hard shadows on.

      void applyOffset(std::vector<ModelTriangle> &triangles ,glm::vec3 offset);
      void setGourardShade(std::vector<ModelTriangle> &triangles, bool gourardShade);
      void setPhongShade(std::vector<ModelTriangle> &triangles, bool phongShade);
      void setApplyReflection(std::vector<ModelTriangle> &triangles, bool applyReflection);
      void setApplyTexture(std::vector<ModelTriangle> &triangles, bool applyTexture);

      Model(std::string modelName, std::vector<ModelTriangle>& triangles);
};