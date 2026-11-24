#include <iostream>
#define _USE_MATH_DEFINES
#include <glad.h>
#include <glfw3.h>
#include <conio.h> 
#include <cstdlib> 
#include <math.h>
#include <cmath>
#include <stdio.h>
#include <stdlib.h>
#include <fstream>
#include <string.h>
#include <string>
#include "stb_image.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <ft2build.h>
#include FT_FREETYPE_H  
#include <vector>
#include <map>
using namespace std;
using namespace glm;
unsigned int createShaderPrg(const char* vertexShaderS, const char* fragmentShaderS);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
unsigned int loadTexture(const char* path);
void processInput(GLFWwindow* window);
const char* vertexShaderSource = "#version 330 core\n"
"layout(location = 0) in vec2 vertex; \n"
"out vec2 TexCoords;\n"
"uniform mat4 view;\n"
"uniform mat4 model;\n"
"void main()\n"
"{\n"
"gl_Position = view * vec4(vertex.xyz, 1.0);\n"
"TexCoords = vertex.xy;\n"
"}\n";
const char* fragmentShaderSource = "#version 330 core\n"
"uniform sampler2D texture1;\n"
"in vec2 TexCoords;\n"
"out vec4 FragColor;\n"
"void main()\n"
"{\n"
"	FragColor=vec4(texture(texture1, TexCoords), 1.0);\n"
"}\0";
unsigned int shaderProgram,viewLoc,modelLoc,projectionLoc;
float scr_width = 800, scr_height = 600,characterX=0,characterY=0,viewDistance=5,currentFrame=0,lastFrame=0,deltaTime=0;
GLenum const fmtDiffuse[] = { GL_RED, GL_RG, GL_SRGB, GL_SRGB_ALPHA };
GLenum const fmtSpecular[] = { GL_RED, GL_RG, GL_RGB, GL_RGBA};
mat4 projection,view;
class object2D
{
public:
	float x, y, width, height,depth	;
	string texturePath;
	unsigned int texture;
	mat4 model;
	object2D(float x, float y, float width, float height, float depth, const string texturePath)
	{
		this->x = x;
		this->y = y;
		this->width = width;
		this->height = height;
		this->depth = depth;
		this->texturePath = texturePath;
		this->texture = loadTexture(texturePath.c_str());
		model = mat4(1.0);
		model = translate(model, glm::vec3(x,y,depth));
		model = scale(model, vec3(width,height,1.0));
	}
	void renderObject()
	{
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, 6);
	}
};
class room
{
public:
	float height, width;
	vector<object2D> objects;
	room(float height, float width)
	{
		this->height = height;
		this->width = width;
	}

	room(float height, float width, vector<object2D> objects)
	{
		this->height = height;
		this->width = width;
		this->objects = objects;
	}
	void addObject(object2D obj)
	{
		objects.push_back(obj);
	}
	void renderRoom()
	{
		for (int i = 0; i < objects.size(); i++)
		{
			objects[i].renderObject();
		}
	}
};
int main()
{
	glfwInit();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
	GLFWwindow* window = glfwCreateWindow(scr_width, scr_height, "GameRenderEngine1", NULL, NULL);
	if (window == NULL)
	{
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
	glfwSetCursorPosCallback(window, mouse_callback);
	glfwSetScrollCallback(window, scroll_callback);
	glfwSetMouseButtonCallback(window, mouse_button_callback);
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	glfwWindowHint(GLFW_SAMPLES, 4);
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		std::cout << "Failed to initialize GLAD" << std::endl;
		return -1;
	}
	shaderProgram = createShaderPrg(vertexShaderSource, fragmentShaderSource);
	float vertices[] =
	{
		1.0,1.0,
		0.0,0.0,
		1.0,0.0,
		0.0,1.0,
		1.0,1.0,
		0.0,0.0
	};

	unsigned int VBO, VAO;
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glActiveTexture(GL_TEXTURE0);

	viewLoc = glGetUniformLocation(shaderProgram, "view");
	modelLoc = glGetUniformLocation(shaderProgram, "model");
	projectionLoc = glGetUniformLocation(shaderProgram, "projection");

	projection= glm::ortho(0.0f, scr_height, 0.0f, scr_width);
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

	view = mat4(1);
	view = glm::translate(view, vec3(characterX, characterY, viewDistance));

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_MULTISAMPLE);

	room room1(100, 100);
	room1.addObject(object2D(1, 1, 3, 3, 0.1, "InfinityFires.png"));

	while(!glfwWindowShouldClose(window))
	{
		currentFrame = static_cast<float>(glfwGetTime());
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;
		processInput(window);

		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
		room1.renderRoom();

		glfwSwapBuffers(window);
		glfwPollEvents();
	}
	glDeleteVertexArrays(1, &VAO);
	glDeleteBuffers(1, &VBO);
	glDeleteProgram(shaderProgram);
	glfwTerminate();
	return 0;
}
unsigned int createShaderPrg(const char* vertexShaderS, const char* fragmentShaderS)
{
	unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShader, 1, &vertexShaderS, NULL);
	glCompileShader(vertexShader);
	int success;
	char infoLog[512];
	glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
		std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
	}
	unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShader, 1, &fragmentShaderS, NULL);
	glCompileShader(fragmentShader);
	glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
		std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
	}
	unsigned int shaderProgramm;
	shaderProgramm = glCreateProgram();
	glAttachShader(shaderProgramm, vertexShader);
	glAttachShader(shaderProgramm, fragmentShader);
	glLinkProgram(shaderProgramm);
	glGetProgramiv(shaderProgramm, GL_LINK_STATUS, &success);
	if (!success) {
		glGetProgramInfoLog(shaderProgramm, 512, NULL, infoLog);
		std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
	}
	return shaderProgramm;
}
void processInput(GLFWwindow* window)
{
	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
	{
		glfwSetWindowShouldClose(window, true);
	}
	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
	{
		characterY += 1 * deltaTime;
	}
	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
	{
		characterY -= 1 * deltaTime;
	}
	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
	{
		characterX -= 1 * deltaTime;
	}
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
	{
		characterX += 1 * deltaTime;
	}
}
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	scr_width = width;
	scr_height = height;
	projection = glm::ortho(0.0f, scr_height, 0.0f, scr_width);
	glViewport(0, 0, width, height);
}
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
}
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
	viewDistance += (float)yoffset;
}
unsigned int loadTexture(const char* path)
{
	unsigned int textureLoc;
	glGenTextures(1, &textureLoc);
	glBindTexture(GL_TEXTURE_2D, textureLoc);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	int width, height, nrChannels;
	unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 0);
	if (data)
	{
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, fmtDiffuse[nrChannels - 1], width, height, 0, fmtSpecular[nrChannels - 1], GL_UNSIGNED_BYTE, data);
		glGenerateMipmap(GL_TEXTURE_2D);
	}
	return textureLoc;
}