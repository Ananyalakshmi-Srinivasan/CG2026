#include "RayTracedRenderer.h"
#include "utilityFunctions.h"
#include <Colour.h>

#include "../libs/sdw/DrawingWindow.h"
#include "../libs/sdw/ModelTriangle.h"
#include "../libs/sdw/RayTriangleIntersection.h"
#include "TextureMap.h"

#include <complex>
#include <map>
#include <vector>
#include <glm/glm.hpp>



class DrawingWindow;

//load sphere triangles in seperate function, offset it and append to triangles function.
// vec3 offset(-0.3f, 0.5f, -0.2f);   // adjust by eye

void RayTracedRenderer::draw(DrawingWindow &window) {
	window.clearPixels(); //--> this empties the screen.
	glm::mat3 rotationMatrix = utilityFunctions::panMatrix(0.025);

	if (orbit == true) {
		glm::vec3 centreOfScene(0.0,0.0,0.0);
		cameraPosition = utilityFunctions::orbit(cameraPosition, centreOfScene,rotationMatrix);
		if (lookAt == true) {
			cameraOrientation = utilityFunctions::lookAt(cameraPosition, centreOfScene, cameraOrientation);
		}
	}

	for (int x = 0; x < window.width; x++) {
		for (int y = 0; y < window.height; y++) {
			initialiseLightArray(lightPosition,7); // lowest number that gives smooth gradient is 7.
			glm::vec3 rayDirection = transposePlaneCoordsToRay(glm::vec3(x, y, focalLength), 160.0);

			// intersection point --> 3d point in world where intersection took place. check if this intersects with light
			RayTriangleIntersection intersection = getClosestIntersection(rayDirection, cameraPosition, triangles);
			Colour intersectionColour;


				if (intersection.distanceFromCamera != -1.0) {
					RayTriangleIntersection originalIntersection = intersection; // copy to use if box is reflected

					if ((intersection.intersectedTriangle.applyReflection == true) &&(enableReflection == true)) {
						intersection = reflection(intersection, rayDirection);
					}
					float minBrightness = 0.2;
					float diffuse = diffuseLighting(lightPosition, intersection.intersectionPoint, intersection.intersectedTriangle.normal);
					double specular = specularLighting(lightPosition, intersection.intersectionPoint, rayDirection, intersection.intersectedTriangle.normal);
					float brightness = diffuse + specular;
					brightness = glm::clamp(brightness,minBrightness,1.0f);



					bool inShadow = isInShadow(lightPosition, originalIntersection);

					if (gourardShade && intersection.intersectedTriangle.gourardShadeTriangle == true) { // shading should only apply to sphere. if intersected triangle . shaded = true apply this.
						float brightnessFloat= gourardShading(lightPosition, intersection);
						brightness = fmax(brightnessFloat,minBrightness);
					}

					if (phongShade && intersection.intersectedTriangle.phongShadeTriangle == true) {
						float brightnessFloat = phongShading(lightPosition, intersection,rayDirection);
						brightness = fmax(brightnessFloat,specular);
						brightness = fmax(brightnessFloat,minBrightness);
					}
					if (intersection.intersectedTriangle.applyTexture == true) {
						uint32_t textureColour = textureTriangle(intersection);
						intersection.intersectedTriangle.colour = utilityFunctions::convertUint32ToColour(textureColour);
					}
					if (!(useSoftShadows)&&(inShadow)) {
						intersectionColour = Colour(intersection.intersectedTriangle.colour.red*minBrightness,
						intersection.intersectedTriangle.colour.green*minBrightness, intersection.intersectedTriangle.colour.blue*minBrightness);
						if (intersection.intersectedTriangle.envApplied == true) {
							intersectionColour = Colour(intersection.intersectedTriangle.colour.red,
								intersection.intersectedTriangle.colour.green, intersection.intersectedTriangle.colour.blue);
						}
					}
					else if (useSoftShadows) {
						intersectionColour = castSoftShadows(intersection,minBrightness,brightness);
						if (intersection.intersectedTriangle.envApplied == true) {
							intersectionColour = Colour(intersection.intersectedTriangle.colour.red,
								intersection.intersectedTriangle.colour.green, intersection.intersectedTriangle.colour.blue);
						}
					}

					else if (intersection.intersectedTriangle.envApplied == true) { //
						intersectionColour = Colour(intersection.intersectedTriangle.colour.red,
							intersection.intersectedTriangle.colour.green, intersection.intersectedTriangle.colour.blue);
					}
					else intersectionColour = Colour(intersection.intersectedTriangle.colour.red*brightness,
							intersection.intersectedTriangle.colour.green*brightness, intersection.intersectedTriangle.colour.blue*brightness);

					uint32_t intersectColour = utilityFunctions::convertColourToUint32(intersectionColour);
					window.setPixelColour(x, y, intersectColour);
				} else if (enableEnvMap) {
					uint32_t env = environmentMap(cameraPosition, rayDirection, intersection);
					window.setPixelColour(x, y, env);
				}
			}
		}
	}

