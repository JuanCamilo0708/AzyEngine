#include <AzyEngine/Inc/AzyEngine.h>
#include "GameState.h"
using namespace AzyEngine;

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int)
{
	AppConfig config;
	config.appName = L"Solar System";

	App& myApp = MainApp();
	myApp.AddState<GameState>("GameState");
	myApp.Run(config);


	return 0;
}
