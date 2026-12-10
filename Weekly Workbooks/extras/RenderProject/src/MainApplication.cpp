#include "Renderer.h"
#include "RasterisedRenderer.h"
#include "utilityFunctions.h"
#include "RayTracedRenderer.h"
#include <Colour.h>
#include "Model.h"
#include <map>
#include <iostream>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtx/io.hpp> // allows you to output vec3 in standard output.
#include <filesystem>

#include "TextureMap.h"
#include "../libs/sdw/CanvasTriangle.h"

struct Colour;
// Define globals for WIDTH and HEIGHT of the window (can be accessed from any renderer)
extern const int WIDTH = 320;
extern const int HEIGHT = 240;

extern const float PI = 3.141592653589793;

DrawingWindow window = DrawingWindow(WIDTH, HEIGHT);
// RedNoiseRenderer redNoise = RedNoiseRenderer();
// ColourSpectrumRenderer colourSpectrumRenderer = ColourSpectrumRenderer();

bool savingFrames = false;
int frameCounter = 0;

// // Core 3D rendering data structures (for when we eventually get around to working in 3D ;o)
std::vector<ModelTriangle> triangles; // week 4
std::vector<Model> models;

std::map<std::string, Colour> colourPalette;
glm::vec3 cameraPosition(0.0, 0.0, 4.0); // camera centered in the x and  y dimension but stepped a 'back a bit' in the z


glm::vec3 up(0.0f, 1.0f, 0.0f);
glm::vec3 right(1.0f, 0.0f, 0.0f);
glm::vec3 forward(0.0f, 0.0f, -1.0f);
glm::mat3 cameraOrientation(right, up, forward);
glm::mat3 cameraFacingBackward(glm::vec3(1.0f, 0.0f, 0.0f),glm::vec3(0.0f, 1.0f, 0.0f),glm::vec3(0.0f, 0.0f, 1.0f));
glm::mat3 cameraFacesForward(glm::vec3(1.0f, 0.0f, 0.0f),glm::vec3(0.0f, 1.0f, 0.0f),glm::vec3(0.0f, 0.0f, -1.0f));

TextureMap textureMap;
TextureMap envMap;

glm::vec3 lightPosition(0.0,0.8,0.0);
float focalLength = 2.0; // setting the focal length at 2.0 positions the image plane halfway between the camera and the centre of the model.
std::vector <float> zDepthBuffer(WIDTH*HEIGHT, 0.0);
int triangleInd = 0;

//Renderers
RasterisedRenderer rasterisedRenderer = RasterisedRenderer(cameraPosition, lightPosition, cameraOrientation, focalLength, colourPalette, triangles, zDepthBuffer,models);
RayTracedRenderer rayTracedRenderer = RayTracedRenderer(cameraPosition, lightPosition, cameraOrientation, focalLength, colourPalette, triangles, models,textureMap,envMap);
Renderer* currentRenderer = &rayTracedRenderer; // pointer to current renderer


