///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ============
// Manages the preparation and rendering of 3D scenes, including object
// transformations, textures, and materials.
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//  Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
//
//  MODIFIED: 
//  - Refactored to use Object-Oriented 'Shape' class hierarchy.
//  - Added interactive object picking and highlighting.
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"
#include <GLFW/glfw3.h> // Make sure to include GLFW for key codes

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>
#include <iostream>

// Anonymous namespace for holding global string constants for shader uniform names.
namespace
{
    const char* g_ModelName = "model";
    const char* g_ColorValueName = "objectColor";
    const char* g_TextureValueName = "objectTexture";
    const char* g_UseTextureName = "bUseTexture";
    const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 * SceneManager()
 *
 * Constructs the SceneManager object.
 ***********************************************************/
SceneManager::SceneManager(ShaderManager* pShaderManager)
{
    m_pShaderManager = pShaderManager;
    m_basicMeshes = new ShapeMeshes();
    m_loadedTextures = 0; // Initialize texture count to zero.
}

/***********************************************************
 * ~SceneManager()
 *
 * Destroys the SceneManager object, freeing allocated memory.
 ***********************************************************/
SceneManager::~SceneManager()
{
    DestroyGLTextures(); // Clean up texture memory on the GPU.
    delete m_basicMeshes;
    m_pShaderManager = nullptr;
    m_basicMeshes = nullptr;
    m_sceneObjects.clear();
}

/***********************************************************
 * CreateGLTexture()
 *
 * Loads an image from a file, creates an OpenGL texture object,
 * and stores its information for later use.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
    int width = 0, height = 0, colorChannels = 0;
    GLuint textureID = 0;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* image = stbi_load(filename, &width, &height, &colorChannels, 0);
    if (image)
    {
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        if (colorChannels == 3)
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
        else if (colorChannels == 4)
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
        else {
            stbi_image_free(image);
            return false;
        }
        glGenerateMipmap(GL_TEXTURE_2D);
        stbi_image_free(image);
        glBindTexture(GL_TEXTURE_2D, 0);
        m_textureIDs[m_loadedTextures].ID = textureID;
        m_textureIDs[m_loadedTextures].tag = tag;
        m_loadedTextures++;
        return true;
    }
    return false;
}

/***********************************************************
 * BindGLTextures()
 *
 * Binds all currently loaded textures to their corresponding
 * texture units.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
    for (int i = 0; i < m_loadedTextures; i++)
    {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
    }
}

/***********************************************************
 * DestroyGLTextures()
 *
 * Frees all texture memory from the GPU.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
    for (int i = 0; i < m_loadedTextures; i++)
    {
        if (m_textureIDs[i].ID != 0)
            glDeleteTextures(1, &m_textureIDs[i].ID);
    }
}

/***********************************************************
 * FindTextureID()
 *
 * Retrieves the OpenGL texture ID associated with a given tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
    for (int i = 0; i < m_loadedTextures; i++)
    {
        if (m_textureIDs[i].tag.compare(tag) == 0) return m_textureIDs[i].ID;
    }
    return -1;
}

/***********************************************************
 * FindTextureSlot()
 *
 * Retrieves the texture unit slot (0-15) associated with a given tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
    for (int i = 0; i < m_loadedTextures; i++)
    {
        if (m_textureIDs[i].tag.compare(tag) == 0) return i;
    }
    return -1;
}

/***********************************************************
 * FindMaterial()
 *
 * Retrieves a defined material's properties using its tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
    for (const auto& mat : m_objectMaterials)
    {
        if (mat.tag == tag)
        {
            material = mat;
            return true;
        }
    }
    return false;
}

// [NEW] Helper function
ShapeMaterial SceneManager::ConvertMaterial(OBJECT_MATERIAL mat) {
    ShapeMaterial sm;
    sm.diffuseColor = mat.diffuseColor;
    sm.specularColor = mat.specularColor;
    sm.shininess = mat.shininess;
    sm.tag = mat.tag;
    return sm;
}

/***********************************************************
 * SetTransformations()
 *
 * Composes and sends the model matrix to the vertex shader.
 ***********************************************************/
void SceneManager::SetTransformations(
    glm::vec3 scaleXYZ,
    float XrotationDegrees,
    float YrotationDegrees,
    float ZrotationDegrees,
    glm::vec3 positionXYZ)
{
    glm::mat4 scale = glm::scale(scaleXYZ);
    glm::mat4 rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
    glm::mat4 rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
    glm::mat4 translation = glm::translate(positionXYZ);
    glm::mat4 model = translation * rotationZ * rotationY * rotationX * scale;
    if (m_pShaderManager) m_pShaderManager->setMat4Value(g_ModelName, model);
}

/***********************************************************
 * SetShaderColor()
 *
 * Sends a solid color to the fragment shader.
 ***********************************************************/
void SceneManager::SetShaderColor(
    float redColorValue,
    float greenColorValue,
    float blueColorValue,
    float alphaValue)
{
    if (m_pShaderManager)
    {
        m_pShaderManager->setVec4Value(g_ColorValueName, glm::vec4(redColorValue, greenColorValue, blueColorValue, alphaValue));
        m_pShaderManager->setIntValue(g_UseTextureName, false);
    }
}

/***********************************************************
 * SetShaderTexture()
 *
 * Selects a texture by its tag and tells the shader to use it.
 ***********************************************************/
void SceneManager::SetShaderTexture(std::string textureTag)
{
    if (m_pShaderManager)
    {
        int slot = FindTextureSlot(textureTag);
        if (slot != -1)
        {
            m_pShaderManager->setSampler2DValue(g_TextureValueName, slot);
            m_pShaderManager->setIntValue(g_UseTextureName, true);
        }
        else
        {
            m_pShaderManager->setIntValue(g_UseTextureName, false);
        }
    }
}

/***********************************************************
 * SetTextureUVScale()
 *
 * Sends a UV scaling factor to the shader for texture tiling.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
    if (m_pShaderManager) m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
}

/***********************************************************
 * SetShaderMaterial()
 *
 * Sends material properties to the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(std::string materialTag)
{
    OBJECT_MATERIAL material;
    if (FindMaterial(materialTag, material))
    {
        m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
        m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
        m_pShaderManager->setFloatValue("material.shininess", material.shininess);
    }
}

/***********************************************************
 * LoadSceneTextures()
 *
 * Loads all textures required for the scene.
 ***********************************************************/
void SceneManager::LoadSceneTextures()
{
    CreateGLTexture("textures/ground.jpg", "ground");
    CreateGLTexture("textures/table.jpg", "table");
    CreateGLTexture("textures/leg.jpg", "leg");
    CreateGLTexture("textures/bowl.jpg", "bowl");
    BindGLTextures();
}

/***********************************************************
 * PrepareScene()
 *
 * Prepares the 3D scene by loading assets and setting up lighting.
 ***********************************************************/
void SceneManager::PrepareScene()
{
    LoadSceneTextures();
    m_basicMeshes->LoadPlaneMesh();
    m_basicMeshes->LoadCylinderMesh();
    m_basicMeshes->LoadTorusMesh();
    m_basicMeshes->LoadSphereMesh();

    if (m_pShaderManager)
    {
        m_pShaderManager->setBoolValue(g_UseLightingName, true);
        m_pShaderManager->setVec3Value("directionalLight.direction", glm::vec3(-0.5f, -1.0f, -0.5f));
        m_pShaderManager->setVec3Value("directionalLight.ambient", glm::vec3(0.2f, 0.2f, 0.2f));
        m_pShaderManager->setVec3Value("directionalLight.diffuse", glm::vec3(0.8f, 0.8f, 0.8f));
        m_pShaderManager->setVec3Value("directionalLight.specular", glm::vec3(0.9f, 0.9f, 0.9f));
        m_pShaderManager->setIntValue("directionalLight.bActive", 1);
        m_pShaderManager->setVec3Value("pointLights[0].position", glm::vec3(1.0f, 7.0f, 0.0f));
        m_pShaderManager->setVec3Value("pointLights[0].ambient", glm::vec3(0.1f, 0.05f, 0.0f));
        m_pShaderManager->setVec3Value("pointLights[0].diffuse", glm::vec3(1.0f, 0.5f, 0.0f));
        m_pShaderManager->setVec3Value("pointLights[0].specular", glm::vec3(1.0f, 0.5f, 0.0f));
        m_pShaderManager->setFloatValue("pointLights[0].constant", 1.0f);
        m_pShaderManager->setFloatValue("pointLights[0].linear", 0.09f);
        m_pShaderManager->setFloatValue("pointLights[0].quadratic", 0.032f);
        m_pShaderManager->setIntValue("pointLights[0].bActive", 1);
        for (int i = 1; i < 5; ++i) {
            m_pShaderManager->setIntValue("pointLights[" + std::to_string(i) + "].bActive", 0);
        }
        m_pShaderManager->setIntValue("spotLight.bActive", 0);
    }
    // Define materials
    OBJECT_MATERIAL groundMat = { glm::vec3(1.0f), glm::vec3(0.5f), 32.0f, "ground" };
    OBJECT_MATERIAL tableMat = { glm::vec3(1.0f), glm::vec3(0.4f), 16.0f, "table" };
    OBJECT_MATERIAL legMat = { glm::vec3(1.0f), glm::vec3(0.2f), 8.0f, "leg" };
    OBJECT_MATERIAL bowlMat = { glm::vec3(1.0f), glm::vec3(1.0f), 64.0f, "bowl" };
    OBJECT_MATERIAL appleMat = { glm::vec3(1.0f), glm::vec3(0.8f), 32.0f, "apple" };
    OBJECT_MATERIAL orangeMat = { glm::vec3(1.0f), glm::vec3(0.2f), 8.0f, "orange" };
    m_objectMaterials = { groundMat, tableMat, legMat, bowlMat, appleMat, orangeMat };

    // --- Create and Add Shapes to the Scene ---

    // 1. Ground Pane
    auto ground = std::make_shared<MeshPlane>();
    ground->SetTransform(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(50.0f, 1.0f, 50.0f));
    ground->SetMaterial(ConvertMaterial(groundMat));
    ground->SetTexture("ground", glm::vec2(20.0f, 20.0f));
    ground->textureSlot = FindTextureSlot("ground"); // Assign slot
    m_sceneObjects.push_back(ground);

    // 2. Table Top
    m_pTable = std::make_shared<MeshPlane>();
    m_pTable->SetTransform(glm::vec3(0.0f, 4.0f, 0.0f), glm::vec3(0.0f), glm::vec3(8.0f, 1.0f, 4.0f));
    m_pTable->SetMaterial(ConvertMaterial(tableMat));
    m_pTable->SetTexture("table", glm::vec2(1.0f, 1.0f));
    m_pTable->textureSlot = FindTextureSlot("table");
    m_sceneObjects.push_back(m_pTable);

    // 3. Table Legs
    auto createLeg = [&](glm::vec3 pos) {
        auto leg = std::make_shared<MeshCylinder>();
        leg->SetTransform(pos, glm::vec3(0.0f), glm::vec3(0.25f, 2.0f, 0.25f));
        leg->SetMaterial(ConvertMaterial(legMat));
        leg->SetTexture("leg", glm::vec2(1.0f));
        leg->textureSlot = FindTextureSlot("leg");
        m_sceneObjects.push_back(leg);
    };
    createLeg(glm::vec3(-3.8f, 2.0f, -1.8f));
    createLeg(glm::vec3(3.8f, 2.0f, -1.8f));
    createLeg(glm::vec3(-3.8f, 2.0f, 1.8f));
    createLeg(glm::vec3(3.8f, 2.0f, 1.8f));

    // 4. Bowl
    auto bowlBase = std::make_shared<MeshCylinder>();
    bowlBase->SetTransform(glm::vec3(1.0f, 4.05f, 0.0f), glm::vec3(0.0f), glm::vec3(0.7f, 0.1f, 0.7f));
    bowlBase->SetMaterial(ConvertMaterial(bowlMat));
    bowlBase->SetTexture("bowl", glm::vec2(1.0f));
    bowlBase->textureSlot = FindTextureSlot("bowl");
    m_sceneObjects.push_back(bowlBase);

    auto bowlTorus = std::make_shared<MeshTorus>();
    bowlTorus->SetTransform(glm::vec3(1.0f, 4.4f, 0.0f), glm::vec3(90.0f, 0.0f, 0.0f), glm::vec3(1.0f));
    bowlTorus->SetMaterial(ConvertMaterial(bowlMat));
    bowlTorus->SetTexture("bowl", glm::vec2(1.0f));
    bowlTorus->textureSlot = FindTextureSlot("bowl");
    m_sceneObjects.push_back(bowlTorus);

    // 5. Apple
    m_pApple = std::make_shared<MeshSphere>();
    m_pApple->SetTransform(glm::vec3(0.7f, 4.5f, -0.2f), glm::vec3(0.0f), glm::vec3(0.4f));
    m_pApple->SetMaterial(ConvertMaterial(appleMat));
    m_pApple->SetColor(glm::vec4(1.0f, 0.1f, 0.1f, 1.0f)); // Red
    m_pApple->bUseTexture = false; // Override to use color
    m_sceneObjects.push_back(m_pApple);

    // 6. Orange
    m_pOrange = std::make_shared<MeshSphere>();
    m_pOrange->SetTransform(glm::vec3(1.3f, 4.5f, 0.2f), glm::vec3(0.0f), glm::vec3(0.45f));
    m_pOrange->SetMaterial(ConvertMaterial(orangeMat));
    m_pOrange->SetColor(glm::vec4(1.0f, 0.6f, 0.0f, 1.0f)); // Orange
    m_pOrange->bUseTexture = false;
    m_sceneObjects.push_back(m_pOrange);
}

/***********************************************************
 * RenderScene()
 *
 * Renders the 3D scene by drawing all objects.
 ***********************************************************/
void SceneManager::RenderScene()
{
    if (!m_pShaderManager) return;
    
    // Bind all textures once (or let individual objects handle if optimizing)
    BindGLTextures();

    // Iterate through all objects and draw them
    for (auto& shape : m_sceneObjects) {
        if (shape) {
            shape->Draw(m_pShaderManager, m_basicMeshes);
        }
    }
}

/***********************************************************
 * ProcessInput() - [NEW]
 *
 * Handles user input for scene interaction.
 ***********************************************************/
void SceneManager::ProcessInput(GLFWwindow* window)
{
    // Key '1': Select Table (Change texture/color or highlight)
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS)
    {
        if (m_pTable) {
            // Toggles between table texture and a solid wood color for demo
            if (m_pTable->bUseTexture) {
                m_pTable->bUseTexture = false;
                m_pTable->SetColor(glm::vec4(0.6f, 0.3f, 0.1f, 1.0f)); // Wood color
            } else {
                m_pTable->bUseTexture = true;
            }
        }
    }
    
    // Key '2': Select Apple (Change Color)
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS)
    {
        if (m_pApple) {
            m_pApple->SetColor(glm::vec4(0.0f, 1.0f, 0.0f, 1.0f)); // Turn Green
        }
    }
    
    // Key '3': Select Orange (Change Color)
    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS)
    {
        if (m_pOrange) {
            m_pOrange->SetColor(glm::vec4(1.0f, 1.0f, 0.0f, 1.0f)); // Turn Yellow
        }
    }

    // Key '4': Reset Fruits
    if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS)
    {
        if (m_pApple) m_pApple->SetColor(glm::vec4(1.0f, 0.1f, 0.1f, 1.0f));
        if (m_pOrange) m_pOrange->SetColor(glm::vec4(1.0f, 0.6f, 0.0f, 1.0f));
    }
}