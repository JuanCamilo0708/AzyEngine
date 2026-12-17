#pragma once

#include <AzyEngine/Inc/AzyEngine.h>

class GameState : public AzyEngine::AppState
{
public:
	void Initialize() override;
	void Terminate() override;
	void Update(float deltaTime) override;
	void Render() override;
	void DebugUI() override;
	
private:
	void UpdateCamera(float deltaTime);

	AzyEngine::Graphics::Camera mCamera;
};