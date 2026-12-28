////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _GLESTEST_MAIN_CPP_
#define _GLESTEST_MAIN_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    Checks OpenGL ES: draws the cube, looks at its pixels and measures how long a frame takes. GlesDemo shows it.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "Cube.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////

#define TEST_WIDTH		320
#define TEST_HEIGHT		240
#define TEST_FRAMES		100

static int giFailed = 0;

//One line for one check.
static void Check(bool bGood, const char *sWhat)
{
	printf("%s  %s\n", bGood ? "ok    " : "FAILED", sWhat);
	giFailed += bGood ? 0 : 1;
}

//Of a clock that only goes forward.
static double Milliseconds(void)
{
	struct timespec Now;
	clock_gettime(CLOCK_MONOTONIC, &Now);
	return Now.tv_sec * 1000.0 + Now.tv_nsec / 1000000.0;
}

int main(void)
{
	Cube Drawn;
	const double dStart = Milliseconds();
	if(!Drawn.Create(TEST_WIDTH, TEST_HEIGHT))
	{
		printf("%s\n", Drawn.Error());
		return 1;
	}
	printf("%s, %s, ready in %.0f ms\n", Drawn.Renderer(), Drawn.Version(), Milliseconds() - dStart);
	unsigned int *puPixels = (unsigned int *)malloc(TEST_WIDTH * TEST_HEIGHT * sizeof(unsigned int));
	if(!puPixels)
	{
		return 1;
	}

	Drawn.Draw(0.0f);
	Drawn.Read(puPixels);
	Check(glGetError() == GL_NO_ERROR, "no error of OpenGL");
	Check(puPixels[0] == 0xFF1A1A26, "the corner has the color of the background");
	//Seen from above: the front, which is red, below the middle, and the top, which is pink, above it.
	Check(puPixels[(TEST_HEIGHT * 5 / 8) * TEST_WIDTH + TEST_WIDTH / 2] == 0xFFFF0000, "the front is red");
	Check(puPixels[(TEST_HEIGHT / 4 + 8) * TEST_WIDTH + TEST_WIDTH / 2] == 0xFFFF00FF, "the top is above it, so the picture is not upside down");

	const double dDrawing = Milliseconds();
	for(int iFrame = 0; iFrame < TEST_FRAMES; iFrame++)
	{
		Drawn.Draw(iFrame * 0.05f);
		Drawn.Read(puPixels);
	}
	printf("%d frames of %dx%d, %.1f ms each\n", TEST_FRAMES, TEST_WIDTH, TEST_HEIGHT, (Milliseconds() - dDrawing) / TEST_FRAMES);
	free(puPixels);
	printf("%d checks failed\n", giFailed);
	return giFailed != 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
