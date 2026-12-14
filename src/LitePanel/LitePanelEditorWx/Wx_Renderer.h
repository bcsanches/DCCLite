#pragma once

#include <cstddef>

#include "LitePanelLib/render/IRenderer.h"

#include <wx/dcgraph.h>

class Wx_Renderer : public LitePanel::Render::IRenderer
{
	public:
		explicit Wx_Renderer(wxGCDC &dc);

		void DrawLine(LitePanel::FloatPoint_t p1, LitePanel::FloatPoint_t p2, LitePanel::Render::Color_t color, float thickness = 1.0f) override;

		void DrawRect(LitePanel::FloatPoint_t p1, LitePanel::FloatSize_t size, LitePanel::Render::Color_t color) override;

		void DrawFilledRect(LitePanel::FloatPoint_t p1, LitePanel::FloatSize_t size, LitePanel::Render::Color_t color) override;

		void DrawText(float fontSize, LitePanel::FloatPoint_t pos, LitePanel::Render::Color_t color, const char *textBegin, const char *textEnd) override;

		void PushClipRect(LitePanel::FloatPoint_t p1, LitePanel::FloatPoint_t p2) override;

		void PopClipRect() override;

	private:
		wxGCDC &m_rDC;

		std::size_t m_uClipDepth = 0;
};
