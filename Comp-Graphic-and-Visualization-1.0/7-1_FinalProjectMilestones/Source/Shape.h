///////////////////////////////////////////////////////////////////////////////
// Shape.h
// =======
// Base class and derived classes for 3D shapes in the scene.
// Handles transformation, material properties, and drawing.
//
// AUTHOR: Donovan Taylor   
// DATE: 1/25/26
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>
#include <string>
#include <vector>
#include <memory>

#include "ShaderManager.h"
#include "ShapeMeshes.h"

// Material structure matching the one in SceneManager
struct ShapeMaterial {
    glm::vec3 diffuseColor;
    glm::vec3 specularColor;
    float shininess;
    std::string tag;
};

class Shape {
public:
    Shape();
    virtual ~Shape() = default;

    // Transformation properties
    glm::vec3 position;
    glm::vec3 rotation; // In degrees, Euler angles (X, Y, Z)
    glm::vec3 scale;

    // Material properties
    ShapeMaterial material;
    bool bUseTexture;
    std::string textureTag;
    glm::vec2 uvScale;
    
    // Additional color property for non-material coloring (or tinting)
    glm::vec4 objectColor;

    // Core methods
    void SetTransform(glm::vec3 pos, glm::vec3 rot, glm::vec3 sc);
    void SetMaterial(ShapeMaterial mat);
    void SetTexture(std::string tag, glm::vec2 uv = glm::vec2(1.0f, 1.0f));
    void SetColor(glm::vec4 color);

    // Virtual draw method to be implemented by derived classes
    // Requires pointers to managers to perform actual drawing calls
    virtual void Draw(ShaderManager* pShaderManager, ShapeMeshes* pBasicMeshes);

protected:
    // Helper to set common shader uniforms before drawing
    void PrepareDraw(ShaderManager* pShaderManager);
    
    // Helper accessors for SceneManager to find texture slots
    // Note: In a cleaner design, SceneManager might pass the texture slot directly,
    // but we'll stick to the existing pattern where SceneManager looks it up.
    // actually, SceneManager knows the slots. We will implement the lookups in SceneManager
    // and pass the bound texture info or handle it in the Draw call if possible.
    // NOTE: To keep it simple and aligned with existing code, SceneManager will be responsible
    // for binding textures. We just tell it WHAT to bind.
    // However, Inside Draw() we have pShaderManager. We need the texture slot.
    // We'll rely on SceneManager to handle the slot lookup helper, OR we make this class hold the slot if known.
    // For now, let's assume SceneManager handles the global texture map, but wait, 
    // the Shape needs to tell ShaderManager which texture slot to use.
    // To solve this cleanly without changing SceneManager's texture management too much:
    // We will assume SceneManager prepares the textures in slots 0..N.
    // But the Shape only knows the TAG.
    // We might need to pass a callback or function to find the slot, OR
    // we just let SceneManager handle the setup if we move the logic there?
    // No, we want `Draw()` here.
    // Solution: We'll add a helper in SceneManager (public static or pass instance) to get slot from tag?
    // Or easier: Just pass the texture slot ID to the Shape when configuring it?
    // Let's add `textureSlot` to the Shape class. SceneManager can set it when creating the shape.
    
public:
    int textureSlot; // The texture unit index this shape's texture is bound to
};

// Derived Classes

class MeshCube : public Shape {
public:
    void Draw(ShaderManager* pShaderManager, ShapeMeshes* pBasicMeshes) override;
};

class MeshCylinder : public Shape {
public:
    void Draw(ShaderManager* pShaderManager, ShapeMeshes* pBasicMeshes) override;
};

class MeshPlane : public Shape {
public:
    void Draw(ShaderManager* pShaderManager, ShapeMeshes* pBasicMeshes) override;
};

class MeshSphere : public Shape {
public:
    void Draw(ShaderManager* pShaderManager, ShapeMeshes* pBasicMeshes) override;
};

class MeshTorus : public Shape {
public:
    void Draw(ShaderManager* pShaderManager, ShapeMeshes* pBasicMeshes) override;
};
