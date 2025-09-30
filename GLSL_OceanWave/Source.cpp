#include <iostream>
#include <cassert>
#include <array>
#include <fstream>
#include <vector>
#include <random>


#include "../Library/glew/include/GL/glew.h"
#include "../Library/glfw/include/GLFW/glfw3.h"


#include "../Library/glm/glm/glm.hpp"
#include "../Library/glm/glm/ext.hpp"
#include "../Library/glm/glm/gtx/string_cast.hpp"
#include "../Library/freeglut/GL/freeglut.h"
#include "../Library/freeglut/GL/glut.h"

#define STB_IMAGE_IMPLEMENTATION
#include "../Library/stb/stb_image.h"


#pragma comment(lib, "../Library/glew/lib/Release/x64/glew32.lib")
#pragma comment(lib, "../Library/glfw/lib-vc2022/glfw3.lib")
#pragma comment(lib, "../Library/freeglut/freeglut.lib")

// Window 16:9
int Width = 1600;
int Height = 900;

std::string ReadFile(const char* FilePath)
{
	std::string FileContents;

	if (std::ifstream FileStream{ FilePath, std::ios::in })
	{
		FileContents.assign(std::istreambuf_iterator<char>(FileStream), std::istreambuf_iterator<char>());
	}

	return FileContents;

}

void CheckShader(GLuint ShaderId)
{
	GLint Result = GL_TRUE;
	glGetShaderiv(ShaderId, GL_COMPILE_STATUS, &Result);

	if (Result == GL_FALSE)
	{
		GLint InfoLogLength = 0;
		glGetShaderiv(ShaderId, GL_INFO_LOG_LENGTH, &InfoLogLength);

		if (InfoLogLength > 0)
		{
			std::string ShaderInfoLog(InfoLogLength, '\0');
			glGetShaderInfoLog(ShaderId, InfoLogLength, nullptr, &ShaderInfoLog[0]);

			std::cout << "Shader error." << std::endl;
			std::cout << ShaderInfoLog << std::endl;

			assert(false);

		}

	}
}


GLuint LoadShaders(const char* VertexShaderFile, const char* FragmentShaderFile)
{
	std::string VertexShaderSource = ReadFile(VertexShaderFile);
	std::string FragmentShaderSource = ReadFile(FragmentShaderFile);

	assert(!VertexShaderSource.empty());
	assert(!FragmentShaderSource.empty());

	// Id Vertex and Fragment Shader
	GLuint VertexShaderId = glCreateShader(GL_VERTEX_SHADER);
	GLuint FragmentShaderId = glCreateShader(GL_FRAGMENT_SHADER);

	std::cout << "Compiling..." << VertexShaderFile << std::endl;
	const char* VertexShaderSourcePtr = VertexShaderSource.c_str();
	glShaderSource(VertexShaderId, 1, &VertexShaderSourcePtr, nullptr);
	glCompileShader(VertexShaderId);

	CheckShader(VertexShaderId);

	std::cout << "Compiling..." << FragmentShaderFile << std::endl;
	const char* FragmentShaderSourcePtr = FragmentShaderSource.c_str();
	glShaderSource(FragmentShaderId, 1, &FragmentShaderSourcePtr, nullptr);
	glCompileShader(FragmentShaderId);

	CheckShader(FragmentShaderId);

	std::cout << "Linking the program." << std::endl;
	GLuint ProgramId = glCreateProgram();
	glAttachShader(ProgramId, VertexShaderId);
	glAttachShader(ProgramId, FragmentShaderId);
	glLinkProgram(ProgramId);

	GLint Result = GL_TRUE;
	glGetProgramiv(ProgramId, GL_LINK_STATUS, &Result);

	if (Result == GL_FALSE)
	{
		// Log
		GLint InfoLogLength = 0;
		glGetProgramiv(ProgramId, GL_INFO_LOG_LENGTH, &InfoLogLength);

		if (InfoLogLength > 0)
		{
			std::string ProgramInfoLog(InfoLogLength, '\0');
			glGetProgramInfoLog(ProgramId, InfoLogLength, nullptr, &ProgramInfoLog[0]);

			std::cout << "Error linking program." << std::endl;
			std::cout << ProgramInfoLog << std::endl;

			assert(false);
		}

	}

	glDetachShader(ProgramId, VertexShaderId);
	glDetachShader(ProgramId, FragmentShaderId);

	glDeleteShader(VertexShaderId);
	glDeleteShader(FragmentShaderId);

	return ProgramId;
}