uint32_t RayTracedRenderer::environmentMap(glm::vec3 rayOrigin, glm::vec3 rayDirection, RayTriangleIntersection intersection) {
	// called if intersection --> doesn't intersect with model triangle.
	float radius = 1000.0;
	// ray origin is the centre of sphere.
	// t= 1000 -> if ray doesn't hit model its going to hit sphere.
	glm::vec3 L = glm::vec3(0,0,0) - rayOrigin;
	glm::vec3 P;
	float a = glm::dot(rayDirection,rayDirection);
	float b =2* glm::dot(L, rayDirection);
	float c  = glm::dot(L,L) - radius*radius;

	float delta = b*b - 4*a*c;
	float t;

	if (delta < 0.0) {
		std::cout << "no intersection" << std::endl;
		return -1;
	}
	if (delta == 0.0) {
		t = -b + sqrt(delta)/ (2*a);
		P = rayOrigin + t * rayDirection;
	}
	if (delta > 0.0) {
		t = -b + sqrt(delta)/ (2*a);
		if (t <0) t = -b - sqrt(delta)/ (2*a);
		P = rayOrigin + t * rayDirection;
	}
	glm::vec3 intersectNormal = -(P)/radius;

	// texture coordinate --> spherical coords of P.
	float phi = atan2(intersectNormal.z, intersectNormal.x); // range -pi to pi
	float theta = acos(intersectNormal.y); // range 0 to pi
	float u =0.5f +(phi / (2*PI)); // adding the 0.5 offset is necessary to bring the coords between 0 and 1. division by 2pi takes values from - 0.5  to 0.5 range
	float v = (theta / PI ); // cos is already between 0 and pi
	// to make image not upside down
	int x = (1-u)*envMap.width;
	int y = (1-v)*envMap.height;

	return envMap.pixels[envMap.width*int(y) + int(x)];
}

uint32_t RayTracedRenderer::textureTriangle(RayTriangleIntersection intersection) {

	glm::vec2 texDimensions = glm::vec2(textureMap.width, textureMap.height);
	glm::vec2 t0 = glm::vec2 (intersection.intersectedTriangle.texturePoints[0].x, intersection.intersectedTriangle.texturePoints[0].y)*texDimensions;
	glm::vec2 t1 = glm::vec2 (intersection.intersectedTriangle.texturePoints[1].x, intersection.intersectedTriangle.texturePoints[1].y)*texDimensions;
	glm::vec2 t2 = glm::vec2 (intersection.intersectedTriangle.texturePoints[2].x, intersection.intersectedTriangle.texturePoints[2].y)*texDimensions;

	glm::vec2 point = glm::vec2(intersection.w*t0.x, intersection.w*t0.y) + glm::vec2(intersection.u*t1.x, intersection.u*t1.y) +glm::vec2(intersection.v*t2.x, intersection.v*t2.y);
	TexturePoint midPoint = TexturePoint(int(point.x), int(point.y));

	if (midPoint.x >= 0 && midPoint.y >= 0 && midPoint.x < textureMap.width && midPoint.y < textureMap.height ) {
		return textureMap.pixels[textureMap.width*midPoint.y + midPoint.x];
	}
	return 0;
}

