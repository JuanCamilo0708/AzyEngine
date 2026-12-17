#include "GameState.h"
#include <cmath>

using namespace AzyEngine;
using namespace AzyEngine::Graphics;
using namespace AzyEngine::Input;

namespace
{
	constexpr uint32_t previewSize = 512;
	struct BodyData
	{
		const char* name;
		const char* texture;
		float radius, distance, year, day, phase;
	};

	// Compressed distances and periods in seconds. Negative days spin backwards.
	constexpr BodyData bodies[] =
	{
		{ "Mercury", "planets/mercury.jpg",    0.40f,  5,  10,   9, 0.4f },
		{ "Venus",   "planets/venus.jpg",      0.65f,  7,  16, -14, 2.3f },
		{ "Earth",   "planets/earth.jpg",0.75f, 10,  23,   5, 4.0f },
		{ "Mars",    "planets/mars.jpg",       0.53f, 13,  31, 5.2f,1.6f },
		{ "Jupiter", "planets/jupiter.jpg",    1.85f, 17,  45, 2.2f,5.1f },
		{ "Saturn",  "planets/saturn.jpg",     1.55f, 22,  60, 2.5f,0.9f },
		{ "Uranus",  "planets/uranus.jpg",     1.10f, 26,  78,  -4, 3.6f },
		{ "Neptune", "planets/neptune.jpg",    1.05f, 30,  95, 3.6f,2.0f },
		{ "Pluto",   "planets/pluto.jpg",      0.34f, 34, 120, -11, 5.8f },
		{ "Sun",     "planets/sun.jpg",        3.20f,  0,   0,  24, 0 },
		{ "Moon",    "planets/pluto.jpg",      0.24f, 1.6f, 4,   4, 0 },
		{ "Space",   "skysphere/space.jpg",     500,   0,   0,   0, 0 }
	};
}

void GameState::Initialize()
{
	static_assert(std::size(bodies) == Count);
	ResetCamera();
	mFocusCamera.SetAspectRatio(1.0f);
	const std::filesystem::path shader = L"../../Assets/Shaders/DoTexture.fx";
	mVertexShader.Initialize<VertexPX>(shader);
	mPixelShader.Initialize(shader);
	mTransformBuffer.Initialize(sizeof(Math::Matrix4));
	mSampler.Initialize(Sampler::Filter::Linear, Sampler::AddressmMode::Wrap);

	for (int i = 0; i < Count; ++i)
	{
		auto& body = mBodies[i];
		const auto& data = bodies[i];
		body.orbit = data.phase;
		body.textureId = TextureManager::Get()->LoadTexture(data.texture);
		body.mesh.Initialize(i == Sky
			? MeshBuilder::CreateSkySpherePX(64, 96, data.radius)
			: MeshBuilder::CreateSpherePX(64, 96, data.radius));
	}
	// Offset the model origin so its feet rest at Pluto's north pole.
	const float trexScale = bodies[Pluto].radius / 7.0f;
	mTrex.mesh.Initialize(MeshBuilder::CreateOBJPX(L"../../Assets/Models/Trex/trex.obj", trexScale));
	mTrex.textureId = TextureManager::Get()->LoadTexture(L"../../Assets/Models/Trex/trex_diff.png", false);
	mTrex.position = { -0.9f * trexScale, bodies[Pluto].radius + 1.63f * trexScale, -0.16f * trexScale };

	mRenderTarget.Initialize(previewSize, previewSize, RenderTarget::Format::RGBA_U8);
}

void GameState::Terminate()
{
	mRenderTarget.Terminate();
	TextureManager::Get()->ReleaseTexture(mTrex.textureId);
	mTrex.mesh.Terminate();
	for (auto& body : mBodies)
	{
		TextureManager::Get()->ReleaseTexture(body.textureId);
		body.mesh.Terminate();
	}
	mSampler.Terminate();
	mTransformBuffer.Terminate();
	mPixelShader.Terminate();
	mVertexShader.Terminate();
}

void GameState::ResetCamera()
{
	mCamera.SetPosition({ -11, 54, -49 });
	mCamera.SetLookAt({ -11, 0, 0 });
}

