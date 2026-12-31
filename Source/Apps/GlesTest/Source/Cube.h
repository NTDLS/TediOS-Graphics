////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _CUBE_H_
#define _CUBE_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    A cube that turns, drawn with OpenGL ES into a buffer that is not on the screen: EGL has no forms of TightOS, the application shows the pixels itself.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////

#include <EGL/egl.h>
#include <GLES2/gl2.h>

////////////////////////////////////////////////////////////////////////////////////////////////////////

class Cube {
public:
	Cube();
	~Cube();

	bool Create(int iWidth, int iHeight);	//false: see Error().
	void Draw(float fAngle);				//In radians.
	void Read(unsigned int *puPixels);		//The picture as 0xAARRGGBB, the top line first.

	const char *Error(void) const { return this->sError; }
	const char *Renderer(void) const { return this->sRenderer; }
	const char *Version(void) const { return this->sVersion; }

private:
	bool Fail(const char *sWhat);
	GLuint Compile(GLenum eType, const char *sSource);
	bool Link(void);

	int iWidth;
	int iHeight;
	unsigned char *pRead;
	const char *sError;
	const char *sRenderer;
	const char *sVersion;
	char sLog[512];
	EGLDisplay hDisplay;
	EGLSurface hSurface;
	EGLContext hContext;
	GLuint uProgram;
	GLint iTransform;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