GLuint LoadTexture(const char* TextureFile)
{
	std::cout << "Loading texture... " << TextureFile << std::endl;

	stbi_set_flip_vertically_on_load(true);

	int TextureWidth = 0, TextureHeight = 0;
	int NumberOfComponents = 0;
	unsigned char* TextureData = stbi_load(TextureFile, &TextureWidth, &TextureHeight, &NumberOfComponents, 3); // 3 -> RGB

	assert(TextureData);

	// Texture
	GLuint TextureId;
	glGenTextures(1, &TextureId); // 1 texture

	// Enable texture
	glBindTexture(GL_TEXTURE_2D, TextureId);

	// Copy texture to GPU
	GLint Level = 0;
	GLint Border = 0;
	glTexImage2D(GL_TEXTURE_2D, Level, GL_RGB, TextureWidth, TextureHeight, Border, GL_RGB, GL_UNSIGNED_BYTE, TextureData);

	// Filters
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

	// Texture Wrapping
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); // S is the U coordinate of the UV map
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT); // T is the V coordinate of the UV map

	// MIPMAP
	glGenerateMipmap(GL_TEXTURE_2D);

	glBindTexture(GL_TEXTURE_2D, 0);

	stbi_image_free(TextureData);

	return TextureId;

}

struct Vertex
{
	glm::vec3 Position;
	glm::vec3 Normal;
	glm::vec3 Color;
	glm::vec2 UV;
};

struct DirectionalLight
{
	glm::vec3 Direction;
	GLfloat Intensity;
};


GLuint LoadGeometry()
{

	std::array<Vertex, 6> Quad = {
		Vertex { glm::vec3 { -1.0f, -1.0f, 0.0f },
				 glm::vec3{ 0.0f, 0.0f, 1.0f },
				 glm::vec3{ 1.0f, 0.0f, 0.0f },
				 glm::vec2{ 0.0f, 0.0f } },

		Vertex { glm::vec3 { 1.0f, -1.0f, 0.0f },
				 glm::vec3{ 0.0f, 0.0f, 1.0f },
				 glm::vec3{ 0.0f, 1.0f, 0.0f },
				 glm::vec2{ 1.0f, 0.0f } },

		Vertex { glm::vec3 { 1.0f,  1.0f, 0.0f },
				 glm::vec3{ 0.0f, 0.0f, 1.0f },
				 glm::vec3{ 1.0f, 0.0f, 0.0f },
				 glm::vec2{ 0.0f, 1.0f } },

		Vertex { glm::vec3 { -1.0f,  1.0f, 0.0f },
				 glm::vec3{ 0.0f, 0.0f, 1.0f },
				 glm::vec3{ 0.0f, 0.0f, 1.0f },
				 glm::vec2{ 0.0f, 1.0f } },
	};

	std::array<glm::ivec3, 2> Indices = { glm::ivec3{ 0, 1, 3 }, glm::ivec3{ 3, 1, 2 } };

	GLuint VertexBuffer;

	// VertexBuffer (VBO).
	glGenBuffers(1, &VertexBuffer);

	// EBO
	GLuint ElementBuffer = 0;
	glGenBuffers(1, &ElementBuffer);

	glBindBuffer(GL_ARRAY_BUFFER, VertexBuffer);

	glBufferData(GL_ARRAY_BUFFER, sizeof(Quad), Quad.data(), GL_STATIC_DRAW);

	// Element Buffer
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ElementBuffer);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(Indices), Indices.data(), GL_STATIC_DRAW);

	// Vertex Array Object (VAO)
	GLuint VAO;
	glGenVertexArrays(1, &VAO);

	// VAO
	glBindVertexArray(VAO);

	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glEnableVertexAttribArray(2);
	glEnableVertexAttribArray(3);

	glBindBuffer(GL_ARRAY_BUFFER, VertexBuffer);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ElementBuffer);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr); // sizeof(Vertex) is STRIDE . nullptr indicates the offset (starts at 0 Byte).
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_TRUE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, Normal)));
	glVertexAttribPointer(2, 3, GL_FLOAT, GL_TRUE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, Color)));  // GL_TRUE indicates that it is normalized.
	glVertexAttribPointer(3, 2, GL_FLOAT, GL_TRUE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, UV)));

	glBindVertexArray(0);

	return VAO;

}