void GameState::Update(float deltaTime)
{
	auto input = InputSystem::Get();
	if (!ImGui::GetIO().WantCaptureKeyboard)
	{
		const float step = (input->IsKeyDown(KeyCode::LSHIFT) ? 40.0f : 12.0f) * deltaTime;
		if (input->IsKeyDown(KeyCode::W)) mCamera.Walk(step);
		if (input->IsKeyDown(KeyCode::S)) mCamera.Walk(-step);
		if (input->IsKeyDown(KeyCode::A)) mCamera.Strafe(-step);
		if (input->IsKeyDown(KeyCode::D)) mCamera.Strafe(step);
		if (input->IsKeyDown(KeyCode::Q)) mCamera.Rise(step);
		if (input->IsKeyDown(KeyCode::E)) mCamera.Rise(-step);
	}
	if (!ImGui::GetIO().WantCaptureMouse && input->IsMouseDown(MouseButton::RBUTTON))
	{
		mCamera.Yaw(input->GetMouseMoveX() * 0.003f);
		mCamera.Pitch(input->GetMouseMoveY() * 0.003f);
	}

	const float turn = Math::Constants::TwoPi;
	for (int i = 0; i < Sky; ++i)
	{
		auto& body = mBodies[i];
		const auto& data = bodies[i];
		if (data.year != 0)
			body.orbit = std::fmod(body.orbit + turn * deltaTime * mYearSpeed * body.yearSpeed / data.year, turn);
		body.spin = std::fmod(body.spin + turn * deltaTime * mDaySpeed * body.daySpeed / data.day, turn);

		// Earth is updated first. The Moon inherits its translation only.
		const auto center = i == Moon ? mBodies[Earth].position : Math::Vector3::Zero;
		body.position = center + Math::Vector3{
			data.distance * std::sin(body.orbit), 0, data.distance * std::cos(body.orbit) };
		body.world = Math::Matrix4::RotationY(body.spin) * Math::Matrix4::Translation(body.position);
	}
	mTrex.world = Math::Matrix4::Translation(mTrex.position)
		* Math::Matrix4::RotationY(90.0f * Math::Constants::DegToRad)
		* mBodies[Pluto].world;
}

void GameState::DrawBody(const Body& body, const Math::Matrix4& viewProjection)
{
	auto wvp = Math::Transpose(body.world * viewProjection);
	mTransformBuffer.Update(&wvp);
	TextureManager::Get()->BindPS(body.textureId, 0);
	body.mesh.Render();
}

void GameState::Render()
{
	mVertexShader.Bind();
	mPixelShader.Bind();
	mSampler.BindPS(0);
	mTransformBuffer.BindVS(0);

	// Isolate the tracked planet so adjacent bodies never obscure the preview.
	const auto& planet = mBodies[mSelected];
	const float radius = bodies[mSelected].radius;
	const bool showTrex = mSelected == Pluto;
	const auto target = planet.position + Math::Vector3{ 0, showTrex ? 0.4f * radius : 0.0f, 0 };
	mFocusCamera.SetPosition(target + Math::Vector3{ 0, 0.4f * radius, (showTrex ? -3.3f : -2.5f) * radius });
	mFocusCamera.SetLookAt(target);

	mRenderTarget.BeginRender();
	auto focus = mFocusCamera.GetViewMatrix() * mFocusCamera.GetProjectionMatrix();
	mBodies[Sky].world = Math::Matrix4::Translation(mFocusCamera.GetPosition());
	DrawBody(mBodies[Sky], focus);
	DrawBody(planet, focus);
	if (showTrex)
	{
		DrawBody(mTrex, focus);
	}
	mRenderTarget.EndRender();

	auto viewProjection = mCamera.GetViewMatrix() * mCamera.GetProjectionMatrix();
	mBodies[Sky].world = Math::Matrix4::Translation(mCamera.GetPosition());
	for (const auto& body : mBodies)
		DrawBody(body, viewProjection);

	DrawBody(mTrex, viewProjection);

	if (mShowOrbits)
	{
		for (int i = Mercury; i <= Pluto; ++i) {

			SimpleDraw::AddGroundCircle(192, bodies[i].distance, i == mSelected ? Colors::SkyBlue : Colors::SlateGray);
		}
		SimpleDraw::Render(mCamera);
	}
}

void GameState::DebugUI()
{
	ImGui::SetNextWindowPos({ 14, 14 }, ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Solar System", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
	{
		ImGui::PushItemWidth(152);
		if (ImGui::BeginCombo("Track", bodies[mSelected].name))
		{
			for (int i = Mercury; i <= Pluto; ++i)
				if (ImGui::Selectable(bodies[i].name, i == mSelected))
					mSelected = i;
			ImGui::EndCombo();
		}
		ImGui::Image(mRenderTarget.GetRawData(), { 232, 232 });
		ImGui::Text("%s speed", bodies[mSelected].name);
		ImGui::SliderFloat("Year", &mBodies[mSelected].yearSpeed, 0, 5, "%.2fx");
		ImGui::SliderFloat("Day", &mBodies[mSelected].daySpeed, 0, 5, "%.2fx");
		ImGui::Separator();
		ImGui::TextUnformatted("Whole system");
		ImGui::SliderFloat("Orbits", &mYearSpeed, 0, 5, "%.2fx");
		ImGui::SliderFloat("Spins", &mDaySpeed, 0, 5, "%.2fx");
		ImGui::Checkbox("Show orbit rings", &mShowOrbits);
		if (ImGui::Button("Reset camera")) ResetCamera();
		ImGui::TextDisabled("WASD move   Q/E rise/fall");
		ImGui::TextDisabled("Right drag to look   Shift fast");
		ImGui::PopItemWidth();
	}
	ImGui::End();
}

