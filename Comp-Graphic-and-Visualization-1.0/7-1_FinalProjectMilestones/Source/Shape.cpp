///////////////////////////////////////////////////////////////////////////////
// Shape.cpp
// =========
// Implementation of Shape class and derived primitives.
//
// AUTHOR: Donovan Taylor
// DATE: 1/25/26
///////////////////////////////////////////////////////////////////////////////

#include "Shape.h"
#include <iostream>

// Anonymous namespace for constants
namespace {
    const char* g_ModelName = "model";
    const char* g_ColorValueName = "objectColor";
    const char* g_TextureValueName = "objectTexture";
    const char* g_UseTextureName = "bUseTexture";
    const char* g_UVScaleName = "UVscale";
}

Shape::Shape() 
    : position(0.0f), rotation(0.0f), scale(1.0f), 
      bUseTexture(false), uvScale(1.0f, 1.0f), objectColor(1.0f), textureSlot(-1)
{
    // Default material
    material.diffuseColor = glm::vec3(1.0f);
    material.specularColor = glm::vec3(1.0f);
    material.shininess = 32.0f;
    material.tag = "default";
}

void Shape::SetTransform(glm::vec3 pos, glm::vec3 rot, glm::vec3 sc) {
    position = pos;
    rotation = rot;
    scale = sc;
}

void Shape::SetMaterial(ShapeMaterial mat) {
    material = mat;
}

void Shape::SetTexture(std::string tag, glm::vec2 uv) {
    textureTag = tag;
    bUseTexture = true;
    uvScale = uv;
}

void Shape::SetColor(glm::vec4 color) {
    objectColor = color;
}

void Shape::PrepareDraw(ShaderManager* pShaderManager) {
    if (!pShaderManager) return;

    // 1. Calculate and set Model Matrix
    glm::mat4 scaleMat = glm::scale(scale);
    glm::mat4 rotationX = glm::rotate(glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    glm::mat4 rotationY = glm::rotate(glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 rotationZ = glm::rotate(glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    glm::mat4 translation = glm::translate(position);
    glm::mat4 model = translation * rotationZ * rotationY * rotationX * scaleMat;

    pShaderManager->setMat4Value(g_ModelName, model);

    // 2. Set Material Properties
    pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
    pShaderManager->setVec3Value("material.specularColor", material.specularColor);
    pShaderManager->setFloatValue("material.shininess", material.shininess);

    // 3. Set Color/Texture
    if (bUseTexture && textureSlot != -1) {
        pShaderManager->setSampler2DValue(g_TextureValueName, textureSlot);
        pShaderManager->setIntValue(g_UseTextureName, true);
        pShaderManager->setVec2Value(g_UVScaleName, uvScale);
    } else {
        pShaderManager->setIntValue(g_UseTextureName, false);
        pShaderManager->setVec4Value(g_ColorValueName, objectColor);
    }
}

// Base Implementation (does nothing)
void Shape::Draw(ShaderManager* pShaderManager, ShapeMeshes* pBasicMeshes) {
    // Should not be called directly, but we can have it just in case.
}

// ----------------------------------------------------------------------------
// Derived Class Implementations
// ----------------------------------------------------------------------------

void MeshCube::Draw(ShaderManager* pShaderManager, ShapeMeshes* pBasicMeshes) {
    PrepareDraw(pShaderManager);
    pBasicMeshes->DrawBoxMesh();
}

void MeshCylinder::Draw(ShaderManager* pShaderManager, ShapeMeshes* pBasicMeshes) {
    PrepareDraw(pShaderManager);
    pBasicMeshes->DrawCylinderMesh();
}

void MeshPlane::Draw(ShaderManager* pShaderManager, ShapeMeshes* pBasicMeshes) {
    PrepareDraw(pShaderManager);
    pBasicMeshes->DrawPlaneMesh();
}

void MeshSphere::Draw(ShaderManager* pShaderManager, ShapeMeshes* pBasicMeshes) {
    PrepareDraw(pShaderManager);
    pBasicMeshes->DrawSphereMesh();
}

void MeshTorus::Draw(ShaderManager* pShaderManager, ShapeMeshes* pBasicMeshes) {
    PrepareDraw(pShaderManager);
    pBasicMeshes->DrawTorusMesh();
}
