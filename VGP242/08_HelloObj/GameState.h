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
	void RenderObject();
	void UpdateCamera(float deltaTime);

	AzyEngine::Graphics::Camera mCamera;

	// object data
	AzyEngine::Graphics::MeshBuffer mMeshBuffer;
	AzyEngine::Graphics::TextureID mMeshTextureId;

	// shader data
	AzyEngine::Graphics::ConstantBuffer mTransformBuffer;
	AzyEngine::Graphics::VertexShader mVertexShader;
	AzyEngine::Graphics::PixelShader mPixelShader;
	AzyEngine::Graphics::Sampler mSampler;

	// extra info
	AzyEngine::Math::Vector3 mPosition;    // position
	float mRotation = 0.0f;               // rotation

	// render target
	AzyEngine::Graphics::RenderTarget mRenderTarget;
	
};