///////////////////////////////////////////////////////////////////////////////
// viewmanager.h
// ============
// manage the viewing of 3D objects within the viewport
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "ViewManager.h"

// GLM Math Header inclusions
#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>
#include <glm/gtc/type_ptr.hpp>    

// declaration of the global variables and defines
namespace
{
	// Variables for window width and height
	const int WINDOW_WIDTH = 1000;
	const int WINDOW_HEIGHT = 800;
	const char* g_ViewName = "view";
	const char* g_ProjectionName = "projection";

	// camera object used for viewing and interacting with
	// the 3D scene
	Camera* g_pCamera = nullptr;

	// these variables are used for mouse movement processing
	float gLastX = WINDOW_WIDTH / 2.0f;
	float gLastY = WINDOW_HEIGHT / 2.0f;
	bool gFirstMouse = true;

	// time between current frame and last frame
	float gDeltaTime = 0.0f; 
	float gLastFrame = 0.0f;

	// the following variable is false when orthographic projection
	// is off and true when it is on
	bool bOrthographicProjection = false;

	// mouse look (camera orientation)
	float gYaw = -90.0f;
	float gPitch = 0.0f;

	// movement speed (scroll will adjust this)
	float gCameraSpeed = 5.0f;

	// key tap handling for projection toggle
	bool gPrevPKeyDown = false;
	bool gPrevOKeyDown = false;

}

/***********************************************************
 *  ViewManager()
 *
 *  The constructor for the class
 ***********************************************************/
ViewManager::ViewManager(
	ShaderManager *pShaderManager)
{
	// initialize the member variables
	m_pShaderManager = pShaderManager;
	m_pWindow = NULL;
	g_pCamera = new Camera();
	// default camera view parameters
	g_pCamera->Position = glm::vec3(0.0f, 5.0f, 12.0f);
	g_pCamera->Front = glm::vec3(0.0f, -0.5f, -2.0f);
	g_pCamera->Up = glm::vec3(0.0f, 1.0f, 0.0f);
	g_pCamera->Zoom = 80;
}

/***********************************************************
 *  ~ViewManager()
 *
 *  The destructor for the class
 ***********************************************************/
ViewManager::~ViewManager()
{
	// free up allocated memory
	m_pShaderManager = NULL;
	m_pWindow = NULL;
	if (NULL != g_pCamera)
	{
		delete g_pCamera;
		g_pCamera = NULL;
	}
}

/***********************************************************
 *  CreateDisplayWindow()
 *
 *  This method is used to create the main display window.
 ***********************************************************/
GLFWwindow* ViewManager::CreateDisplayWindow(const char* windowTitle)
{
	GLFWwindow* window = nullptr;

	// try to create the displayed OpenGL window
	window = glfwCreateWindow(
		WINDOW_WIDTH,
		WINDOW_HEIGHT,
		windowTitle,
		NULL, NULL);
	if (window == NULL)
	{
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return NULL;
	}
	glfwMakeContextCurrent(window);

	// tell GLFW to capture all mouse events
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

	// this callback is used to receive mouse moving events
	glfwSetCursorPosCallback(window, &ViewManager::Mouse_Position_Callback);

	/// Callback for scroll wheel
	glfwSetScrollCallback(window, &ViewManager::Mouse_Scroll_Callback);

	// enable blending for supporting tranparent rendering
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	m_pWindow = window;

	return(window);
}

/***********************************************************
 *  Mouse_Position_Callback()
 *
 *  This method is automatically called from GLFW whenever
 *  the mouse is moved within the active GLFW display window.
 ***********************************************************/
void ViewManager::Mouse_Position_Callback(GLFWwindow* window, double xMousePos, double yMousePos)
{
	if (gFirstMouse)
	{
		gLastX = (float)xMousePos;
		gLastY = (float)yMousePos;
		gFirstMouse = false;
	}

	float xoffset = (float)xMousePos - gLastX;
	float yoffset = gLastY - (float)yMousePos; // reversed since y goes top->bottom

	gLastX = (float)xMousePos;
	gLastY = (float)yMousePos;

	const float sensitivity = 0.08f;
	xoffset *= sensitivity;
	yoffset *= sensitivity;

	gYaw += xoffset;
	gPitch += yoffset;

	// clamp pitch to prevent flip
	if (gPitch > 89.0f)  gPitch = 89.0f;
	if (gPitch < -89.0f) gPitch = -89.0f;

	glm::vec3 front;
	front.x = cos(glm::radians(gYaw)) * cos(glm::radians(gPitch));
	front.y = sin(glm::radians(gPitch));
	front.z = sin(glm::radians(gYaw)) * cos(glm::radians(gPitch));

	g_pCamera->Front = glm::normalize(front);
}

