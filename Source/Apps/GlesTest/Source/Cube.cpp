////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _CUBE_CPP_
#define _CUBE_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "Cube.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////

static const char VERTEX_SHADER[] =
	"attribute vec3 aPosition;\n"
	"attribute vec3 aColor;\n"
	"uniform mat4 uTransform;\n"
	"varying vec3 vColor;\n"
	"void main() {\n"
	"	vColor = aColor;\n"
	"	gl_Position = uTransform * vec4(aPosition, 1.0);\n"
	"}\n";

static const char FRAGMENT_SHADER[] =
	"precision mediump float;\n"
	"varying vec3 vColor;\n"
	"void main() {\n"
	"	gl_FragColor = vec4(vColor, 1.0);\n"
	"}\n";

//Six sides of four corners each: the place and the color of each corner.
static const GLfloat CORNERS[] = {
	-1, -1,  1,  1, 0, 0,	 1, -1,  1,  1, 0, 0,	 1,  1,  1,  1, 0, 0,	-1,  1,  1,  1, 0, 0,
	 1, -1, -1,  0, 1, 0,	-1, -1, -1,  0, 1, 0,	-1,  1, -1,  0, 1, 0,	 1,  1, -1,  0, 1, 0,
	 1, -1,  1,  0, 0, 1,	 1, -1, -1,  0, 0, 1,	 1,  1, -1,  0, 0, 1,	 1,  1,  1,  0, 0, 1,
	-1, -1, -1,  1, 1, 0,	-1, -1,  1,  1, 1, 0,	-1,  1,  1,  1, 1, 0,	-1,  1, -1,  1, 1, 0,
	-1,  1,  1,  1, 0, 1,	 1,  1,  1,  1, 0, 1,	 1,  1, -1,  1, 0, 1,	-1,  1, -1,  1, 0, 1,
	-1, -1, -1,  0, 1, 1,	 1, -1, -1,  0, 1, 1,	 1, -1,  1,  0, 1, 1,	-1, -1,  1,  0, 1, 1
};

static const GLushort TRIANGLES[] = {
	0, 1, 2, 0, 2, 3,		4, 5, 6, 4, 6, 7,		8, 9, 10, 8, 10, 11,
	12, 13, 14, 12, 14, 15,	16, 17, 18, 16, 18, 19,	20, 21, 22, 20, 22, 23
};

////////////////////////////////////////////////////////////////////////////////////////////////////////

Cube::Cube()
{
	this->iWidth = 0;
	this->iHeight = 0;
	this->pRead = NULL;
	this->sError = "";
	this->sRenderer = "";
	this->sVersion = "";
	this->hDisplay = EGL_NO_DISPLAY;
	this->hSurface = EGL_NO_SURFACE;
	this->hContext = EGL_NO_CONTEXT;
	this->uProgram = 0;
	this->iTransform = -1;
}