void GenerateSphereMesh(GLuint Resolution, std::vector<Vertex>& Vertices, std::vector<glm::ivec3>& Indices)
{
	Vertices.clear();
	Indices.clear();

	constexpr float Pi = glm::pi<float>();
	constexpr float TwoPi = glm::two_pi<float>();
	const float InvResolution = 2.0f / static_cast<float>(Resolution - 1);

	// Discretize the domain
	for (GLuint UIndex = 0; UIndex < Resolution; UIndex++)
	{
		const float U = UIndex * InvResolution;
		// Linear interpolation between 0 and TwoPi
		const float	Theta = glm::mix(0.0f, Pi, static_cast<float>(U));

		for (GLuint VIndex = 0; VIndex < Resolution; VIndex++)
		{
			const float	 V = VIndex * InvResolution;
			const float Phi = glm::mix(0.0f, TwoPi, static_cast<float>(V));

			glm::vec3 VertexPosition =
			{
				glm::sin(Theta) * glm::cos(Phi),
				glm::sin(Theta) * glm::sin(Phi),
				glm::cos(Theta)  // Consider the Z axis upwards

			};

			Vertex Vertex
			{
				VertexPosition,
				glm::normalize(VertexPosition),
				glm::vec3{ 1.0f, 1.0f, 1.0f },
				glm::vec2{ 1.0f - U, V }

			};

			Vertices.push_back(Vertex);

		}
	}

	for (GLuint U = 0; U < Resolution - 1; U++)
	{
		for (GLuint V = 0; V < Resolution - 1; V++)
		{
			GLuint P0 = U + V * Resolution;
			GLuint P1 = (U + 1) + V * Resolution;
			GLuint P2 = (U + 1) + (V + 1) * Resolution;
			GLuint P3 = U + (V + 1) * Resolution;

			Indices.push_back(glm::ivec3{ P0, P1, P3 });
			Indices.push_back(glm::ivec3{ P3, P1, P2 });

		}
	}

}

GLuint LoadSphere(GLuint& NumVertices, GLuint& NumIndices)
{
	std::vector<Vertex> Vertices;
	std::vector<glm::ivec3> Triangles;
	GenerateSphereMesh(1000, Vertices, Triangles); // Sphere Resolution

	NumVertices = Vertices.size();
	NumIndices = Triangles.size() * 3;

	GLuint VertexBuffer;
	glGenBuffers(1, &VertexBuffer);
	glBindBuffer(GL_ARRAY_BUFFER, VertexBuffer);
	glBufferData(GL_ARRAY_BUFFER, Vertices.size() * sizeof(Vertex), Vertices.data(), GL_STATIC_DRAW);

	// (EBO - Buffer Object Element).
	GLuint ElementBuffer;
	glGenBuffers(1, &ElementBuffer);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ElementBuffer);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, NumIndices * sizeof(GLuint), Triangles.data(), GL_STATIC_DRAW); // Number in Bytes within the triangle array.

	GLuint VAO;
	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);

	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glEnableVertexAttribArray(2);
	glEnableVertexAttribArray(3);

	glBindBuffer(GL_ARRAY_BUFFER, VertexBuffer);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ElementBuffer);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_TRUE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, Normal)));
	glVertexAttribPointer(2, 3, GL_FLOAT, GL_TRUE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, Color)));
	glVertexAttribPointer(3, 2, GL_FLOAT, GL_TRUE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, UV)));

	glBindVertexArray(0);

	return VAO;

}

class FlyCamera
{
public:

	float Speed = 4.0f;
	float Sensitivity = 0.1f;