RayTriangleIntersection RayTracedRenderer::reflection(RayTriangleIntersection intersection ,glm::vec3 rayDirection) {

	glm::vec3 normal = intersection.intersectedTriangle.normal;

	if (phongShade && intersection.intersectedTriangle.phongShadeTriangle == true) {

		glm::vec3 barycentricNormal = (intersection.intersectedTriangle.vertexNormals[0]*intersection.w + intersection.intersectedTriangle.vertexNormals[1]*intersection.u +
		intersection.intersectedTriangle.vertexNormals[2]*intersection.v);

		barycentricNormal = glm::normalize(barycentricNormal);
		normal = barycentricNormal;
	}glm::vec3 reflectedRay = glm::reflect(rayDirection, normal); // reflected ray...reflect this vector to get direction
	//ray origin

	glm::vec3 rayOrigin = intersection.intersectionPoint + intersection.intersectedTriangle.normal * glm::vec3(0.02,0.02,0.02); // offset so vector starts on surface
	RayTriangleIntersection reflectionIntersect  = getClosestIntersection(reflectedRay, rayOrigin, triangles);
	Colour colour;
	if ((reflectionIntersect.distanceFromCamera != -1.0)) {
		return reflectionIntersect;
	}
	if (enableEnvMap) {
		uint32_t envColour = environmentMap(-rayOrigin, reflectedRay, intersection);
		intersection.intersectedTriangle.colour = utilityFunctions::convertUint32ToColour(envColour);
		intersection.intersectedTriangle.envApplied = true;
	} else {
		intersection.intersectedTriangle.envApplied = false;
		intersection.intersectedTriangle.colour = Colour(0.0,0.0,0.0);
	}
	// get closest intersection with this reflection vector.
	// set colour to the colour of this intersection point.
	return intersection;
}

float RayTracedRenderer::phongShading(glm::vec3 lightPosition, RayTriangleIntersection intersection, glm::vec3 rayDirection) {

   glm::vec3 barycentricNormal = (intersection.intersectedTriangle.vertexNormals[0]*intersection.w + intersection.intersectedTriangle.vertexNormals[1]*intersection.u +
   intersection.intersectedTriangle.vertexNormals[2]*intersection.v);
	float minBrightness = 0.2;

	barycentricNormal = glm::normalize(barycentricNormal);

    float brightness = diffuseLighting(lightPosition, intersection.intersectionPoint, barycentricNormal);
	double specular = specularLighting(lightPosition, intersection.intersectionPoint, rayDirection, barycentricNormal);
	brightness = brightness + specular;
	brightness = glm::clamp(brightness, minBrightness, 1.0f);

	// float angle = getAngleOfIncidence(lightPosition,intersection.intersectionPoint,barycentricNormal);
	// brightness *= angle;

	return brightness;
}

float RayTracedRenderer::gourardShading(glm::vec3 lightPosition, RayTriangleIntersection intersection) {

	std::vector<float> vertexIllumination;
	for (int i = 0; i < intersection.intersectedTriangle.vertexNormals.size(); i++ ) {
		// float brightness = getPointBrightness(lightPosition, intersection.intersectedTriangle.vertices[i]);
		// float angle = getAngleOfIncidence(lightPosition, intersection.intersectedTriangle.vertices[i], intersection.intersectedTriangle.vertexNormals[i]);
		float brightness = diffuseLighting(lightPosition, intersection.intersectedTriangle.vertices[i],intersection.intersectedTriangle.vertexNormals[i]);
		// brightness *= fmax(angle,0.f);
		//std::cout << angle << std::endl;

		// brightness *= angle;
		vertexIllumination.push_back(brightness);
	}
	float barycentricIllumination = (vertexIllumination[0]*intersection.w +vertexIllumination[1]*intersection.u +vertexIllumination[2]*intersection.v);

	return barycentricIllumination;
}

float RayTracedRenderer::getPointBrightness(glm::vec3 lightPosition, glm::vec3 intersectionPoint) {
	float distanceFromLight = glm::length(lightPosition-intersectionPoint); // this is r.
	float maxIntensity = 32.0; //varies the strength of the light... can change how much of the room you can see with this.
    float brightness = 1*maxIntensity/(4*PI*distanceFromLight*distanceFromLight); // 1/4pi because max intensity/brightness is 1.
	if (brightness > 1.0) { return 1.0; }
		// for brightness values which are very big --> happens when distance is small.
		// 1.0 is the maximum we use for brightness it means we want 100% of our colour!
		// clamping necessary for points close to the ceiling to prevent ripple effect(i.e. ceilings parts near point light)
	return brightness;
}

float RayTracedRenderer::getAngleOfIncidence(glm::vec3 lightPosition, glm::vec3 intersectionPoint, glm::vec3 normal) {
    glm::vec3 vectorToLight = glm::normalize(lightPosition-intersectionPoint);
	float angle = glm::dot(vectorToLight, normal); // negating dot product because for some reason correct window order and light pos doesn't give corect
	angle = fmax(angle,0.0f);
	// angle is 1.0 if normal and vector to light are parallel
	// 0.0 if normal and vector to light are perpendicular.
	// something in between if the angle is in between.
	// less than zero if normal points away.
	return angle;
}

