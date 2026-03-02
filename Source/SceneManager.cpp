///////////////////////////////////////////////////////////////////////////////
// SceneManager.cpp
// ============
// Manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
//
//  Note: This file includes my texture loading + the mug/table scene setup.
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// shader uniform names (matches the provided shader files)
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 ***********************************************************/
SceneManager::SceneManager(ShaderManager* pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();

	// texture list setup (max 16 textures in this project template)
	for (int i = 0; i < 16; i++)
	{
		m_textureIDs[i].tag = "/0";
		m_textureIDs[i].ID = -1;
	}
	m_loadedTextures = 0;
}

/***********************************************************
 *  ~SceneManager()
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;

	// free GPU texture memory
	DestroyGLTextures();

	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  Loads an image from disk and registers it with a tag.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// flip so textures map the right direction with OpenGL UVs
	stbi_set_flip_vertically_on_load(true);

	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	if (image)
	{
		std::cout << "Loaded texture: " << filename
			<< " (" << width << "x" << height << "), channels: " << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// wrap + filtering
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		if (colorChannels == 3)
		{
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		}
		else if (colorChannels == 4)
		{
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		}
		else
		{
			std::cout << "Texture format not handled (channels = " << colorChannels << ")\n";
			stbi_image_free(image);
			glBindTexture(GL_TEXTURE_2D, 0);
			return false;
		}

		glGenerateMipmap(GL_TEXTURE_2D);

		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0);

		// register texture
		if (m_loadedTextures < 16)
		{
			m_textureIDs[m_loadedTextures].ID = textureID;
			m_textureIDs[m_loadedTextures].tag = tag;
			m_loadedTextures++;
			return true;
		}

		std::cout << "Texture limit hit (16 max)\n";
		glDeleteTextures(1, &textureID);
		return false;
	}

	std::cout << "Could not load image: " << filename << std::endl;
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  Binds each loaded texture to a texture unit (0..15)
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
 *  DestroyGLTextures()
 *
 *  Deletes textures that were created so we don’t leak GPU memory
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glDeleteTextures(1, &m_textureIDs[i].ID);
		m_textureIDs[i].ID = 0;
	}
	m_loadedTextures = 0;
}

/***********************************************************
 *  FindTextureID()
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
		{
			index++;
		}
	}

	return textureID;
}

/***********************************************************
 *  FindTextureSlot()
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
		{
			index++;
		}
	}

	return textureSlot;
}

/***********************************************************
 *  FindMaterial()
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return false;
	}

	int index = 0;
	bool bFound = false;

	while ((index < (int)m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.ambientColor = m_objectMaterials[index].ambientColor;
			material.ambientStrength = m_objectMaterials[index].ambientStrength;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return bFound;
}

/***********************************************************
 *  SetTransformations()
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	scale = glm::scale(scaleXYZ);
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationX * rotationY * rotationZ * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	glm::vec4 currentColor;
	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 ***********************************************************/
void SceneManager::SetShaderTexture(std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureSlot = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureSlot);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 ***********************************************************/
void SceneManager::SetShaderMaterial(std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		if (FindMaterial(materialTag, material))
		{
			m_pShaderManager->setVec3Value("material.ambientColor", material.ambientColor);
			m_pShaderManager->setFloatValue("material.ambientStrength", material.ambientStrength);
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/***********************************************************
 *  LoadSceneTextures()
 *
 *  Using 512/1024 textures here so they look clean without
 *  making the scene feel heavy.
 ***********************************************************/
void SceneManager::LoadSceneTextures()
{


	CreateGLTexture("wood.jpg", "wood");       // table surface
	CreateGLTexture("ceramic.jpg", "ceramic"); // mug body + handle

	BindGLTextures();
}

void SceneManager::SetUseLighting(bool enabled)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setBoolValue(g_UseLightingName, enabled);
	}
}