	// Matrix View
	glm::vec3 Location{ 0.0f, 0.0f, 5.0f };
	glm::vec3 Direction{ 0.0f, 0.0f, -1.0f };
	glm::vec3 Up{ 0.0f, 1.0f, 0.0f };

	// Projection Matrix
	float FieldOfView = glm::radians(45.0f);
	float AspectRatio = Width / Height;
	float Near = 0.01f;
	float Far = 1000.0f;

	// Returns only the view matrix
	glm::mat4 GetView() const
	{
		return glm::lookAt(Location, Location + Direction, Up);
	}

	glm::mat4 GetViewProjection() const
	{
		glm::mat4 Projection = glm::perspective(FieldOfView, AspectRatio, Near, Far);
		return Projection * GetView();
	}

	void MoveForward(float Amount)
	{
		Location += glm::normalize(Direction) * Amount * Speed;
	}

	void MoveRight(float Amount)
	{
		glm::vec3 Right = glm::normalize(glm::cross(Direction, Up));
		Location += Right * Amount * Speed;
	}

	void Look(float Yaw, float Pitch)
	{
		Yaw *= Sensitivity;
		Pitch *= Sensitivity;

		const glm::vec3 Right = glm::normalize(glm::cross(Direction, Up));
		const glm::mat4 I = glm::identity<glm::mat4>();

		glm::mat4 YawRotation = glm::rotate(I, glm::radians(Yaw), Up);
		glm::mat4 PitchRotation = glm::rotate(I, glm::radians(Pitch), Right);

		Direction = YawRotation * PitchRotation * glm::vec4{ Direction, 0.0f };

	}

};

FlyCamera Camera;
bool bEnableMouseMovement = false;
glm::vec2 PreviousCursor{ 0.0f, 0.0f };

