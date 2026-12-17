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
    struct Body
    {
        AzyEngine::Graphics::MeshBuffer mesh;
        AzyEngine::Graphics::TextureID textureId{};
        AzyEngine::Math::Vector3 position{};
        AzyEngine::Math::Matrix4 world = AzyEngine::Math::Matrix4::Identity;
        float orbit = 0.0f;
        float spin = 0.0f;
        float yearSpeed = 1.0f;
        float daySpeed = 1.0f;
    };

    enum Index { 
        Mercury, 
        Venus, 
        Earth,
        Mars, 
        Jupiter, 
        Saturn,
        Uranus,
        Neptune, 
        Pluto, 
        Sun,
        Moon, 
        Sky, 
        Count 
    };
    Body mBodies[Count];
    Body mTrex;
    int mSelected = Earth;
    bool mShowOrbits = true;
    float mYearSpeed = 1.0f;
    float mDaySpeed = 1.0f;

    AzyEngine::Graphics::Camera mCamera, mFocusCamera;
    AzyEngine::Graphics::VertexShader mVertexShader;
    AzyEngine::Graphics::PixelShader mPixelShader;
    AzyEngine::Graphics::ConstantBuffer mTransformBuffer;
    AzyEngine::Graphics::Sampler mSampler;

    AzyEngine::Graphics::RenderTarget mRenderTarget;

    void DrawBody(const Body& body, const AzyEngine::Math::Matrix4& viewProjection);
    void ResetCamera();
};