void handleEvent(SDL_Event event, DrawingWindow &window) {
	if (event.type == SDL_KEYDOWN) {
		if (event.key.keysym.sym == SDLK_LEFT) {
			glm::vec3 translationVector(-0.1, 0.0, 0.0);
			cameraPosition = utilityFunctions::translateCameraPosition(cameraPosition, translationVector);
		}
		else if (event.key.keysym.sym == SDLK_RIGHT) {
			glm::vec3 translationVector(0.1, 0.0, 0.0);
			cameraPosition = utilityFunctions::translateCameraPosition(cameraPosition, translationVector);
		}
		else if (event.key.keysym.sym == SDLK_UP) {
			glm::vec3 translationVector(0.0, 0.1, 0.0);
			cameraPosition = utilityFunctions::translateCameraPosition(cameraPosition, translationVector);
		}
		else if (event.key.keysym.sym == SDLK_DOWN) {
			glm::vec3 translationVector(0.0, -0.1, 0.0);
		    cameraPosition = utilityFunctions::translateCameraPosition(cameraPosition, translationVector);
		} else if (event.key.keysym.sym == SDLK_MINUS) {
			glm::vec3 translationVector(0.0, 0.0, -0.1);
			cameraPosition = utilityFunctions::translateCameraPosition(cameraPosition, translationVector);
		}
		else if (event.key.keysym.sym == SDLK_EQUALS) {
			glm::vec3 translationVector(0.0, 0.0, 0.1);
			cameraPosition = utilityFunctions::translateCameraPosition(cameraPosition, translationVector);
		}
		else if (event.key.keysym.sym == SDLK_COMMA) {
			glm::mat3 rotate = utilityFunctions::rollMatrix(-0.02);
			cameraOrientation = utilityFunctions::rotateOrientation(rotate, cameraOrientation);
		}
		else if (event.key.keysym.sym == SDLK_PERIOD) {
			glm::mat3 rotate = utilityFunctions::rollMatrix(0.02);
			cameraOrientation = utilityFunctions::rotateOrientation(rotate, cameraOrientation);
		}
		else if (event.key.keysym.sym == SDLK_o) {
			rasterisedRenderer.orbit = !rasterisedRenderer.orbit;
			rayTracedRenderer.orbit = !rayTracedRenderer.orbit;
		}
		else if (event.key.keysym.sym == SDLK_4) {
			rayTracedRenderer.gourardShade = !rayTracedRenderer.gourardShade;
		}
		else if (event.key.keysym.sym == SDLK_5) {
			rayTracedRenderer.phongShade = !rayTracedRenderer.phongShade;
		}
		else if (event.key.keysym.sym == SDLK_l) {
			rayTracedRenderer.lookAt = !rayTracedRenderer.lookAt;
		}
		else if (event.key.keysym.sym == SDLK_r) {
			rayTracedRenderer.enableReflection = !rayTracedRenderer.enableReflection;
		}
		} else if (event.key.keysym.sym == SDLK_e) {
			rayTracedRenderer.enableEnvMap = !rayTracedRenderer.enableEnvMap;
		}
		else if (event.key.keysym.sym == SDLK_h) {
            rayTracedRenderer.useSoftShadows = !rayTracedRenderer.useSoftShadows;
		}
		else if (event.key.keysym.sym == SDLK_w) {
			glm::mat3 rotate = utilityFunctions::tiltMatrix(-0.02);
			cameraOrientation = utilityFunctions::rotateOrientation(rotate, cameraOrientation);
		}
	  else if (event.key.keysym.sym == SDLK_a) {
	  	glm::mat3 rotate = utilityFunctions::panMatrix(0.02);
	  	cameraOrientation = utilityFunctions::rotateOrientation(rotate, cameraOrientation);
		}
	     else if (event.key.keysym.sym == SDLK_s) { // change this for orientation changes
			glm::mat3 rotate = utilityFunctions::tiltMatrix(0.02);
			cameraOrientation = utilityFunctions::rotateOrientation(rotate, cameraOrientation);
	     }
		else if (event.key.keysym.sym == SDLK_d) {
			glm::mat3 rotate = utilityFunctions::panMatrix(-0.02);
			cameraOrientation = utilityFunctions::rotateOrientation(rotate, cameraOrientation);
		}
		else if (event.key.keysym.sym == SDLK_1) {
			rayTracedRenderer.enableEnvMap = false;
			rayTracedRenderer.enableReflection = false;

			currentRenderer = &rasterisedRenderer; // switches renderer to rasterised.
			rasterisedRenderer.setDrawWireframe(true); // sets draw wureframe boolean to true.
		}
		else if (event.key.keysym.sym == SDLK_2) {
			rayTracedRenderer.enableEnvMap = false;
			rayTracedRenderer.enableReflection = false;

			currentRenderer = &rasterisedRenderer;
			rasterisedRenderer.setDrawWireframe(false);
		}
		else if (event.key.keysym.sym == SDLK_3) {
			currentRenderer = &rayTracedRenderer;
		}
		else if (event.key.keysym.sym == SDLK_RETURN) window.toggleFullscreen();

		else if (event.key.keysym.sym == SDLK_TAB) {
			savingFrames = !savingFrames;
			std::cout << savingFrames << std::endl;
		}
		else if (event.key.keysym.sym == SDLK_RETURN) window.toggleFullscreen();
	}