void MouseButtonCallback(GLFWwindow* Window, int Button, int Action, int Modifiers)
{
	std::cout << "Button: " << Button << "Action: "
		<< "Modifiers: " << Modifiers << std::endl;

	if (Button == GLFW_MOUSE_BUTTON_LEFT)
	{
		if (Action == GLFW_PRESS)
		{
			glfwSetInputMode(Window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

			double X, Y;
			glfwGetCursorPos(Window, &X, &Y);

			PreviousCursor = glm::vec2{ X, Y };

			bEnableMouseMovement = true;

		}

		if (Action == GLFW_RELEASE)
		{
			glfwSetInputMode(Window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

			bEnableMouseMovement = false;

		}

	}

}

void MouseMotionCallback(GLFWwindow* Window, double X, double Y)
{
	if (bEnableMouseMovement)
	{
		// Delta Cursor
		glm::vec2 CurrentCursor{ X, Y };
		glm::vec2 DeltaCursor = CurrentCursor - PreviousCursor;

		// Calculate the rotation based on mouse movement
		float RotationSpeed = 0.5f;
		float DeltaYaw = -DeltaCursor.x * RotationSpeed;
		float DeltaPitch = -DeltaCursor.y * RotationSpeed;

		// Apply the rotation to the camera
		Camera.Look(DeltaYaw, DeltaPitch);

		PreviousCursor = CurrentCursor;
	}
}

void Resize(GLFWwindow* Window, int NewWidth, int NewHeight)
{
	Width = NewWidth;
	Height = NewHeight;

	Camera.AspectRatio = static_cast<float>(Width) / Height;
	glViewport(0, 0, Width, Height);
}

int main()
{
	// GLFW
	if (!glfwInit())
	{
		std::cout << "Error initializing GLFW" << std::endl;
		return 1;
	}

	glfwWindowHint(GLFW_DEPTH_BITS, 32);

	GLFWwindow* Window = glfwCreateWindow(Width, Height, "Earth", nullptr, nullptr);

	// GLFW
	if (!Window)
	{
		std::cout << "Error creating window" << std::endl;
		glfwTerminate();
		return 1;
	}

	glfwMakeContextCurrent(Window);

	// Enable or disable V-Sync
	glfwSwapInterval(0);

	// Callbacks in GLFW
	glfwSetMouseButtonCallback(Window, MouseButtonCallback);
	glfwSetCursorPosCallback(Window, MouseMotionCallback);
	glfwSetFramebufferSizeCallback(Window, Resize);

	if (glewInit() != GLEW_OK)
	{
		std::cout << "Error initializing GLEW" << std::endl;
		glfwTerminate();
		return 1;
	}

	GLint GLMajorVersion{ 0 };
	GLint GLMinorVersion{ 0 };
	glGetIntegerv(GL_MAJOR_VERSION, &GLMajorVersion);
	glGetIntegerv(GL_MINOR_VERSION, &GLMinorVersion);
	std::cout << "OpenGL Version: " << GLMajorVersion << "." << GLMinorVersion << std::endl;

	std::cout << "OpenGL Vendor   : " << glGetString(GL_VENDOR) << std::endl;
	std::cout << "OpenGL Renderer : " << glGetString(GL_RENDERER) << std::endl;
	std::cout << "OpenGL Version  : " << glGetString(GL_VERSION) << std::endl;
	std::cout << "GLSL Version    : " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;
	std::cout << "--------------------------------------------------------" << std::endl;

	Resize(Window, Width, Height);

	GLuint ProgramId = LoadShaders("../shaders/triangle_vertex.glsl", "../shaders/triangle_fragment.glsl");


	GLuint TextureId = LoadTexture("../textures/earth_2k.jpg");
	GLuint TextureId2 = LoadTexture("../textures/sun_2k.jpg");
	GLuint TextureId3 = LoadTexture("../textures/moon_2k.jpg");
	GLuint CloudTextureId = LoadTexture("../textures/earth_clouds_2K.jpg");

	// Returns the VAO
	GLuint QuadVAO = LoadGeometry();

	GLuint SphereNumVertices = 0;
	GLuint SphereNumIndices = 0;
	GLuint SphereVAO = LoadSphere(SphereNumVertices, SphereNumIndices);

	std::cout << "Number of vertices of the sphere: " << SphereNumVertices << std::endl;
	std::cout << "Number of sphere indices: " << SphereNumIndices << std::endl;

	// Model Matrix
	glm::mat4 I = glm::identity<glm::mat4>();
	glm::mat4 ModelMatrix = glm::rotate(I, glm::radians(90.0f), glm::vec3{ 1.0f, 0.0f, 0.0f }); // Earth
	glm::mat4 ModelMatrix2 = glm::rotate(I, glm::radians(90.0f), glm::vec3{ 1.0f, 0.0f, 0.0f }); // Sun
	glm::mat4 ModelMatrix3 = glm::rotate(I, glm::radians(90.0f), glm::vec3{ 1.0f, 0.5f, 0.0f }); // Moon

	// Window background
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	// Save the time of the previous frame
	double PreviousTime = glfwGetTime();

	// Backface culling
	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);

	// Z-Buffer
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);

	// Light
	DirectionalLight Light;
	Light.Direction = glm::vec3{ 0.0f, 0.0f, -1.0f };
	Light.Intensity = 0.8f;

	// Define sun's initial position and rotation parameters
	glm::vec3 sunPosition(20.0f, 20.0f, 0.0f); // Position the sun at a distance from the Earth
	glm::vec3 moonPosition(3.0f, 3.0f, 0.0f);
	float sunRotationSpeed = 0.1f; // Adjust the speed of rotation
	float moonRotationSpeed = 2.0f;

	while (!glfwWindowShouldClose(Window))
	{

		double CurrentTime = glfwGetTime();
		double DeltaTime = CurrentTime - PreviousTime;
		if (DeltaTime > 0.0)
		{
			PreviousTime = CurrentTime;
		}

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		// Shader
		/*Earth_START*/
		glUseProgram(ProgramId);

		glm::mat4 NormalMatrix = glm::inverse(glm::transpose(Camera.GetView() * ModelMatrix));
		glm::mat4 ViewProjectionMatrix = Camera.GetViewProjection();
		glm::mat4 ModelViewProjection = ViewProjectionMatrix * ModelMatrix;

		GLint TimeLoc = glGetUniformLocation(ProgramId, "Time");
		glUniform1f(TimeLoc, CurrentTime);

		GLint ModelViewProjectionLoc = glGetUniformLocation(ProgramId, "ModelViewProjection");
		glUniformMatrix4fv(ModelViewProjectionLoc, 1, GL_FALSE, glm::value_ptr(ModelViewProjection));

		GLint NormalMatrixLoc = glGetUniformLocation(ProgramId, "NormalMatrix");
		glUniformMatrix4fv(NormalMatrixLoc, 1, GL_FALSE, glm::value_ptr(NormalMatrix));

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, TextureId);

		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, CloudTextureId);

		GLint TextureSamplerLoc = glGetUniformLocation(ProgramId, "TextureSampler");
		glUniform1i(TextureSamplerLoc, 0);

		GLint CloudTextureLoc = glGetUniformLocation(ProgramId, "CloudTexture");
		glUniform1i(CloudTextureLoc, 1);

		GLint LightDirectionLoc = glGetUniformLocation(ProgramId, "LightDirection");
		glUniform3fv(LightDirectionLoc, 1, glm::value_ptr(Camera.GetView() * glm::vec4{ Light.Direction, 0.0f }));

		GLint LightIntensityLoc = glGetUniformLocation(ProgramId, "LightIntensity");
		glUniform1f(LightIntensityLoc, Light.Intensity);

		glBindVertexArray(SphereVAO);

		glPointSize(10.0f);
		glLineWidth(10.0f);
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		glDrawElements(GL_TRIANGLES, SphereNumIndices, GL_UNSIGNED_INT, nullptr);

		glBindVertexArray(0);

		glUseProgram(0);
		/*Earth_END*/

		/*Sun_START*/

		// Calculate the sun's new position for rotation
		float time = glfwGetTime();
		float sunX = cos(sunRotationSpeed * time) * sunPosition.x; // Adjust rotation radius as needed
		float sunY = sin(sunRotationSpeed * time) * sunPosition.y; // Adjust rotation radius as needed

		// Update sun's position
		glm::vec3 newSunPosition(sunX, sunY, sunPosition.z);
		glm::vec3 newLightPosition(-sunX, -sunPosition.z, -sunY);
		glm::mat4 _ModelMatrix2 = glm::translate(ModelMatrix2, newSunPosition);

		// Update the light direction based on the sun's position
		Light.Direction = glm::normalize(newLightPosition);
		
		glUseProgram(ProgramId);

		glm::mat4 NormalMatrix2 = glm::inverse(glm::transpose(Camera.GetView() * _ModelMatrix2));
		glm::mat4 ViewProjectionMatrix2 = Camera.GetViewProjection();
		glm::mat4 ModelViewProjection2 = ViewProjectionMatrix2 * _ModelMatrix2;

		GLint TimeLoc2 = glGetUniformLocation(ProgramId, "Time");
		glUniform1f(TimeLoc2, CurrentTime);

		GLint ModelViewProjectionLoc2 = glGetUniformLocation(ProgramId, "ModelViewProjection");
		glUniformMatrix4fv(ModelViewProjectionLoc2, 1, GL_FALSE, glm::value_ptr(ModelViewProjection2));

		GLint NormalMatrixLoc2 = glGetUniformLocation(ProgramId, "NormalMatrix");
		glUniformMatrix4fv(NormalMatrixLoc2, 1, GL_FALSE, glm::value_ptr(NormalMatrix2));

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, TextureId2);

		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, CloudTextureId);

		GLint TextureSamplerLoc2 = glGetUniformLocation(ProgramId, "TextureSampler");
		glUniform1i(TextureSamplerLoc2, 0);

		GLint CloudTextureLoc2 = glGetUniformLocation(ProgramId, "CloudTexture");
		glUniform1i(CloudTextureLoc2, 1);

		GLint LightDirectionLoc2 = glGetUniformLocation(ProgramId, "LightDirection");
		glUniform3fv(LightDirectionLoc2, 1, glm::value_ptr(Camera.GetView() * glm::vec4{ Light.Direction, 0.0f }));

		GLint LightIntensityLoc2 = glGetUniformLocation(ProgramId, "LightIntensity");
		glUniform1f(LightIntensityLoc2, 1);

		glBindVertexArray(SphereVAO);

		glPointSize(10.0f);
		glLineWidth(10.0f);
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		glDrawElements(GL_TRIANGLES, SphereNumIndices, GL_UNSIGNED_INT, nullptr);

		glBindVertexArray(0);

		glUseProgram(0);
		/*Sun_END*/

		/*Moon_START*/

		// Calculate the moon's new position for rotation
		time = glfwGetTime();
		float moonX = cos(moonRotationSpeed * time) * moonPosition.x; // Adjust rotation radius as needed
		float moonY = sin(moonRotationSpeed * time) * moonPosition.y; // Adjust rotation radius as needed

		// Update moon's position
		glm::vec3 newMoonPosition(moonX, moonY, moonPosition.z);
		glm::mat4 _ModelMatrix3 = glm::translate(ModelMatrix3, newMoonPosition);
		_ModelMatrix3 = glm::scale(_ModelMatrix3, glm::vec3{ 0.3f, 0.3f, 0.3f });

		glUseProgram(ProgramId);

		glm::mat4 NormalMatrix3 = glm::inverse(glm::transpose(Camera.GetView() * _ModelMatrix3));
		glm::mat4 ViewProjectionMatrix3 = Camera.GetViewProjection();
		glm::mat4 ModelViewProjection3 = ViewProjectionMatrix3 * _ModelMatrix3;

		GLint TimeLoc3 = glGetUniformLocation(ProgramId, "Time");
		glUniform1f(TimeLoc3, CurrentTime);

		GLint ModelViewProjectionLoc3 = glGetUniformLocation(ProgramId, "ModelViewProjection");
		glUniformMatrix4fv(ModelViewProjectionLoc3, 1, GL_FALSE, glm::value_ptr(ModelViewProjection3));

		GLint NormalMatrixLoc3 = glGetUniformLocation(ProgramId, "NormalMatrix");
		glUniformMatrix4fv(NormalMatrixLoc3, 1, GL_FALSE, glm::value_ptr(NormalMatrix3));

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, TextureId3);

		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, CloudTextureId);

		GLint TextureSamplerLoc3 = glGetUniformLocation(ProgramId, "TextureSampler");
		glUniform1i(TextureSamplerLoc3, 0);

		GLint CloudTextureLoc3 = glGetUniformLocation(ProgramId, "CloudTexture");
		glUniform1i(CloudTextureLoc3, 1);

		GLint LightDirectionLoc3 = glGetUniformLocation(ProgramId, "LightDirection");
		glUniform3fv(LightDirectionLoc3, 1, glm::value_ptr(Camera.GetView()* glm::vec4{ Light.Direction, 0.0f }));

		GLint LightIntensityLoc3 = glGetUniformLocation(ProgramId, "LightIntensity");
		glUniform1f(LightIntensityLoc3, Light.Intensity);

		glBindVertexArray(SphereVAO);

		glPointSize(10.0f);
		glLineWidth(10.0f);
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		glDrawElements(GL_TRIANGLES, SphereNumIndices, GL_UNSIGNED_INT, nullptr);

		glBindVertexArray(0);

		glUseProgram(0);
		/*Moon_END*/

		glfwPollEvents();

		glfwSwapBuffers(Window);

		if (glfwGetKey(Window, GLFW_KEY_W) == GLFW_PRESS)
		{
			Camera.MoveForward(1.0f * DeltaTime);
		}

		if (glfwGetKey(Window, GLFW_KEY_S) == GLFW_PRESS)
		{
			Camera.MoveForward(-1.0f * DeltaTime);
		}

		if (glfwGetKey(Window, GLFW_KEY_A) == GLFW_PRESS)
		{
			Camera.MoveRight(-1.0f * DeltaTime);
		}

		if (glfwGetKey(Window, GLFW_KEY_D) == GLFW_PRESS)
		{
			Camera.MoveRight(1.0f * DeltaTime);
		}

	}

	glDeleteVertexArrays(1, &QuadVAO);

	glfwTerminate();
	exit(EXIT_SUCCESS);

	std::cout << std::endl;

	// system("PAUSE");
	return 0;

}
