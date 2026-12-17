#pragma once

namespace AzyEngine::Graphics
{
	class BlendState final
	{
	public:
		static void ClearState();
		enum class Mode
		{
			Opaque,
			AlphaBlend,
			AlphaPremultiplied,
			Additive
		};

		BlendState() = default;
		~BlendState();

		void Initialize(Mode mode);
		void Terminate();

		void Set();
	private:
		ID3D11BlendState* mBlendState = nullptr;
		ID3D11DepthStencilState* mDepthStencilState = nullptr;
	};
}
