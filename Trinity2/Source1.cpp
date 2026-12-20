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
unsigned int getTexture(string texturePath);
unsigned int worldFileEnd;
void save();
void tick();
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
void processInput(GLFWwindow* window);
void updateProjection();
void updateView();
void character_callback(GLFWwindow* window, unsigned int codepoint);
void RenderText(std::string text, float x, float y, float scale, glm::vec3 color);
void COMMAND(std::string input);
void transition();
struct Character {
	unsigned int TextureID;  // ID handle of the glyph texture
	glm::ivec2   Size;       // Size of glyph
	glm::ivec2   Bearing;    // Offset from baseline to left/top of glyph
	unsigned int Advance;    // Offset to advance to next glyph
};
std::map<char, Character> Characters;
const char* frameBufferVertexShaderSource = "#version 330 core\n"
"layout(location = 0) in vec2 aPos;\n"
"layout(location = 1) in vec2 aTexCoords;\n"

"out vec2 TexCoords;\n"

"void main()\n"
"{\n"
"gl_Position = vec4(aPos.x, aPos.y, 0.0, 1.0);\n"
"TexCoords = aTexCoords;\n"
"}\0";
const char* frameBufferFragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"in vec2 TexCoords;\n"
"uniform sampler2D frameBufferTexture;\n"
"uniform float fade;\n"
"void main()\n"
"{\n"
"vec4 tex= texture(frameBufferTexture, TexCoords);\n"
"tex.r = tex.r * fade;\n"
"tex.g = tex.g * fade;\n"
"tex.b = tex.b * fade;\n"
"FragColor = tex;\n"
"}\0";
const char* textVertexShaderSource =
"#version 330 core\n"
"layout(location = 0) in vec4 vertex; \n"
"out vec2 TexCoords;\n"
"uniform mat4 projection;\n"
"void main()\n"
"{\n"
"gl_Position = projection * vec4(vertex.xy, 1.0, 1.0);\n"
"TexCoords = vertex.zw;\n"
"}\n";
const char* textFragmentShaderSource =
"#version 330 core\n"
"in vec2 TexCoords;\n"
"out vec4 color;\n"
"uniform sampler2D text;\n"
"uniform vec3 textColor;\n"
"void main()\n"
"{\n"
"vec4 sampled = vec4(1.0, 1.0, 1.0, texture(text, TexCoords).r);\n"
"color = vec4(textColor, 1.0) * sampled;\n"
"}\n";
const char* vertexShaderSource = "#version 330 core\n"
"layout(location = 0) in vec2 vertex; \n"
"layout(location = 1) in vec2 texCoord;\n"
"out vec2 TexCoords;\n"
"uniform mat4 view;\n"
"uniform mat4 model;\n"
"uniform mat4 projection;\n"
"void main()\n"
"{\n"
"	gl_Position = projection * view * model*vec4(vertex, 0.0, 1.0);\n"
"	TexCoords = texCoord;\n"
"}\0";
const char* fragmentShaderSource = "#version 330 core\n"
"uniform sampler2D texture1;\n"
"in vec2 TexCoords;\n"
"out vec4 FragColor;\n"
"void main()\n"
"{\n"
"	FragColor=texture(texture1, TexCoords);\n"
"}\0";
unsigned int fadeLoc,frameBufferProgram,shaderProgram,viewLoc,modelLoc,projectionLoc,textureLoc,textColourLoc,textProjectionLoc,textShaderProgram;
float characterSpeed=1,scr_width = 800, scr_height = 800, cameraX = 0, cameraY = 0, viewDistance = 5, currentFrame = 0, lastFrame = 0, deltaTime = 0;
GLenum const fmtSpecular[] = {GL_RED, GL_RG, GL_RGB, GL_RGBA};
const GLenum internalFormats[] = { GL_R8, GL_RG8, GL_SRGB8, GL_SRGB8_ALPHA8 };
mat4 projection,view;
bool debugScreenVisible = false,transitionFlag=false,cameraLock=false,commandLineOpen=false;
string commandLineInput = "",currentFile="NULL";
std::fstream worldFile;
unsigned int previousCodePoint = 0;
float transitionTime = 0;
bool transition2 = false;
class cooldown
{
public:
	static vector<cooldown*> cooldowns,doneCooldowns;
	double max;
	double current;
	bool done;
	cooldown(double n)
	{
		max = n;
		current = n;
		done = true;
		doneCooldowns.push_back(this);
	}
	static void updateCooldowns()
	{
		for(int i = 0; i < cooldowns.size(); i++)
		{
			cooldowns[i]->current+=deltaTime;
			if (cooldowns[i]->current >= cooldowns[i]->max)
			{
				cooldowns[i]->done = true;
				doneCooldowns.push_back(cooldowns[i]);
				cooldowns.erase(cooldowns.begin() + i);
				i--;
			}
		}
	}
	void resetCooldown()
	{
		current = 0;
		for (int i = 0; i < doneCooldowns.size(); i++)
		{
			if (doneCooldowns[i] == this)
			{
				cooldowns.push_back(this);
				doneCooldowns.erase(doneCooldowns.begin() + i);
				break;
			}
		}
		done = false;
	}
	void resetCooldown(int x)
	{
		current = x;
		for (int i = 0; i < doneCooldowns.size(); i++)
		{
			if (doneCooldowns[i] == this)
			{
				cooldowns.push_back(this);
				doneCooldowns.erase(doneCooldowns.begin() + i);
				break;
			}
		}
		done = false;
	}
};
vector<cooldown*> cooldown::cooldowns = {};
vector<cooldown*> cooldown::doneCooldowns = {};
cooldown characterSwapCooldown(0.5);
cooldown inputCooldown(0.1);
cooldown debugScreenCooldown(0.2);
cooldown cameraLockCooldown(0.2);
cooldown commandLineCooldown(0.2);
class object2D
{
public:
	float x, y, width, height,depth,bounds[4];
	string texturePath;
	unsigned int texture;
	mat4 model;
	object2D()
	{
		worldFile.read((char*)&x, sizeof(float));
		worldFile.read((char*)&y, sizeof(float));
		worldFile.read((char*)&width, sizeof(float));
		worldFile.read((char*)&height, sizeof(float));
		worldFile.read((char*)&depth, sizeof(float));
		worldFile.read((char*)&texturePath, sizeof(char) * texturePath.size());
		this->texture = getTexture(texturePath);
		model = translate(mat4(1.0f), glm::vec3(x, y, depth));
		model = scale(model, vec3(width, height, 1.0f));
		bounds[0] = x + 0.5 * width;
		bounds[1] = x - 0.5 * width;
		bounds[2] = y + 0.5 * height;
		bounds[3] = y - 0.5 * height;
	}
	object2D(float x, float y, float width, float height, float depth, const string texturePath)
	{
		this->x = x;
		this->y = y;
		this->width = width;
		this->height = height;
		this->depth = depth;
		this->texturePath = texturePath;
		this->texture = getTexture(texturePath);
		model = translate(mat4(1.0f), glm::vec3(x, y, depth));
		model = scale(model, vec3(width, height, 1.0f));
		bounds[0] = x + 0.5 * width;
		bounds[1] = x - 0.5 * width;
		bounds[2] = y + 0.5 * height;
		bounds[3] = y - 0.5 * height;
	}
	void renderObject()
	{
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, 6);
	}
	void save()
	{
		worldFile.write((char*)&x, sizeof(float));
		worldFile.write((char*)&y, sizeof(float));
		worldFile.write((char*)&width, sizeof(float));
		worldFile.write((char*)&height, sizeof(float));
		worldFile.write((char*)&depth, sizeof(float));
		worldFile.write((char*)&texturePath, sizeof(char)*texturePath.size());
	}
};
class collisionBox
{
public:
	static unsigned int texture;
	float x, y, width, height, bounds[4];
	mat4 model;
	collisionBox()
	{
		worldFile.read((char*)&x, sizeof(float));
		worldFile.read((char*)&y, sizeof(float));
		worldFile.read((char*)&width, sizeof(float));
		worldFile.read((char*)&height, sizeof(float));
		model = translate(mat4(1.0f), glm::vec3(x, y, 2));
		model = scale(model, vec3(width, height, 1.0f));
		bounds[0] = x + 0.5 * width;
		bounds[1] = x - 0.5 * width;
		bounds[2] = y + 0.5 * height;
		bounds[3] = y - 0.5 * height;
	}
	collisionBox(float x, float y, float width, float height)
	{
		this->x = x;
		this->y = y;
		this->width = width;
		this->height = height;
		model = translate(mat4(1.0f), glm::vec3(x, y, 2));
		model = scale(model, vec3(width, height, 1.0f));
		bounds[0] = x + 0.5 * width;
		bounds[1] = x - 0.5 * width;
		bounds[2] = y + 0.5 * height;
		bounds[3] = y - 0.5 * height;
	}
	void renderObject()
	{
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, 6);
	}
	void save()
	{
		worldFile.write((char*)&x, sizeof(float));
		worldFile.write((char*)&y, sizeof(float));
		worldFile.write((char*)&width, sizeof(float));
		worldFile.write((char*)&height, sizeof(float));
	}
};
unsigned int collisionBox::texture = NULL;
class character
{
public:
	int characterNumber;
	static int totalCharacters;
	string characterName;
	static int currentCharacter;
	float x, y, z, width, height, timeWalking, bounds[4], stride;
	string texturePath;
	unsigned int textures[12];
	unsigned int currentTexture;
	mat4 model;
	int curDir,frame;
	bool isWalking;
	character()
	{
		worldFile.read((char*)&x, sizeof(float));
		worldFile.read((char*)&y, sizeof(float));
		worldFile.read((char*)&width, sizeof(float));
		worldFile.read((char*)&height, sizeof(float));
		worldFile.read((char*)&stride, sizeof(float));
		worldFile.read((char*)&texturePath, sizeof(char) * texturePath.size());
		worldFile.read((char*)&characterName, sizeof(char) * characterName.size());
		this->textures[0] = getTexture(texturePath + "_up_right.png");
		this->textures[1] = getTexture(texturePath + "_up.png");
		this->textures[2] = getTexture(texturePath + "_up_left.png");
		this->textures[3] = getTexture(texturePath + "_down_right.png");
		this->textures[4] = getTexture(texturePath + "_down.png");
		this->textures[5] = getTexture(texturePath + "_down_left.png");
		this->textures[6] = getTexture(texturePath + "_left_right.png");
		this->textures[7] = getTexture(texturePath + "_left.png");
		this->textures[8] = getTexture(texturePath + "_left_left.png");
		this->textures[9] = getTexture(texturePath + "_right_right.png");
		this->textures[10] = getTexture(texturePath + "_right.png");
		this->textures[11] = getTexture(texturePath + "_right_left.png");
		z = y/100 + x / 10000;
		model = translate(mat4(1.0f), glm::vec3(x, y, z));
		model = scale(model, vec3(width, height, 1.0f));
		timeWalking = 0;
		curDir = 0;
		frame = 1;
		isWalking = false;
		currentTexture = textures[(curDir * 3) + (frame == 3 ? 1 : frame)];
		bounds[0] = x + 0.5 * width;
		bounds[1] = x - 0.5 * width;
		bounds[2] = y + 0.5 * height;
		bounds[3] = y - 0.5 * height;
		stride = 1.5 * width;
		characterNumber = ++totalCharacters;
	}
	character(float x, float y, float width, float height, const string texturePath, const string characterName)
	{
		this->x = x;
		this->y = y;
		this->width = width;
		this->height = height;
		this->texturePath = texturePath;
		this->characterName = characterName;
		this->textures[0] = getTexture(texturePath + "_up_right.png");
		this->textures[1] = getTexture(texturePath + "_up.png");
		this->textures[2] = getTexture(texturePath + "_up_left.png");
		this->textures[3] = getTexture(texturePath + "_down_right.png");
		this->textures[4] = getTexture(texturePath + "_down.png");
		this->textures[5] = getTexture(texturePath + "_down_left.png");
		this->textures[6] = getTexture(texturePath + "_left_right.png");
		this->textures[7] = getTexture(texturePath + "_left.png");
		this->textures[8] = getTexture(texturePath + "_left_left.png");
		this->textures[9] = getTexture(texturePath + "_right_right.png");
		this->textures[10] = getTexture(texturePath + "_right.png");
		this->textures[11] = getTexture(texturePath + "_right_left.png");
		z = y/100 + x / 10000;
		model = translate(mat4(1.0f), glm::vec3(x, y, z));
		model = scale(model, vec3(width, height, 1.0f));
		timeWalking = 0;
		curDir = 0;
		frame = 1;
		isWalking = false;
		currentTexture = textures[(curDir * 3) + (frame == 3 ? 1 : frame)];
		bounds[0] = x + 0.5 * width;
		bounds[1] = x - 0.5 * width;
		bounds[2] = y + 0.5 * height;
		bounds[3] = y - 0.5 * height;
		stride = 1.5 * width;
		characterNumber = ++totalCharacters;
	}
	character(float x, float y, float width, float height,float stride, const string texturePath, const string characterName)
	{
		this->x = x;
		this->y = y;
		this->width = width;
		this->height = height;
		this->stride = stride;
		this->texturePath = texturePath;
		this->characterName = characterName;
		this->textures[0] = getTexture(texturePath + "_up_right.png");
		this->textures[1] = getTexture(texturePath + "_up.png");
		this->textures[2] = getTexture(texturePath + "_up_left.png");
		this->textures[3] = getTexture(texturePath + "_down_right.png");
		this->textures[4] = getTexture(texturePath + "_down.png");
		this->textures[5] = getTexture(texturePath + "_down_left.png");
		this->textures[6] = getTexture(texturePath + "_left_right.png");
		this->textures[7] = getTexture(texturePath + "_left.png");
		this->textures[8] = getTexture(texturePath + "_left_left.png");
		this->textures[9] = getTexture(texturePath + "_right_right.png");
		this->textures[10] = getTexture(texturePath + "_right.png");
		this->textures[11] = getTexture(texturePath + "_right_left.png");
		z = y / 100 + x / 10000;
		model = translate(mat4(1.0f), glm::vec3(x, y, z));
		model = scale(model, vec3(width, height, 1.0f));
		timeWalking = 0;
		curDir = 0;
		frame = 1;
		isWalking = false;
		currentTexture = textures[(curDir * 3) + (frame == 3 ? 1 : frame)];
		bounds[0] = x + 0.5 * width;
		bounds[1] = x - 0.5 * width;
		bounds[2] = y + 0.5 * height;
		bounds[3] = y - 0.5 * height;
		stride = 1.5 * width;
		characterNumber = ++totalCharacters;
	}
	void setModels()
	{
		z = y / 100 + x / 10000;
		model = translate(mat4(1.0f), glm::vec3(x, y, z));
		model = scale(model, vec3(width, height, 1.0f));
	}
	void updateCharacter(int dir)
	{
		if (dir == curDir)
		{
			if (timeWalking >1.0/(characterSpeed*4*cos(characterSpeed - 1.0)))
			{
				timeWalking = 0;
				frame++;
				if (frame > 3)
					frame = 0;
			}
			currentTexture = textures[(curDir * 3) + ((frame == 3)? 1 : frame)];
		}
		else if(dir>=0)
		{
			isWalking = true;
			curDir = dir;
			if (timeWalking >1.0/(characterSpeed*4*cos(characterSpeed-1.0)))
			{
				timeWalking = 0;
				frame++;
				if (frame > 3)
					frame = 0;
			}
			currentTexture = textures[(curDir * 3) + ((frame == 3) ? 1 : frame)];
		}
		else
		{
			isWalking = false;
			frame = 1;
			currentTexture = textures[(curDir * 3) + ((frame == 3) ? 1 : frame)];
		}
		bounds[0] = x + 0.5 * width;
		bounds[1] = x - 0.5 * width;
		bounds[2] = y + 0.5 * height;
		bounds[3] = y - 0.5 * height;
	}
	void renderObject()
	{
		glBindTexture(GL_TEXTURE_2D, currentTexture);
		glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
		glDrawArrays(GL_TRIANGLES, 0, 6);
	}
	void save()
	{
		worldFile.write((char*)&x, sizeof(float));
		worldFile.write((char*)&y, sizeof(float));
		worldFile.write((char*)&width, sizeof(float));
		worldFile.write((char*)&height, sizeof(float));
		worldFile.write((char*)&stride, sizeof(float));
		worldFile.write((char*)&texturePath, sizeof(char) * texturePath.size());
		worldFile.write((char*)&characterName, sizeof(char) * characterName.size());
	}
};
int character::totalCharacters = 0;
int character::currentCharacter = 0;
class roomTriggerBox
{
public:
	float x, y, width, height, bounds[4];
	int nextRoomNumber;
	glm::vec2 nextPosition;
	static roomTriggerBox* currentTriggerBox;
	mat4 model;
	roomTriggerBox()
	{
		worldFile.read((char*)&x, sizeof(float));
		worldFile.read((char*)&y, sizeof(float));
		worldFile.read((char*)&width, sizeof(float));
		worldFile.read((char*)&height, sizeof(float));
		worldFile.read((char*)&nextPosition, sizeof(glm::vec2));
		worldFile.read((char*)&nextRoomNumber, sizeof(int));
		model = translate(mat4(1.0f), glm::vec3(x, y, 2));
		model = scale(model, vec3(width, height, 1.0f));
		bounds[0] = x + 0.5 * width;
		bounds[1] = x - 0.5 * width;
		bounds[2] = y + 0.5 * height;
		bounds[3] = y - 0.5 * height;
	}
	roomTriggerBox(float x, float y, float width, float height, glm::vec2 nextPosition, int nextRoomNumber)
	{
		this->x = x;
		this->y = y;
		this->width = width;
		this->height = height;
		this->nextPosition = nextPosition;
		this->nextRoomNumber = nextRoomNumber;
		model = translate(mat4(1.0f), glm::vec3(x, y, 2));
		model = scale(model, vec3(width, height, 1.0f));
		bounds[0] = x + 0.5 * width;
		bounds[1] = x - 0.5 * width;
		bounds[2] = y + 0.5 * height;
		bounds[3] = y - 0.5 * height;
	}
	static void trigger(roomTriggerBox triggerBox)
	{
		currentTriggerBox = &triggerBox;
		transitionFlag = true;
		inputCooldown.resetCooldown(-0.7);
	}
	void save()
	{
		worldFile.write((char*)&x, sizeof(float));
		worldFile.write((char*)&y, sizeof(float));
		worldFile.write((char*)&width, sizeof(float));
		worldFile.write((char*)&height, sizeof(float));
		worldFile.write((char*)&nextPosition, sizeof(glm::vec2));
		worldFile.write((char*)&nextRoomNumber, sizeof(int));
	}
};
roomTriggerBox* roomTriggerBox::currentTriggerBox = NULL;
class room
{
public:
	static int totalRooms;
	int roomNumber;
	float height, width, characterBounds[4], cameraBounds[3], originX, originY;
	static int currentRoom;
	static vector<room> rooms;
	vector<object2D> objects;
	vector<character> characters;
	vector<collisionBox> collisionBoxes;
	vector<roomTriggerBox> triggerBoxes;
	room(float height, float width, float originX, float originY)
	{
		this->height = height;
		this->width = width;
		this->originX = originX;
		this->originY = originY;
		for (int i = 0;i < 4;i++)
			characterBounds[i] = 0;
		cameraBounds[1] = viewDistance / 2;
		cameraBounds[0] = width - viewDistance / 2;
		cameraBounds[2] = height - viewDistance / 2;
		roomNumber =++totalRooms;
		rooms.push_back(*this);
		objects = {};
		characters = {};
		collisionBoxes = {};
		triggerBoxes = {};
	}
	void addObject(object2D* obj)
	{
		objects.push_back(*obj);
	}
	void addObject(object2D* obj, bool isSolid)
	{
		if (isSolid)
		{
			collisionBox* collBox = new collisionBox(obj->x, obj->y, obj->width, obj->height);
			collisionBoxes.push_back(*collBox);
			delete collBox;
		}
		objects.push_back(*obj);
	}
	void addCharacter(character* charObj)
	{
		characters.push_back(*charObj);
	}
	void addCollisionBox(collisionBox* collBox)
	{
		collisionBoxes.push_back(*collBox);
	}
	void addTriggerBox(roomTriggerBox* triggerBox)
	{
		triggerBoxes.push_back(*triggerBox);
	}
	void renderRoom()
	{
		for (int i = 0; i < objects.size(); i++)
		{
			objects[i].renderObject();
		}
		for (int i = 0; i < characters.size(); i++)
		{
			characters[i].renderObject();	
		}
	}
	void renderCollisionBoxes()
	{
		for (int i = 0; i < collisionBoxes.size(); i++)
		{
			collisionBoxes[i].renderObject();
		}
	}
	void checkCollision(int dir)
	{
		character charObj = characters[character::currentCharacter];
		for (int i = 0; i < collisionBoxes.size(); i++)
		{
				if (charObj.bounds[0] > collisionBoxes[i].bounds[1] && charObj.bounds[1]<collisionBoxes[i].bounds[0] && charObj.bounds[2]>collisionBoxes[i].bounds[3] && charObj.bounds[3] < collisionBoxes[i].bounds[2])
				{
					if (dir== 1)
					{
						charObj.y = collisionBoxes[i].bounds[3] - 0.50000 * charObj.height;
					}
					else if (dir== 0)
					{
						charObj.y = collisionBoxes[i].bounds[2] + 0.50000 * charObj.height;
					}
					else if (dir == 2)
					{
						charObj.x = collisionBoxes[i].bounds[0] + 0.50000 * charObj.width;
					}
					else if (dir == 3)
					{
						charObj.x = collisionBoxes[i].bounds[1] - 0.50000 * charObj.width;
					}
				}
		}
		for (int i = 0; i < triggerBoxes.size(); i++)
		{
			if (charObj.bounds[0] > triggerBoxes[i].bounds[1] && charObj.bounds[1]<triggerBoxes[i].bounds[0] && charObj.bounds[2]>triggerBoxes[i].bounds[3] && charObj.bounds[3] < triggerBoxes[i].bounds[2])
			{
				roomTriggerBox::trigger(triggerBoxes[i]);
			}
		}
	}
	void changeCharacter()
	{
		character::currentCharacter++;
		if (character::currentCharacter >= characters.size())
		{
			character::currentCharacter = 0;
		}
		characterBounds[0] = width -  0.5 * characters[character::currentCharacter].width;
		characterBounds[1] = 0.5 * characters[character::currentCharacter].width;
		characterBounds[2] = height - 0.5 * characters[character::currentCharacter].height;
		characterBounds[3] = 0.5 * characters[character::currentCharacter].height;
	}
	void updateCameraBounds()
	{
		cameraBounds[1] = 0;
		cameraBounds[0] = width - viewDistance;
		cameraBounds[2] = height - viewDistance;
	}
	void updateCharacterRenderOrder()
	{
		for (int i = 0; i < characters.size(); i++)
		{
			for (int j = 0; j < characters.size() - 1; j++)
			{
				if (characters[j].z > characters[j + 1].z)
				{
					if (j == character::currentCharacter)
					{
						character::currentCharacter++;
					}
					else if (j + 1 == character::currentCharacter)
					{
						character::currentCharacter--;
					}
				std::swap(characters[j], characters[j + 1]);
				}
			}
		}
	}
	void save()
	{
		int size;
		worldFile.write((char*)&height, sizeof(float));
		worldFile.write((char*)&width, sizeof(float));
		worldFile.write((char*)&originX, sizeof(float));
		worldFile.write((char*)&originY, sizeof(float));
		size= objects.size();
		worldFile.write((char*)&size, sizeof(int));
		for (int i = 0; i < objects.size(); i++)
		{
			objects[i].save();
		}
		size = characters.size();
		worldFile.write((char*)&size, sizeof(int));
		for (int i = 0; i < characters.size(); i++)
		{
			characters[i].save();
		}
		size = collisionBoxes.size();
		worldFile.write((char*)&size, sizeof(int));
		for (int i = 0; i < collisionBoxes.size(); i++)
		{
			collisionBoxes[i].save();
		}
		size = triggerBoxes.size();
		worldFile.write((char*)&size, sizeof(int));
		for (int i = 0; i < triggerBoxes.size(); i++)
		{
			triggerBoxes[i].save();
		}
	}
	room()
	{
		objects = {};
		characters = {};
		collisionBoxes = {};
		triggerBoxes = {};
		int size;
		worldFile.read((char*)&height, sizeof(float));
		worldFile.read((char*)&width, sizeof(float));
		worldFile.read((char*)&originX, sizeof(float));
		worldFile.read((char*)&originY, sizeof(float));
		worldFile.read((char*)&size, sizeof(int));
		for (int i = 0; i <size; i++)
		{
			object2D *x = new object2D();
			this->addObject(x);
			delete x;
		}
		size = characters.size();
		worldFile.write((char*)&size, sizeof(int));
		for (int i = 0; i < characters.size(); i++)
		{ 
			character* x = new character;
			this->addCharacter(x);
			delete x;
		}
		size = collisionBoxes.size();
		worldFile.write((char*)&size, sizeof(int));
		for (int i = 0; i < collisionBoxes.size(); i++)
		{
			collisionBox* x = new collisionBox;
			this->addCollisionBox(x);
			delete x;
		}
		size = triggerBoxes.size();
		worldFile.write((char*)&size, sizeof(int));
		for (int i = 0; i < triggerBoxes.size(); i++)
		{
			roomTriggerBox* x = new roomTriggerBox();
			this->addTriggerBox(new roomTriggerBox());
			delete x;
		}
		character::currentCharacter = 0;
		for (int i = 0;i < 4;i++)
			characterBounds[i] = 0;
		cameraBounds[1] = viewDistance / 2;
		cameraBounds[0] = width - viewDistance / 2;
		cameraBounds[2] = height - viewDistance / 2;
		roomNumber = ++totalRooms;
		rooms.push_back(*this);
	}
};
int room::currentRoom = 0;
vector<room> room::rooms = {};
int room::totalRooms = 0;
int main()
{
	glfwInit();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
	GLFWwindow* window = glfwCreateWindow(scr_width, scr_height, "GameRender", NULL, NULL);
	if (window == NULL)
	{
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);
	glfwSetWindowAspectRatio(window, 1, 1);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
	glfwSetCursorPosCallback(window, mouse_callback);
	glfwSetScrollCallback(window, scroll_callback);
	glfwSetMouseButtonCallback(window, mouse_button_callback);
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	glfwWindowHint(GLFW_SAMPLES, 4);
	glfwSetCharCallback(window, character_callback);
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		std::cout << "Failed to initialize GLAD" << std::endl;
		return -1;
	}
	shaderProgram = createShaderPrg(vertexShaderSource, fragmentShaderSource);
	textShaderProgram = createShaderPrg(textVertexShaderSource, textFragmentShaderSource);
	frameBufferProgram = createShaderPrg(frameBufferVertexShaderSource, frameBufferFragmentShaderSource);
	glUseProgram(shaderProgram);
	float vertices[] =
	{
		-0.5f,-0.5f,0.0f, 0.0f,
		-0.5f,0.5f,0.0f, 1.0f,
		0.5f,0.5f, 1.0f, 1.0f, 
		0.5f,0.5f,1.0f, 1.0f, 
		0.5f,-0.5f,1.0f, 0.0f,
		-0.5f,-0.5f,0.0f, 0.0f,
	};
	float vertices2[] =
	{
		-1.0f,-1.0f,0.0f, 0.0f,
		-1.0f,1.0f,0.0f, 1.0f,
		1.0f,1.0f, 1.0f, 1.0f,
		1.0f,1.0f,1.0f, 1.0f,
		1.0f,-1.0f,1.0f, 0.0f,
		-1.0f,-1.0f,0.0f, 0.0f,
	};

	unsigned int VBO, VAO;
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glActiveTexture(GL_TEXTURE0);

	unsigned int VAOTEXT, VBOTEXT;
	glGenVertexArrays(1, &VAOTEXT);
	glGenBuffers(1, &VBOTEXT);
	glBindVertexArray(VAOTEXT);
	glBindBuffer(GL_ARRAY_BUFFER, VBOTEXT);
	glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);

	unsigned int frameBufferVAO, frameBufferVBO;
	glGenVertexArrays(1, &frameBufferVAO);
	glGenBuffers(1, &frameBufferVBO);
	glBindVertexArray(frameBufferVAO);
	glBindBuffer(GL_ARRAY_BUFFER, frameBufferVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices2), vertices2, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
	glBindVertexArray(0);

	glUseProgram(textShaderProgram);
	textColourLoc = glGetUniformLocation(textShaderProgram, "textColor");
	textProjectionLoc = glGetUniformLocation(textShaderProgram, "projection");
	glUniformMatrix4fv(textProjectionLoc, 1, GL_FALSE, glm::value_ptr(ortho(0.0f, 800.0f, 0.0f, 800.0f)));

	glUseProgram(frameBufferProgram);
	fadeLoc= glGetUniformLocation(frameBufferProgram, "fade");
	glUniform1f(fadeLoc, 1.0f);

	glUseProgram(shaderProgram);
	viewLoc = glGetUniformLocation(shaderProgram, "view");
	modelLoc = glGetUniformLocation(shaderProgram, "model");
	projectionLoc = glGetUniformLocation(shaderProgram, "projection");
	textureLoc = glGetUniformLocation(shaderProgram, "texture1");

	glUniform1i(textureLoc, 0);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_MULTISAMPLE);

	unsigned int framebuffer;
	glGenFramebuffers(1, &framebuffer);
	glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);

	unsigned int textureColorbuffer;
	glGenTextures(1, &textureColorbuffer);
	glBindTexture(GL_TEXTURE_2D, textureColorbuffer);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 800, 800, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textureColorbuffer, 0);

	unsigned int rbo;
	glGenRenderbuffers(1, &rbo);
	glBindRenderbuffer(GL_RENDERBUFFER, rbo);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, 800, 800);

	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;

	stbi_set_flip_vertically_on_load(true);

	FT_Library ft;
	if (FT_Init_FreeType(&ft))
	{
		std::cout << "ERROR::FREETYPE: Could not init FreeType Library" << std::endl;
		return -1;
	}

	FT_Face face;
	if (FT_New_Face(ft, "C:/Windows/Fonts/arial.ttf", 0, &face))
	{
		std::cout << "ERROR::FREETYPE: Failed to load font" << std::endl;
		return -1;
	}
	FT_Set_Pixel_Sizes(face, 0, 48);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // disable byte-alignment restriction

	for (unsigned char c = 0; c < 128; c++)
	{
		if (FT_Load_Char(face, c, FT_LOAD_RENDER))
		{
			std::cout << "ERROR::FREETYTPE: Failed to load Glyph" << std::endl;
			continue;
		}
		unsigned int texture;
		glGenTextures(1, &texture);
		glBindTexture(GL_TEXTURE_2D, texture);
		glTexImage2D(
			GL_TEXTURE_2D,
			0,
			GL_RED,
			face->glyph->bitmap.width,
			face->glyph->bitmap.rows,
			0,
			GL_RED,
			GL_UNSIGNED_BYTE,
			face->glyph->bitmap.buffer
		);
		// set texture options
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		// now store character for later use
		Character character = {
			texture,
			glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
			glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
			face->glyph->advance.x
		};
		Characters.insert(std::pair<char, Character>(c, character));
	}
	collisionBox::texture = getTexture("collisionBox.png");
	room room1(10, 10, 3, 3),room2(20,20, 5, 5);
	character christina(0, 0, 2, 3, "Christina", "Christina");
	character christina2(5, 5, 2, 3, "Christina","Christina2");
	roomTriggerBox testTriggerBox(10, 10, 1, 1, glm::vec2(8, 8), 1),testTriggerBox2(10, 10, 1, 1, glm::vec2(8, 8), 0);
	object2D door(10, 10, 1, 1, 1, "InfinityFires.png"), object1(0.5, 0.5, 1, 1, 1, "InfinityFires.png"),object2(5, 5, 2, 2, 0.5, "InfinityFires.png");
	room1.addObject(&object1);
	room1.addObject(&object2,true);
	room1.addCharacter(&christina);
	room::currentRoom = 0;
	cout << room::rooms[room::currentRoom].characters.size();
	room::rooms[room::currentRoom].changeCharacter();
	room1.addCharacter(&christina2);
	room1.addObject(&door);
	room2.addObject(&door);
	room2.addObject(&object2);
	room1.addTriggerBox(&testTriggerBox);
	room2.addTriggerBox(&testTriggerBox2);
	updateProjection();
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
	std::string m,n,o,p,q,currentCHARACTER,cameraLockStatus,codepointStatus;
	glBindBuffer(GL_ARRAY_BUFFER, VBOTEXT);
	while(!glfwWindowShouldClose(window))
	{
		currentFrame = static_cast<float>(glfwGetTime());
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;
		glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
		glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glEnable(GL_DEPTH_TEST);
		updateView();
		room::rooms[room::currentRoom].renderRoom();
		room::rooms[room::currentRoom].renderCollisionBoxes();
		if(debugScreenVisible)
		{
			glUseProgram(textShaderProgram);
			glBindVertexArray(VAOTEXT);
			m = "Character Position: (" + std::to_string(room::rooms[room::currentRoom].characters[character::currentCharacter].x) + "," + std::to_string(room::rooms[room::currentRoom].characters[character::currentCharacter].y) + ")";
			n = "Character Frame: " + std::to_string(room::rooms[room::currentRoom].characters[character::currentCharacter].frame) + " Direction: " + std::to_string(room::rooms[room::currentRoom].characters[character::currentCharacter].curDir) + " Walking: " + std::to_string(room::rooms[room::currentRoom].characters[character::currentCharacter].isWalking);
			o = "Camera Position: (" + std::to_string(cameraX) + "," + std::to_string(cameraY) + ")";
			p = "View Distance: " + std::to_string(viewDistance);
			q = "Room Characters:";
			for (int i = 0; i < room::rooms[room::currentRoom].characters.size(); i++)
			{
				q += " (" + std::to_string(room::rooms[room::currentRoom].characters[i].characterNumber) + "," + room::rooms[room::currentRoom].characters[i].characterName + ")";
			}
			currentCHARACTER = "Current Character: (" + std::to_string(room::rooms[room::currentRoom].characters[character::currentCharacter].characterNumber) + "," + room::rooms[room::currentRoom].characters[character::currentCharacter].characterName + ")"+" "+std::to_string(character::currentCharacter);
			cameraLockStatus = "Camera Lock: " + std::to_string(cameraLock);
			codepointStatus = "Codepoint: " + std::to_string(previousCodePoint);
			RenderText(m, 0.0, 775.0, 0.5, glm::vec3(1.0, 1.0, 1.0));
			RenderText(n, 0.0, 750.0, 0.5, glm::vec3(1.0, 1.0, 1.0));
			RenderText(o, 0.0, 725.0, 0.5, glm::vec3(1.0, 1.0, 1.0));
			RenderText(p, 0.0, 700.0, 0.5, glm::vec3(1.0, 1.0, 1.0));
			RenderText(q, 0.0, 675.0, 0.5, glm::vec3(1.0, 1.0, 1.0));
			RenderText(currentCHARACTER, 0.0, 650.0, 0.5, glm::vec3(1.0, 1.0, 1.0));
			RenderText(cameraLockStatus, 0.0, 625.0, 0.5, glm::vec3(1.0, 1.0, 1.0));
			RenderText(codepointStatus, 0.0, 600.0, 0.5, glm::vec3(1.0, 1.0, 1.0));
		}
		if (commandLineOpen)
		{
			glUseProgram(textShaderProgram);
			glBindVertexArray(VAOTEXT);
			RenderText(commandLineInput, 0.0, 25.0, 0.5, glm::vec3(1.0, 1.0, 1.0));
		}
		glUseProgram(frameBufferProgram);
		glBindVertexArray(frameBufferVAO);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);
		glDisable(GL_DEPTH_TEST);
		glBindTexture(GL_TEXTURE_2D, textureColorbuffer);
		glDrawArrays(GL_TRIANGLES, 0, 6);
		if (transitionFlag)
		{
			transition();
		}
		glfwSwapBuffers(window);
		glUseProgram(shaderProgram);
		glBindVertexArray(VAO);
		tick();
		processInput(window);
		glfwPollEvents();
		cooldown::updateCooldowns();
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
void updateProjection()
{
		room::rooms[room::currentRoom].updateCameraBounds();
		projection = glm::ortho(0.0f, viewDistance, 0.0f, viewDistance, 0.1f, 100.0f);
		glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
}
void processInput(GLFWwindow* window)
{
	if (inputCooldown.done)
	{
		if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		{
			glfwSetWindowShouldClose(window, true);
		}
		else if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS && commandLineCooldown.done)
		{
			commandLineOpen = !commandLineOpen;
			commandLineCooldown.resetCooldown();
		}
		if (commandLineOpen)
		{
			if(glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS)
			{
				commandLineOpen = false;
				COMMAND(commandLineInput);
				commandLineInput = "";
			}
		}
		else
		{
			if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS && glfwGetKey(window, GLFW_KEY_LEFT_ALT) == GLFW_PRESS && glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS && characterSwapCooldown.done)
			{
				room::rooms[room::currentRoom].changeCharacter();
				characterSwapCooldown.resetCooldown();
				inputCooldown.resetCooldown();
			}
			else if (glfwGetKey(window, GLFW_KEY_F3) == GLFW_PRESS && debugScreenCooldown.done)
			{
				debugScreenVisible = !debugScreenVisible;
				debugScreenCooldown.resetCooldown();
			}
			else if (glfwGetKey(window, GLFW_KEY_F4) == GLFW_PRESS && cameraLockCooldown.done)
			{
				cameraLock = !cameraLock;
				cameraLockCooldown.resetCooldown();
			}
			else
			{
				if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
					characterSpeed = 2;
				else
					characterSpeed = 1;
				int yMotion = ((glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) - (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS));
				int xMotion = ((glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) - (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS));
				if (abs(yMotion) + abs(xMotion) == 0)
					room::rooms[room::currentRoom].characters[character::currentCharacter].updateCharacter(-1);
				else
				{
					if (yMotion)
					{
						room::rooms[room::currentRoom].characters[character::currentCharacter].y += yMotion * characterSpeed * room::rooms[room::currentRoom].characters[character::currentCharacter].stride * deltaTime;
						if (yMotion > 0)
						{
							room::rooms[room::currentRoom].characters[character::currentCharacter].updateCharacter(1);
							if (room::rooms[room::currentRoom].characters[character::currentCharacter].y > room::rooms[room::currentRoom].characterBounds[2])
								room::rooms[room::currentRoom].characters[character::currentCharacter].y = room::rooms[room::currentRoom].characterBounds[2];
							room::rooms[room::currentRoom].checkCollision(1);
							room::rooms[room::currentRoom].updateCharacterRenderOrder();
						}
						else
						{
							room::rooms[room::currentRoom].characters[character::currentCharacter].updateCharacter(0);
							if (room::rooms[room::currentRoom].characters[character::currentCharacter].y < room::rooms[room::currentRoom].characterBounds[3])
								room::rooms[room::currentRoom].characters[character::currentCharacter].y = room::rooms[room::currentRoom].characterBounds[3];
							room::rooms[room::currentRoom].checkCollision(0);
							room::rooms[room::currentRoom].updateCharacterRenderOrder();
						}
					}
					if (xMotion)
					{
						room::rooms[room::currentRoom].characters[character::currentCharacter].x += xMotion * characterSpeed * room::rooms[room::currentRoom].characters[character::currentCharacter].stride * deltaTime;
						if (xMotion > 0)
						{
							room::rooms[room::currentRoom].characters[character::currentCharacter].updateCharacter(3);
							if (room::rooms[room::currentRoom].characters[character::currentCharacter].x > room::rooms[room::currentRoom].characterBounds[0])
								room::rooms[room::currentRoom].characters[character::currentCharacter].x = room::rooms[room::currentRoom].characterBounds[0];
							room::rooms[room::currentRoom].checkCollision(3);
							room::rooms[room::currentRoom].updateCharacterRenderOrder();
						}
						else
						{
							room::rooms[room::currentRoom].characters[character::currentCharacter].updateCharacter(2);
							if (room::rooms[room::currentRoom].characters[character::currentCharacter].x < room::rooms[room::currentRoom].characterBounds[1])
								room::rooms[room::currentRoom].characters[character::currentCharacter].x = room::rooms[room::currentRoom].characterBounds[1];
							room::rooms[room::currentRoom].checkCollision(2);
							room::rooms[room::currentRoom].updateCharacterRenderOrder();
						}

					}
				}
				room::rooms[room::currentRoom].characters[character::currentCharacter].setModels();
			}
		}
	}
}
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	scr_width = static_cast<float>(width);
	scr_height = static_cast<float>(height);
	glViewport(0, 0, width, height);
	updateProjection();
}
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
}
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
	if (!cameraLock)
	{
		viewDistance -= (float)yoffset;
		if (viewDistance < 1)
			viewDistance = 1;
		else if (viewDistance > room::rooms[room::currentRoom].width)
			viewDistance = room::rooms[room::currentRoom].width;
		else if (viewDistance > room::rooms[room::currentRoom].height)
			viewDistance = room::rooms[room::currentRoom].height;
		updateProjection();
	}
}
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
}
unsigned int getTexture(string texturePath)
{
	unsigned int textureLoc;
	glGenTextures(1, &textureLoc);
	glBindTexture(GL_TEXTURE_2D, textureLoc);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	int widthq, heightq, nrChannels;
	unsigned char* data = stbi_load(texturePath.c_str(), &widthq, &heightq, &nrChannels, 0);
	if (data)
	{
		if (nrChannels >= 1 && nrChannels <= 4)
		{
			glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
			glTexImage2D(GL_TEXTURE_2D, 0, internalFormats[nrChannels - 1], widthq, heightq, 0, fmtSpecular[nrChannels - 1], GL_UNSIGNED_BYTE, data);
			glGenerateMipmap(GL_TEXTURE_2D);
		}
		else
		{
			std::cout << "Unsupported number of texture channels at location: " << texturePath << std::endl;
		}
		stbi_image_free(data);
	}
	else
	{
		std::cout << "Failed to load texture at location:" << texturePath << std::endl;
	}
	return textureLoc;
}
void updateView()
{
	if (!cameraLock)
	{
		float visX = room::rooms[room::currentRoom].characters[character::currentCharacter].x - (viewDistance / 2);
		float visY = room::rooms[room::currentRoom].characters[character::currentCharacter].y - (viewDistance / 2);
		cameraX = visX > room::rooms[room::currentRoom].cameraBounds[0] ? room::rooms[room::currentRoom].cameraBounds[0] : visX < room::rooms[room::currentRoom].cameraBounds[1] ? room::rooms[room::currentRoom].cameraBounds[1] : visX;
		cameraY = visY > room::rooms[room::currentRoom].cameraBounds[2] ? room::rooms[room::currentRoom].cameraBounds[2] : visY < room::rooms[room::currentRoom].cameraBounds[1] ? room::rooms[room::currentRoom].cameraBounds[1] : visY;
		view = glm::translate(mat4(1), vec3(-cameraX, -cameraY, -10));
		glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
	}
}
void tick()
{
	if (room::rooms[room::currentRoom].characters[character::currentCharacter].isWalking)
		room::rooms[room::currentRoom].characters[character::currentCharacter].timeWalking += deltaTime;
}
void RenderText(std::string text, float x, float y, float scale, glm::vec3 color)
{
	glUniform3f(textColourLoc, color.x, color.y, color.z);
	std::string::const_iterator c;
	for (c = text.begin(); c != text.end(); c++)
	{
		Character ch = Characters[*c];

		float xpos = x + ch.Bearing.x * scale;
		float ypos = y - (ch.Size.y - ch.Bearing.y) * scale;

		float w = ch.Size.x * scale;
		float h = ch.Size.y * scale;
		// update VBO for each character
		float vertices[6][4] = {
			{ xpos,     ypos + h,   0.0f, 0.0f },
			{ xpos,     ypos,       0.0f, 1.0f },
			{ xpos + w, ypos,       1.0f, 1.0f },

			{ xpos,     ypos + h,   0.0f, 0.0f },
			{ xpos + w, ypos,       1.0f, 1.0f },
			{ xpos + w, ypos + h,   1.0f, 0.0f }
		};
		// render glyph texture over quad
		glBindTexture(GL_TEXTURE_2D, ch.TextureID);
		// update content of VBO memory
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
		// render quad
		glDrawArrays(GL_TRIANGLES, 0, 6);
		// now advance cursors for next glyph (note that advance is number of 1/64 pixels)
		x += (ch.Advance >> 6) * scale; // bitshift by 6 to get value in pixels (2^6 = 64)
	}
}
void character_callback(GLFWwindow* window, unsigned int codepoint)
{
	if (commandLineOpen)
	{
		previousCodePoint = codepoint;
		commandLineInput += static_cast<char>(codepoint);
	}
}
void COMMAND(std::string command)
{
	if (command == "/help")
	{
		std::cout << "Available Commands:" << std::endl;
		std::cout << "help - Displays this help message." << std::endl;
		std::cout << "exit - Exits the application." << std::endl;
	}
	else if (command == "/exit")
	{
		glfwSetWindowShouldClose(glfwGetCurrentContext(), true);
	}
	else if (command == "/save")
	{
		save();
	}
	else
	{
	}
}
void save()
{
	if (currentFile != "NULL")
	{
		int size = room::rooms.size();
		worldFile.open(currentFile, std::ios::out | std::ios::binary);
		worldFile.write((char*)size, sizeof(int));
		for (int i = 0;i < room::rooms.size();i++)
		{
			room::rooms[i].save();
		}
		worldFile.close();
	}
	else
	{
		
	}
}
void load()
{
	if (currentFile != "NULL")
	{
		room::rooms = {};
		character::totalCharacters = 0;
		room::totalRooms = 0;
		int size=0;
		worldFile.open(currentFile, std::ios::in | std::ios::binary);
		worldFile.read((char*)size, sizeof(int));
		for (int i = 0;i <size;i++)
		{
			room::rooms[i].save();
		}
		worldFile.close();
	}
	else
	{

	}
}
void transition()
{
	if (transition2)
	{
		transitionTime -= deltaTime;
		if (transitionTime <= 0)
		{
			transition2 = false;
			transitionTime = 0;
			transitionFlag = false;
		}
		glUniform1f(fadeLoc, 1.0f - transitionTime * 2.0f);
	}
	else
	{
		transitionTime += deltaTime;
		if (transitionTime >= 0.5)
		{
			transition2 = true;
			transitionTime = 0.5;
			character temp;
			temp = room::rooms[room::currentRoom].characters[character::currentCharacter];
			room::rooms[room::currentRoom].characters.erase(room::rooms[room::currentRoom].characters.begin() + character::currentCharacter);
			character::currentCharacter = 0;
			room::currentRoom = roomTriggerBox::currentTriggerBox->nextRoomNumber;
			room::rooms[room::currentRoom].addCharacter(&temp);
			character::currentCharacter= room::rooms[room::currentRoom].characters.size() - 2;
			room::rooms[room::currentRoom].changeCharacter();
			glm::vec2 a;
			a = roomTriggerBox::currentTriggerBox->nextPosition;
			room::rooms[room::currentRoom].characters[character::currentCharacter].x = a.x;
			room::rooms[room::currentRoom].characters[character::currentCharacter].y = a.y;
			room::rooms[room::currentRoom].characters[character::currentCharacter].setModels();
			room::rooms[room::currentRoom].updateCameraBounds();
			if (viewDistance < 1)
				viewDistance = 1;
			else if (viewDistance > room::rooms[room::currentRoom].width)
				viewDistance = room::rooms[room::currentRoom].width;
			else if (viewDistance > room::rooms[room::currentRoom].height)
				viewDistance = room::rooms[room::currentRoom].height;
			glUseProgram(shaderProgram);
			updateProjection();
			updateView();
			glUseProgram(frameBufferProgram);
		}
		glUniform1f(fadeLoc, 1.0f - transitionTime * 2.0f);
	}
}