void SceneManager::DefineObjectMaterials()
{
	m_objectMaterials.clear();

	// Matte (good for wood plane)
	OBJECT_MATERIAL matte;
	matte.tag = "matte";
	matte.ambientStrength = 0.25f;
	matte.ambientColor = glm::vec3(0.20f, 0.20f, 0.20f);
	matte.diffuseColor = glm::vec3(0.80f, 0.80f, 0.80f);
	matte.specularColor = glm::vec3(0.08f, 0.08f, 0.08f);
	matte.shininess = 8.0f;
	m_objectMaterials.push_back(matte);

	// Ceramic-ish
	OBJECT_MATERIAL ceramic;
	ceramic.tag = "ceramic";
	ceramic.ambientStrength = 0.22f;
	ceramic.ambientColor = glm::vec3(0.18f, 0.18f, 0.18f);
	ceramic.diffuseColor = glm::vec3(0.85f, 0.85f, 0.85f);
	ceramic.specularColor = glm::vec3(0.35f, 0.35f, 0.35f);
	ceramic.shininess = 24.0f;
	m_objectMaterials.push_back(ceramic);

	// Paper/cardboard-ish for books
	OBJECT_MATERIAL paper;
	paper.tag = "paper";
	paper.ambientStrength = 0.25f;
	paper.ambientColor = glm::vec3(0.20f, 0.20f, 0.20f);
	paper.diffuseColor = glm::vec3(0.85f, 0.85f, 0.85f);
	paper.specularColor = glm::vec3(0.05f, 0.05f, 0.05f);
	paper.shininess = 6.0f;
	m_objectMaterials.push_back(paper);

	// Metal-ish for lamp base / globe stand
	OBJECT_MATERIAL metal;
	metal.tag = "metal";
	metal.ambientStrength = 0.20f;
	metal.ambientColor = glm::vec3(0.15f, 0.15f, 0.15f);
	metal.diffuseColor = glm::vec3(0.70f, 0.70f, 0.70f);
	metal.specularColor = glm::vec3(0.55f, 0.55f, 0.55f);
	metal.shininess = 32.0f;
	m_objectMaterials.push_back(metal);
}

void SceneManager::SetupSceneLights()
{
	// turn lighting system on in the shader
	SetUseLighting(true);

	// Light 0: neutral white key light
	m_pShaderManager->setVec3Value("lightSources[0].position", glm::vec3(0.0f, 8.0f, 0.0f));
	m_pShaderManager->setVec3Value("lightSources[0].ambientColor", glm::vec3(0.03f, 0.03f, 0.03f));
	m_pShaderManager->setVec3Value("lightSources[0].diffuseColor", glm::vec3(0.65f, 0.65f, 0.65f));
	m_pShaderManager->setVec3Value("lightSources[0].specularColor", glm::vec3(0.60f, 0.60f, 0.60f));
	m_pShaderManager->setFloatValue("lightSources[0].focalStrength", 24.0f);
	m_pShaderManager->setFloatValue("lightSources[0].specularIntensity", 0.04f);


	// Light 1: colored fill (soft red tint)
	m_pShaderManager->setVec3Value("lightSources[1].position", glm::vec3(0.0f, 4.5f, 2.5f));
	m_pShaderManager->setVec3Value("lightSources[1].ambientColor", glm::vec3(0.02f, 0.004f, 0.004f));
	m_pShaderManager->setVec3Value("lightSources[1].diffuseColor", glm::vec3(0.40f, 0.10f, 0.10f));
	m_pShaderManager->setVec3Value("lightSources[1].specularColor", glm::vec3(0.12f, 0.03f, 0.03f));
	m_pShaderManager->setFloatValue("lightSources[1].focalStrength", 6.0f);
	m_pShaderManager->setFloatValue("lightSources[1].specularIntensity", 0.06f);
}



/***********************************************************
 *  PrepareScene()
 ***********************************************************/
