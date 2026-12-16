// Copyright (C) 2019 - Bruno Sanches. See the COPYRIGHT
// file at the top-level directory of this distribution.
// 
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.
// 
// This Source Code Form is "Incompatible With Secondary Licenses", as
// defined by the Mozilla Public License, v. 2.0.

#pragma once

#include <cstddef>

#include "LitePanelLib/render/IRenderer.h"

#include <wx/dcgraph.h>

class Wx_Renderer : public LitePanel::Render::IRenderer
{
	public:
		explicit Wx_Renderer();

		inline void BeginFrame(wxDC &dc)
		{
			m_pclDC = &dc;

			m_fTextColorValid = m_fTextFontValid = false;
		}

		inline void EndFrame()
		{
			m_pclDC = nullptr;
		}

		void DrawLine(LitePanel::FloatPoint_t p1, LitePanel::FloatPoint_t p2, LitePanel::Render::Color_t color, float thickness = 1.0f) override;

		void DrawRect(LitePanel::FloatPoint_t p1, LitePanel::FloatSize_t size, LitePanel::Render::Color_t color) override;

		void DrawFilledRect(LitePanel::FloatPoint_t p1, LitePanel::FloatSize_t size, LitePanel::Render::Color_t color) override;

		void DrawText(float fontSize, LitePanel::FloatPoint_t pos, LitePanel::Render::Color_t color, const char *textBegin, const char *textEnd) override;

		void PushClipRect(LitePanel::FloatPoint_t p1, LitePanel::FloatPoint_t p2) override;

		void PopClipRect() override;

	private:
		wxDC *m_pclDC = nullptr;

		wxFont m_clTextFont;
		int m_iTextFontSize = 0;

		wxColour m_clTextColor;		

		std::size_t m_uClipDepth = 0;

		bool m_fTextColorValid = false;
		bool m_fTextFontValid = false;
};