Cube::~Cube()
{
	if(this->hDisplay != EGL_NO_DISPLAY)
	{
		eglMakeCurrent(this->hDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
		eglTerminate(this->hDisplay);
	}
	free(this->pRead);
}

//Keeps what did not work, with the number that EGL has for it.
bool Cube::Fail(const char *sWhat)
{
	snprintf(this->sLog, sizeof(this->sLog), "%s failed (EGL 0x%X)", sWhat, eglGetError());
	this->sError = this->sLog;
	return false;
}

//A shader from its source, 0 when it does not compile.
GLuint Cube::Compile(GLenum eType, const char *sSource)
{
	const GLuint uShader = glCreateShader(eType);
	glShaderSource(uShader, 1, &sSource, NULL);
	glCompileShader(uShader);
	GLint iDone = 0;
	glGetShaderiv(uShader, GL_COMPILE_STATUS, &iDone);
	if(!iDone)
	{
		glGetShaderInfoLog(uShader, sizeof(this->sLog), NULL, this->sLog);
		this->sError = this->sLog;
		return 0;
	}
	return uShader;
}

//The two shaders as one program, which becomes the one in use.
bool Cube::Link(void)
{
	const GLuint uVertex = this->Compile(GL_VERTEX_SHADER, VERTEX_SHADER);
	const GLuint uFragment = uVertex ? this->Compile(GL_FRAGMENT_SHADER, FRAGMENT_SHADER) : 0;
	if(!uVertex || !uFragment)
	{
		return false;
	}
	this->uProgram = glCreateProgram();
	glAttachShader(this->uProgram, uVertex);
	glAttachShader(this->uProgram, uFragment);
	glBindAttribLocation(this->uProgram, 0, "aPosition");
	glBindAttribLocation(this->uProgram, 1, "aColor");
	glLinkProgram(this->uProgram);
	GLint iDone = 0;
	glGetProgramiv(this->uProgram, GL_LINK_STATUS, &iDone);
	if(!iDone)
	{
		glGetProgramInfoLog(this->uProgram, sizeof(this->sLog), NULL, this->sLog);
		this->sError = this->sLog;
		return false;
	}
	glUseProgram(this->uProgram);
	this->iTransform = glGetUniformLocation(this->uProgram, "uTransform");
	return true;
}

bool Cube::Create(int iWidth, int iHeight)
{
	this->iWidth = iWidth;
	this->iHeight = iHeight;
	this->pRead = (unsigned char *)malloc((size_t)iWidth * iHeight * 4);
	if(!this->pRead)
	{
		this->sError = "Not enough memory";
		return false;
	}
	this->hDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	if(this->hDisplay == EGL_NO_DISPLAY || !eglInitialize(this->hDisplay, NULL, NULL))
	{
		return this->Fail("eglInitialize");
	}
	static const EGLint Wanted[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
		EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_DEPTH_SIZE, 24, EGL_NONE };
	EGLConfig hConfig;
	EGLint iConfigs = 0;
	if(!eglChooseConfig(this->hDisplay, Wanted, &hConfig, 1, &iConfigs) || iConfigs < 1)
	{
		return this->Fail("eglChooseConfig");
	}
	const EGLint Size[] = { EGL_WIDTH, iWidth, EGL_HEIGHT, iHeight, EGL_NONE };
	this->hSurface = eglCreatePbufferSurface(this->hDisplay, hConfig, Size);
	if(this->hSurface == EGL_NO_SURFACE)
	{
		return this->Fail("eglCreatePbufferSurface");
	}
	static const EGLint Version2[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
	this->hContext = eglCreateContext(this->hDisplay, hConfig, EGL_NO_CONTEXT, Version2);
	if(this->hContext == EGL_NO_CONTEXT || !eglMakeCurrent(this->hDisplay, this->hSurface, this->hSurface, this->hContext))
	{
		return this->Fail("eglCreateContext");
	}
	this->sRenderer = (const char *)glGetString(GL_RENDERER);
	this->sVersion = (const char *)glGetString(GL_VERSION);
	if(!this->Link())
	{
		return false;
	}
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), CORNERS);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), CORNERS + 3);
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glViewport(0, 0, iWidth, iHeight);
	glEnable(GL_DEPTH_TEST);
	return true;
}

void Cube::Draw(float fAngle)
{
	//Turned around Y, then tilted around X, moved away and seen with perspective. The matrix is by columns.
	const float fCosY = cosf(fAngle), fSinY = sinf(fAngle);
	const float fCosX = cosf(0.6f), fSinX = sinf(0.6f);
	const float fDistance = 5.0f, fNear = 1.0f, fFar = 10.0f, fZoom = 2.4f;
	const float fAspect = (float)this->iWidth / (float)this->iHeight;
	const float fDepth = (fFar + fNear) / (fNear - fFar), fShift = 2.0f * fFar * fNear / (fNear - fFar);
	const float fTurned[3][3] = {
		{ fCosY, fSinX * fSinY, -fCosX * fSinY },
		{ 0.0f, fCosX, fSinX },
		{ fSinY, -fSinX * fCosY, fCosX * fCosY }
	};
	float fMatrix[16];
	for(int iColumn = 0; iColumn < 3; iColumn++)
	{
		fMatrix[iColumn * 4 + 0] = fTurned[iColumn][0] * fZoom / fAspect;
		fMatrix[iColumn * 4 + 1] = fTurned[iColumn][1] * fZoom;
		fMatrix[iColumn * 4 + 2] = fTurned[iColumn][2] * fDepth;
		fMatrix[iColumn * 4 + 3] = -fTurned[iColumn][2];
	}
	fMatrix[12] = 0.0f;
	fMatrix[13] = 0.0f;
	fMatrix[14] = -fDistance * fDepth + fShift;
	fMatrix[15] = fDistance;
	glUniformMatrix4fv(this->iTransform, 1, GL_FALSE, fMatrix);
	glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glDrawElements(GL_TRIANGLES, sizeof(TRIANGLES) / sizeof(TRIANGLES[0]), GL_UNSIGNED_SHORT, TRIANGLES);
}

void Cube::Read(unsigned int *puPixels)
{
	glReadPixels(0, 0, this->iWidth, this->iHeight, GL_RGBA, GL_UNSIGNED_BYTE, this->pRead);
	for(int iLine = 0; iLine < this->iHeight; iLine++)
	{
		//OpenGL starts with the bottom line.
		const unsigned char *pFrom = this->pRead + (size_t)(this->iHeight - 1 - iLine) * this->iWidth * 4;
		unsigned int *puTo = puPixels + (size_t)iLine * this->iWidth;
		for(int iPixel = 0; iPixel < this->iWidth; iPixel++, pFrom += 4)
		{
			puTo[iPixel] = ((unsigned int)pFrom[3] << 24) | ((unsigned int)pFrom[0] << 16) | ((unsigned int)pFrom[1] << 8) | pFrom[2];
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
