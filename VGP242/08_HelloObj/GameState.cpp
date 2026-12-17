#include "GameState.h"

using namespace AzyEngine;
using namespace AzyEngine::Graphics;
using namespace AzyEngine::Input;

void GameState::Initialize()
{
	mCamera.SetPosition({ 16.0f, 2.0f, -1.6f });
	mCamera.SetLookAt({ 0.0f, 1.1f, -1.6f });
	mCamera.SetAspectRatio(1.0f);

	// load model data
	MeshPX mesh = MeshBuilder::CreateOBJPX(L"../../Assets/Models/Trex/trex.obj", 1.0f);
	mMeshBuffer.Initialize(mesh);
	mMeshTextureId = TextureManager::Get()->LoadTexture(L"../../Assets/Models/Trex/trex_diff.png", false);

	// load shader data
	mTransformBuffer.Initialize(sizeof(Math::Matrix4));

	std::filesystem::path shaderFile = L"../../Assets/Shaders/DoTexture.fx";
	mVertexShader.Initialize<VertexPX>(shaderFile);
	mPixelShader.Initialize(shaderFile);
	mSampler.Initialize(Sampler::Filter::Linear, Sampler::AddressmMode::Wrap);

	// render target stuff
	const uint32_t size = 4096;
	mRenderTarget.Initialize(size, size, RenderTarget::Format::RGBA_U8);

}
void GameState::Terminate()
{
	mRenderTarget.Terminate();
	mSampler.Terminate();
	mPixelShader.Terminate();
	mVertexShader.Terminate();
	mTransformBuffer.Terminate();
	TextureManager::Get()->ReleaseTexture(mMeshTextureId);
	mMeshBuffer.Terminate();
}
void GameState::Update(float deltaTime)
{
	UpdateCamera(deltaTime);
}
void GameState::Render()
{
	mRenderTarget.BeginRender();
		RenderObject();
	mRenderTarget.EndRender();
}
void GameState::DebugUI()
{
	ImGui::Begin("Debug", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
		ImGui::DragFloat3("MeshPos", &mPosition.x, 0.1f);
		ImGui::DragFloat("MeshRot(Deg)", &mRotation);
		ImGui::Text("RenderTarget");
		ImGui::Image(
			mRenderTarget.GetRawData(),
			{ 128, 128 },
			{ 0, 0 },
			{ 1, 1, },
			{ 1, 1, 1, 1 },
			{ 1, 1, 1, 1 });
	ImGui::End();
}

void GameState::RenderObject()
{
	// begin render
	mVertexShader.Bind();
	mPixelShader.Bind();
	mTransformBuffer.BindVS(0);
	mSampler.BindPS(0);

	// pre render prep
	Math::Matrix4 matWorld = Math::Matrix4::RotationY(mRotation * Math::Constants::DegToRad) * Math::Matrix4::Translation(mPosition);
	Math::Matrix4 matView = mCamera.GetViewMatrix();
	Math::Matrix4 matProj = mCamera.GetProjectionMatrix();
	Math::Matrix4 matFinal = matWorld * matView * matProj;
	Math::Matrix4 wvp = Math::Transpose(matFinal);
	mTransformBuffer.Update(&wvp);

	TextureManager::Get()->BindPS(mMeshTextureId, 0);

	// render
	mMeshBuffer.Render();
}

void GameState::UpdateCamera(float deltaTime)
{
	InputSystem* input = InputSystem::Get();
	const float moveSpeed = (input->IsKeyDown(KeyCode::LSHIFT)) ? 10.0f : 1.0f;
	const float turnSpeed = 1.0f;
	if (input->IsKeyDown(KeyCode::W))
	{
		mCamera.Walk(moveSpeed * deltaTime);
	}
	else if (input->IsKeyDown(KeyCode::S))
	{
		mCamera.Walk(-moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::D))
	{
		mCamera.Strafe(moveSpeed * deltaTime);
	}
	else if (input->IsKeyDown(KeyCode::A))
	{
		mCamera.Strafe(-moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::Q))
	{
		mCamera.Rise(moveSpeed * deltaTime);
	}
	else if (input->IsKeyDown(KeyCode::E))
	{
		mCamera.Rise(-moveSpeed * deltaTime);
	}
	if (input->IsMouseDown(MouseButton::RBUTTON))
	{
		mCamera.Yaw(input->GetMouseMoveX() * turnSpeed * deltaTime);
		mCamera.Pitch(input->GetMouseMoveY() * turnSpeed * deltaTime);
	}
}