float RayTracedRenderer::diffuseLighting(glm::vec3 lightPosition, glm::vec3 intersection, glm::vec3 normal) {
	float brightness = getPointBrightness(lightPosition, intersection);
	float angle = getAngleOfIncidence(lightPosition, intersection, normal);
	brightness *= angle;
	return brightness;
}
// specular lighting --> wants this to appear at points where the light would be reflected.
// to combine dot with diffuse
double RayTracedRenderer::specularLighting(glm::vec3 lightPosition, glm::vec3 intersectionPoint ,glm::vec3 viewVector, glm::vec3 normal) {
	glm::vec3 vectorFromLight = glm::normalize(lightPosition-intersectionPoint);
	if (glm::dot(normal, vectorFromLight) <= 0.0f) return 0.2;
	glm::vec3 reflectedRay = glm::reflect(vectorFromLight, normal);
    // float dot = glm::dot(vectorFromLight, intersection.intersectedTriangle.normal)*2;

	// glm::vec3 reflectedRay = vectorFromLight - glm::vec3(dot,dot,dot)*intersection.intersectedTriangle.normal;
	double dotViewandReflection = glm::dot(viewVector, reflectedRay);

	dotViewandReflection = fmax(dotViewandReflection,0.0f);

	dotViewandReflection = pow(dotViewandReflection,256);

	return dotViewandReflection;
}

// cornell box obj.
glm::vec3 RayTracedRenderer::transposePlaneCoordsToRay(glm::vec3 planePoint, float scaleFactor) {
	float x=planePoint.x -WIDTH/2;
	float y= HEIGHT/2-planePoint.y; //otherwise box is upside down.
	glm::vec3 rayDirection = glm::vec3(x, y, planePoint.z*scaleFactor); // inverting  z coordinate to work with forward orientation.
	glm::vec3 rayNormalised = glm::normalize(rayDirection);

	return cameraOrientation*rayNormalised;
}

std::vector<RayTriangleIntersection> RayTracedRenderer::sortPointsByT(std::vector<RayTriangleIntersection>  unsortedIntersections) {

	int n = unsortedIntersections.size();

	// Outer loop that corresponds to the number of elements to be sorted
	for (int i = 0; i < n - 1; i++) {
		// Last i elements are already in place
		for (int j = 0; j < n - i - 1; j++) {

			// Comparing adjacent elements
			if (unsortedIntersections[j].distanceFromCamera > unsortedIntersections[j + 1].distanceFromCamera)

				// Swapping if in the wrong order
				std::swap(unsortedIntersections[j], unsortedIntersections[j + 1]);
		}
	}
	return unsortedIntersections;
}

bool RayTracedRenderer::isInShadow(glm::vec3 lightPosition, RayTriangleIntersection intersection) {

	glm::vec3 lightRayDirection = (intersection.intersectionPoint-lightPosition);
	glm::vec3 lightRayNormalised = glm::normalize(lightRayDirection);
	RayTriangleIntersection lightIntersection = getClosestIntersection(lightRayNormalised, lightPosition, triangles);

	if (lightIntersection.distanceFromCamera != -1.0) {
		if ((lightIntersection.distanceFromCamera < glm::length(lightRayDirection))) {
			if (intersection.triangleIndex != lightIntersection.triangleIndex) return true;
		}
	}
	return false;
}

// code left in for posterity ( so that i can see my mistakes )
// Colour RayTracedRenderer::castHardShadows(glm::vec3 lightPosition, RayTriangleIntersection intersection, float brightness, float minBrightness,Colour intensityAdjustedColour) {
// 	// hard shadows //
// 	glm::vec3 lightRayDirection = (intersection.intersectionPoint-lightPosition);
// 	glm::vec3 lightRayNormalised = glm::normalize(lightRayDirection);
// 	RayTriangleIntersection lightIntersection = getClosestIntersection(lightRayNormalised, lightPosition, triangles);
//
// 	if (lightIntersection.distanceFromCamera != -1.0) {
// 		if ((lightIntersection.distanceFromCamera < glm::length(lightRayDirection))) {
// 			if (intersection.triangleIndex != lightIntersection.triangleIndex) {
// 				// this removes shadow acne around light box // --> ask if there's any other way...this is way too pedantic.
// 				uint32_t cyan = utilityFunctions::convertColourToUint32(colourPalette.find("Cyan")->second);
// 				if (utilityFunctions::convertColourToUint32(intersection.intersectedTriangle.colour) != cyan) brightness = minBrightness;
// 				      // if its in shadow force brightness to min.
// 			}
// 		}
// 		intensityAdjustedColour.red = intersection.intersectedTriangle.colour.red*brightness;
// 		intensityAdjustedColour.green = intersection.intersectedTriangle.colour.green*brightness;
// 		intensityAdjustedColour.blue = intersection.intersectedTriangle.colour.blue*brightness;
// 	}
// 	if (intersection.intersectedTriangle.applyReflection) return Colour(0,0,0); // this only works if no env map --> crude fix.
// 	// this is because this provides colour for whole shape...by checking if each point is in shadow or not.
// 	return intensityAdjustedColour; // colour by pixel colour if light can see.
// }

