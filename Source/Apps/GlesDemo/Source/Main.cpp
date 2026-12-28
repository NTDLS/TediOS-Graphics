////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _GLESDEMO_MAIN_CPP_
#define _GLESDEMO_MAIN_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    A cube that turns, drawn with OpenGL ES, in a form. The title says how long a frame takes. GlesTest checks what it draws.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////

#include <stdio.h>
#include <time.h>

#include "Common/Application/API.h"
#include "Common/Forms/Forms.h"
#include "Common/Imaging/Image.h"
#include "../../GlesTest/Source/Cube.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////

#define DEMO_WIDTH		480
#define DEMO_HEIGHT		360
#define DEMO_INTERVAL	30

class CubeForm : public Form {
public:
	CubeForm()
	{
		this->fAngle = 0;
		this->uFrames = 0;
		this->dSpent = 0;
		this->SetText("OpenGL demo");
		this->SetClientSize(DEMO_WIDTH, DEMO_HEIGHT);
		this->Scene.Create(DEMO_WIDTH, DEMO_HEIGHT, 0xFF000000);
		this->View.SetBounds(0, 0, DEMO_WIDTH, DEMO_HEIGHT);
		this->View.SetImage(&this->Scene);
		this->Add(&this->View);
		if(!this->Drawn.Create(DEMO_WIDTH, DEMO_HEIGHT))
		{
			this->SetText(this->Drawn.Error());
			return;
		}
		this->Turning.Tick.Add(this, &CubeForm::OnTick);
		this->Turning.SetInterval(DEMO_INTERVAL);
		this->Turning.Start();
	}

private:
	//Draws the next picture and, now and then, says in the title how long one takes.
	void OnTick(Component *)
	{
		struct timespec Before, After;
		clock_gettime(CLOCK_MONOTONIC, &Before);
		this->fAngle += 0.05f;
		this->Drawn.Draw(this->fAngle);
		this->Drawn.Read(this->Scene.Pixels());
		clock_gettime(CLOCK_MONOTONIC, &After);
		this->View.Invalidate();

		this->dSpent += (After.tv_sec - Before.tv_sec) * 1000.0 + (After.tv_nsec - Before.tv_nsec) / 1000000.0;
		if(++this->uFrames == 20)
		{
			char sTitle[128];
			snprintf(sTitle, sizeof(sTitle), "OpenGL demo - %s - %.1f ms a frame", this->Drawn.Renderer(), this->dSpent / this->uFrames);
			this->SetText(sTitle);
			this->uFrames = 0;
			this->dSpent = 0;
		}
	}

	Cube Drawn;
	float fAngle;
	unsigned int uFrames;
	double dSpent;
	Image Scene;
	Picture View;
	Timer Turning;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////

int main(void)
{
	CubeForm Shown;
	return Application::Run(&Shown);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