int main(int argc, char *argv[]) {
	SDL_Event event;
	// if i run with make file (i.e. terminal) relative path for these  won't lead to a render?
	std::string matFile = "../src/models/cornellBox/textured-cornell-box.mtl";
	std::string objFile = "../src/models/cornellBox/textured-cornell-box.obj";
	std::string tallFile = "../src/models/cornellBox/tall-box.obj";
	std::string shortFile = "../src/models/cornellBox/short-box.obj";
	std::string sphereObj = "../src/models/sphere/sphere.obj";
	std::string sphereMat = "../src/models/sphere/sphere.mtl";
	std::string bunnyObj = "../src/models/bunny/bunny.obj";
	std::string bunnyMat = "../src/models/bunny/bunny.mtl";

	float scaleFactor = 0.35;

	// utilityFunctions::loadModel(bunnyObj, bunnyMat, triangles, colourPalette, 0.3,1,models); // bunny can't orbit in rasteriser.
	utilityFunctions::loadModel(sphereObj, sphereMat, triangles, colourPalette, 0.25,1,models);
	utilityFunctions::loadModel(objFile, matFile, triangles, colourPalette, scaleFactor,2,models);
	utilityFunctions::loadModel(tallFile, matFile, triangles, colourPalette, scaleFactor,3,models);
	utilityFunctions::loadModel(shortFile, matFile, triangles, colourPalette, scaleFactor,4,models);

	// models[0].applyOffset(glm::vec3(0.0f,-0.1f,0.1f));
	models[0].applyOffset(glm::vec3(0.4f, -0.5f, 0.2f));
	models[3].applyOffset(glm::vec3(0.1f, 0.0f, 0.0f));

	models[0].setGourardShade(true);//  gourard looks strange on bunny at some points --> maybe expected but phong looks better.
	models[0].setPhongShade(true);
	// models[1].setGourardShade(true);
	// models[1].setPhongShade(true);
	models[0].setApplyReflection(true);

	std::string texture = "../src/models/cornellBox/texture.ppm";
	std::string environment = "../src/envs/tree.ppm";
	textureMap = TextureMap(texture);
	envMap = TextureMap(environment);

	int savedFrameCounter = 0;

	// const int FPS = 60;
	const int fps = 30;

	// all of these are set up for fast rendering --> I used different multipliers for video.
	// (each multiplier for raytracer was 4 times bigger and angles / translations used were 4 times smaller)
	const int buildFrames = 1+triangles.size();
	const int fillFrames  = buildFrames + fps * 2;  // holds filled frames
	const int orbitFrames = fillFrames+ fps * 21;
	//ray tracer frames
	const int ceaseOrbitFrame = orbitFrames + fps * 0.05; //holds ceased orbit
	const int flyThroughFrames =  ceaseOrbitFrame+fps*0.5;
	const int turnLeftFrames = flyThroughFrames + fps*0.5;
	const int turnRightFrames = turnLeftFrames+0.55*fps;
	const int stillGourard= turnRightFrames+(0.5*fps);
	const int phongShadeFrame = stillGourard+1*fps;
	const int reflectionFrame = phongShadeFrame+1*fps;
	const int turnToBackgroundFrame = reflectionFrame+1*fps;
	const int tiltUp = turnToBackgroundFrame+0.75*fps;
	const int tiltDown = tiltUp+0.75*fps;
	const int panBack = tiltDown+1.25*fps;
	const int moveBack = panBack+2+2.5*fps;

	while (true) { // forever loop
		// We MUST poll for events - otherwise the window will freeze !
		if (window.pollForInputEvents(event)) handleEvent(event, window);
		// savingFrames = true;
		// if (frameCounter <buildFrames)  {
		//
		// 	currentRenderer = &rasterisedRenderer;
		// 	rasterisedRenderer.setDrawWireframe(true);
		// 	rasterisedRenderer.incrementalDraw = true;
		// 	if (rasterisedRenderer.triangleInd < triangles.size()-1) {
		// 		rasterisedRenderer.incrementTriangleInd(1);
		// 	} else rasterisedRenderer.resetTriangleInd();
		// } else if (frameCounter <fillFrames) {
		// 	rasterisedRenderer.setDrawWireframe(false);
		//
		// } else if (frameCounter < orbitFrames) {
		// 	rasterisedRenderer.orbit = true;
		// } else if (frameCounter < ceaseOrbitFrame) {
		// 	rasterisedRenderer.orbit = false;
		// 	lightPosition = glm::vec3(-0.8,0.8,0.0);
		// 	currentRenderer = &rayTracedRenderer;
		//
		// }
		// else if (frameCounter < flyThroughFrames) {
		// 	lightPosition = glm::vec3(-0.8,0.8,0.0);
		// 	currentRenderer = &rayTracedRenderer;
		// 	if (cameraPosition.z >= 0.1) cameraPosition= utilityFunctions::translateCameraPosition(cameraPosition,glm::vec3(0.0,0.0,-0.1));
		// }
		// else if (frameCounter < turnLeftFrames ) {
		// 	// float angle = 0.05;
		// 	glm::mat3 panMatrix = utilityFunctions::panMatrix(0.1);
		// 	cameraOrientation = utilityFunctions::rotateOrientation(panMatrix, cameraOrientation);
		// }
		// else if (frameCounter < turnRightFrames) {
		// 	glm::vec3 changeVectorX(0.1f,0.0f,0.0f);
		// 	glm::vec3 changeVectorZ(0.0f,0.0f,0.1f);
		//
		// 	if (lightPosition.x >= 0.6) changeVectorX = glm::vec3(-0.1f, 0.0f, -0.0f);
		// 	if (lightPosition.z >= 0.8) changeVectorZ = glm::vec3(0.0f, 0.0f, -0.1f);
		// 	if (lightPosition.x <= -0.8) changeVectorX = glm::vec3(0.1f, 0.0f, 0.0f);
		// 	if (lightPosition.z <= -0.8) changeVectorZ = glm::vec3(0.0f, 0.0f, 0.1f);
		//
		// 	lightPosition += changeVectorX + changeVectorZ;
		// 	glm::mat3 panMatrix = utilityFunctions::panMatrix(-0.1);
		// 	rayTracedRenderer.gourardShade = true;
		// 	cameraOrientation = utilityFunctions::rotateOrientation(panMatrix, cameraOrientation);
		// }
		// else if (frameCounter < stillGourard ) {
		// 	rayTracedRenderer.gourardShade = true;
		// }
		// else if (frameCounter < phongShadeFrame) {
		// 	rayTracedRenderer.phongShade = true;
		// 	glm::mat3 rotationMatrix = utilityFunctions::panMatrix(-0.1);
		// 	cameraPosition = utilityFunctions::orbit(cameraPosition, glm::vec3(0.1,-0.0,0.2),rotationMatrix);
		// 	cameraOrientation = utilityFunctions::lookAt(cameraPosition, glm::vec3(0.1,-0.0,0.2),cameraOrientation);
		// }
		// else if (frameCounter < reflectionFrame) {
		// 	glm::mat3 rotationMatrix = utilityFunctions::panMatrix(0.1);
		// 	cameraPosition = utilityFunctions::orbit(cameraPosition, glm::vec3(0.1,-0.0,0.2),rotationMatrix);
		// 	cameraOrientation = utilityFunctions::lookAt(cameraPosition, glm::vec3(0.1,-0.0,0.2),cameraOrientation);
		// 	rayTracedRenderer.enableEnvMap = true;
		// 	rayTracedRenderer.enableReflection = true;
		// }
		// else if (frameCounter < turnToBackgroundFrame) {
		// 	glm::mat3 panMatrix = utilityFunctions::panMatrix(-0.1);
		// 	if (cameraOrientation != cameraFacingBackward) cameraOrientation = utilityFunctions::rotateOrientation(panMatrix, cameraOrientation);
		// }
		// else if (frameCounter < tiltUp) {
		// 	glm::mat3 tilt = utilityFunctions::tiltMatrix(-0.05);
		// 	cameraOrientation = utilityFunctions::rotateOrientation(tilt, cameraOrientation);
		// }
		// else if (frameCounter < tiltDown) {
		// 	glm::mat3 tilt = utilityFunctions::tiltMatrix(0.05);
		// 	cameraOrientation = utilityFunctions::rotateOrientation(tilt, cameraOrientation);
		// }
		// else if (frameCounter < panBack) {
		// 	glm::mat3 panMatrix = utilityFunctions::panMatrix(-0.1);
		// 	if (cameraOrientation != cameraFacesForward) cameraOrientation = utilityFunctions::rotateOrientation(panMatrix, cameraOrientation);
		// }
		// else if (frameCounter < moveBack) {
		// 	cameraOrientation = cameraFacesForward;
		//
		// 	if (cameraPosition.z < 4.0f) cameraPosition= utilityFunctions::translateCameraPosition(cameraPosition,glm::vec3(0.0,0.0,0.02));
		// 	lightPosition = glm::vec3(0.0f,0.8f,0.0f);
		//
		// }  else {
		// 	rayTracedRenderer.useSoftShadows = true;
		// }





		currentRenderer->draw(window);
		frameCounter++;

		/// polling for incoming mouse and keyboard events
		// In C++ we can't use "." notation for dynamic dispatch, so we have to use -> instead :o(
		// Need to ask the SDL window to render the frame, otherwise nothing actually gets shown on the screen !
		window.renderFrame(); // renders the memory buffers

		if(savingFrames) { /// check if file open fails at draw window. -- fresh build before saving frames.
			std::string paddedCounter = std::to_string(savedFrameCounter);
			while(paddedCounter.length() < 6) paddedCounter = "0" + paddedCounter;
			// Use whichever image file format works best on your platform (comment out the one you don't need)
			window.savePPM("../saved-frames", paddedCounter + ".ppm");
			// std::cout << std::__fs::filesystem::current_path() << std::endl;
			// window.saveBMP("../saved-frames", paddedCounter + ".bmp");
			savedFrameCounter++;
		}
	}
}