Colour RayTracedRenderer::castSoftShadows(RayTriangleIntersection intersection, float minBrightness, float brightness) {
	int unlitCount = 0;
	int numberOfLights = lightArray.size();
	for (auto&&light : lightArray) {
		bool inShadow = isInShadow(light, intersection);
		if (inShadow) unlitCount++;
	}
	float range = brightness - minBrightness;
	float proportion = (float(unlitCount)/float(numberOfLights));
	float finBrightness = brightness - proportion *range;

	return Colour(intersection.intersectedTriangle.colour.red*finBrightness,
							intersection.intersectedTriangle.colour.green*finBrightness, intersection.intersectedTriangle.colour.blue*finBrightness);

}

 //code to add soft shadows
 void RayTracedRenderer::initialiseLightArray(glm::vec3 lightPosition, int numberOfLights) {

	// range of light offset: 0.2 to -0.2 on x axis and z axis --> move object not light
	glm::vec3 lightTopLeft = lightPosition - glm::vec3(0.2, 0.0, 0.2);
	float lightWidth = 0.4;

	if (numberOfLights % 2 == 0) numberOfLights = numberOfLights + 1;
	lightArray.resize(numberOfLights*numberOfLights);

	// 0 from top left t
	std::vector<float> offsets = utilityFunctions::interpolateSingleFloats(0.0,lightWidth, numberOfLights);

	for (int index = 0; index < (numberOfLights*numberOfLights); index++) {
		int y = index / numberOfLights;
		int x = index % numberOfLights;
		int light = y * numberOfLights + x;
		glm::vec3 intLightPos = lightTopLeft + glm::vec3(offsets[x], 0.0, offsets[y]);
		lightArray[light] = intLightPos;
	}
}



// what happens if no intersection?? --> that's why validation.
RayTriangleIntersection RayTracedRenderer::getClosestIntersection(glm::vec3 rayDirection, glm::vec3 rayOrigin, std::vector<ModelTriangle> triangles) { //ray Origin is camera or light
	std::vector<RayTriangleIntersection> intersections;
	RayTriangleIntersection closestIntersection = RayTriangleIntersection(rayOrigin, -1.0, triangles[0],-1, 0, 0, 1);

	size_t triangleInd = 0;
	for (auto&&triangle : triangles) {

		glm::vec3 e0 = triangle.vertices[1] - triangle.vertices[0];
		glm::vec3 e1 = triangle.vertices[2] - triangle.vertices[0];
		glm::vec3 SPVector = (rayOrigin - triangle.vertices[0]);
		glm::mat3 DEMatrix(-rayDirection, e0, e1);
		glm::vec3 possibleSolution = glm::inverse(DEMatrix) * SPVector;

		// and screen is in direction opposite us :)
		// t, u, v vector
		float t = possibleSolution.x;
		float u = possibleSolution.y;
		float v = possibleSolution.z;
		float w = 1 - (u+v);

		// std::cout << t << ", " << u << ", " << v << std::endl;

		// adds intersection to intersection list if u and v are within the triangle
		// and if t is positive --> if t < 0 then the triangle renders behind camera so don't need the intersection.
		if (((u >= 0.0)&& (u <= 1.0)) ) {
			if ((v >= 0.0)&& (v <= 1.0)) {
				if (((u+v) <= 1.0) && (t >= 0.0)){
					glm::vec3 positionVector = (rayOrigin + (t*rayDirection));

					RayTriangleIntersection intersection = RayTriangleIntersection(positionVector, possibleSolution.x, triangle, triangleInd, u, v, w);

					// collect all intersections and get one with smallest absolute dist.
					intersections.push_back(intersection);
				}
			}
		}
		triangleInd++;
	}

	if (intersections.empty()) return closestIntersection;
	// do after u check for all possible intersects.

    intersections = sortPointsByT(intersections);
	closestIntersection = intersections[0];

	return closestIntersection;
}