void SceneManager::PrepareScene()
{
	LoadSceneTextures();

	DefineObjectMaterials();
	SetupSceneLights();

	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadTorusMesh();

	// meshes for books/lamp/globe
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->LoadConeMesh();
	m_basicMeshes->LoadSphereMesh();
}


/***********************************************************
 *  RenderScene()
 ***********************************************************/
void SceneManager::RenderScene()
{
	glm::vec3 scaleXYZ;
	glm::vec3 positionXYZ;

	// Table
	scaleXYZ = glm::vec3(8.0f, 1.0f, 8.0f);
	positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);

	SetUseLighting(true);
	SetShaderMaterial("matte");
	SetShaderTexture("wood");
	SetTextureUVScale(6.0f, 6.0f);
	m_basicMeshes->DrawPlaneMesh();


	// Mug
	glm::vec3 cupScale = glm::vec3(0.95f, 1.55f, 0.95f);
	glm::vec3 handleScale = glm::vec3(0.45f, 0.55f, 0.18f);

	float mugYaw = 20.0f;
	float mugX = 0.0f;
	float mugZ = 0.0f;

	scaleXYZ = cupScale;
	positionXYZ = glm::vec3(mugX, 0.02f, mugZ);

	SetTransformations(scaleXYZ, 0.0f, mugYaw, 0.0f, positionXYZ);

	SetUseLighting(false);
	SetShaderTexture("ceramic");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();

	// Handle
	scaleXYZ = handleScale;

	positionXYZ = glm::vec3(
		mugX - (cupScale.x * 1.05f),
		(cupScale.y * 0.55f),
		mugZ
	);

	SetTransformations(
		scaleXYZ,
		0.0f,
		90.0f + mugYaw + 180.0f + 45.0f,
		0.0f,
		positionXYZ
	);

	SetShaderTexture("ceramic");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawTorusMesh();


	// Books
	SetUseLighting(true);
	SetShaderMaterial("paper");

	scaleXYZ = glm::vec3(3.2f, 0.55f, 2.2f);
	positionXYZ = glm::vec3(3.2f, 0.275f, -2.6f);
	SetTransformations(scaleXYZ, 0.0f, 18.0f, 0.0f, positionXYZ);
	SetShaderColor(0.55f, 0.25f, 0.20f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	scaleXYZ = glm::vec3(2.8f, 0.45f, 1.9f);
	positionXYZ = glm::vec3(3.1f, 0.55f + 0.225f, -2.55f);
	SetTransformations(scaleXYZ, 0.0f, 18.0f, 0.0f, positionXYZ);
	SetShaderColor(0.65f, 0.35f, 0.25f, 1.0f);
	m_basicMeshes->DrawBoxMesh();


	// Lamp
	SetUseLighting(true);
	SetShaderMaterial("metal");

	scaleXYZ = glm::vec3(0.45f, 4.2f, 0.45f);
	positionXYZ = glm::vec3(-4.0f, 0.0f, -2.5f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.12f, 0.12f, 0.12f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();

	SetShaderMaterial("matte");
	scaleXYZ = glm::vec3(2.6f, 2.4f, 2.6f);
	positionXYZ = glm::vec3(-4.0f, 4.2f, -2.5f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.95f, 0.90f, 0.75f, 1.0f);
	m_basicMeshes->DrawConeMesh();


	// Globe
	SetUseLighting(true);
	SetShaderMaterial("metal");

	scaleXYZ = glm::vec3(0.35f, 0.9f, 0.35f);
	positionXYZ = glm::vec3(3.6f, 0.0f, 1.6f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.10f, 0.10f, 0.10f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();

	SetShaderMaterial("matte");
	scaleXYZ = glm::vec3(0.9f, 0.9f, 0.9f);
	positionXYZ = glm::vec3(3.6f, 1.8f, 1.6f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.45f, 0.55f, 0.60f, 1.0f);
	m_basicMeshes->DrawSphereMesh();
}