void ViewManager::Mouse_Scroll_Callback(GLFWwindow* window, double xOffset, double yOffset)
{
	// Scroll up -> faster, scroll down -> slower
	gCameraSpeed += (float)yOffset * 0.5f;

	// clamp to reasonable values
	if (gCameraSpeed < 0.5f)  gCameraSpeed = 0.5f;
	if (gCameraSpeed > 20.0f) gCameraSpeed = 20.0f;
}



/***********************************************************
 *  ProcessKeyboardEvents()
 *
 *  This method is called to process any keyboard events
 *  that may be waiting in the event queue.
 ***********************************************************/
void ViewManager::ProcessKeyboardEvents()
{
	// close the window if the escape key has been pressed (nice QOL)
	if (glfwGetKey(m_pWindow, GLFW_KEY_ESCAPE) == GLFW_PRESS)
	{
		glfwSetWindowShouldClose(m_pWindow, true);
	}

	// ----- Projection toggles (tap) -----
	bool pDown = glfwGetKey(m_pWindow, GLFW_KEY_P) == GLFW_PRESS;
	bool oDown = glfwGetKey(m_pWindow, GLFW_KEY_O) == GLFW_PRESS;

	if (pDown && !gPrevPKeyDown)
	{
		bOrthographicProjection = false; // Perspective
	}
	if (oDown && !gPrevOKeyDown)
	{
		bOrthographicProjection = true;  // Orthographic
	}

	gPrevPKeyDown = pDown;
	gPrevOKeyDown = oDown;

	// No movement in ortho
	if (bOrthographicProjection)
		return;

	// ----- Movement (WASD + QE) -----
	const float velocity = gCameraSpeed * gDeltaTime;

	// forward/back
	if (glfwGetKey(m_pWindow, GLFW_KEY_W) == GLFW_PRESS)
		g_pCamera->Position += g_pCamera->Front * velocity;

	if (glfwGetKey(m_pWindow, GLFW_KEY_S) == GLFW_PRESS)
		g_pCamera->Position -= g_pCamera->Front * velocity;

	// left/right (strafe)
	glm::vec3 right = glm::normalize(glm::cross(g_pCamera->Front, g_pCamera->Up));

	if (glfwGetKey(m_pWindow, GLFW_KEY_A) == GLFW_PRESS)
		g_pCamera->Position -= right * velocity;

	if (glfwGetKey(m_pWindow, GLFW_KEY_D) == GLFW_PRESS)
		g_pCamera->Position += right * velocity;

	// up/down
	if (glfwGetKey(m_pWindow, GLFW_KEY_Q) == GLFW_PRESS)
		g_pCamera->Position += g_pCamera->Up * velocity;

	if (glfwGetKey(m_pWindow, GLFW_KEY_E) == GLFW_PRESS)
		g_pCamera->Position -= g_pCamera->Up * velocity;
}


/***********************************************************
 *  PrepareSceneView()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void ViewManager::PrepareSceneView()
{
	glm::mat4 view;
	glm::mat4 projection;

	// per-frame timing
	float currentFrame = glfwGetTime();
	gDeltaTime = currentFrame - gLastFrame;
	gLastFrame = currentFrame;

	// process input
	ProcessKeyboardEvents();

	// get the current view matrix from the camera
	view = g_pCamera->GetViewMatrix();

	// define the current projection matrix
	if (bOrthographicProjection == false)
	{
		// Perspective view
		projection = glm::perspective(
			glm::radians(g_pCamera->Zoom),
			(GLfloat)WINDOW_WIDTH / (GLfloat)WINDOW_HEIGHT,
			0.1f,
			100.0f
		);
	}
	else
	{
		// Orthographic view
		float orthoScale = 4.0f;
		float aspect = (GLfloat)WINDOW_WIDTH / (GLfloat)WINDOW_HEIGHT;

		projection = glm::ortho(
			-orthoScale * aspect, orthoScale * aspect,
			-orthoScale, orthoScale,
			0.1f, 100.0f
		);

		glm::vec3 target = glm::vec3(0.0f, 1.25f, 0.0f);
		glm::vec3 orthoCamPos = glm::vec3(0.0f, 2.0f, 10.0f);

		view = glm::lookAt(orthoCamPos, target, glm::vec3(0.0f, 1.0f, 0.0f));
	}

	// push matrices to shader
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ViewName, view);
		m_pShaderManager->setMat4Value(g_ProjectionName, projection);
		m_pShaderManager->setVec3Value("viewPosition", g_pCamera->Position);
	}
}
