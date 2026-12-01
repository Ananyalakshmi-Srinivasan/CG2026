#include "utilityFunctions.h"
#include <Colour.h>
#include <ModelTriangle.h>
#include <Utils.h>
#include <DrawingWindow.h>
#include <map>
#include <vector>
#include <glm/glm.hpp>


#include "Model.h"


Model::Model(std::string modelName,std::vector<ModelTriangle>  triangles, int modelStartPointer,int countTriangles) :
        modelName(modelName), triangles(triangles), modelStartPointer(modelStartPointer), countTriangles(countTriangles) {}

void Model::applyOffset(std::vector<ModelTriangle> &triangles, glm::vec3 offset) {
    for (int tri = modelStartPointer; tri <= modelStartPointer + countTriangles-1; tri++) {
        for (auto&& vertex : triangles[tri].vertices) {
            vertex += offset;
        }
    }
}

// decides whether a model uses gourard and phong shading
void Model::setGourardShade(std::vector<ModelTriangle> &triangles, bool gourardShade) {
    for (int tri = modelStartPointer; tri <= modelStartPointer + countTriangles-1; tri++) {
        triangles[tri].gourardShadeTriangle = gourardShade;
    }
}

// decides whether a model uses gourard and phong shading
void Model::setPhongShade(std::vector<ModelTriangle> &triangles, bool phongShade) {
    for (int tri = modelStartPointer; tri <= modelStartPointer + countTriangles-1; tri++) {
        triangles[tri].phongShadeTriangle = phongShade;
    }
}

void Model::setApplyReflection(std::vector<ModelTriangle> &triangles, bool applyReflection) {
    for (int tri = modelStartPointer; tri <= modelStartPointer + countTriangles-1; tri++) {
        triangles[tri].applyReflection = applyReflection;
    }
}

void Model::setApplyTexture(std::vector<ModelTriangle> &triangles, bool applyTexture) {
    for (int tri = modelStartPointer; tri <= modelStartPointer + countTriangles-1; tri++) {
        triangles[tri].applyTexture = applyTexture;
    }
}