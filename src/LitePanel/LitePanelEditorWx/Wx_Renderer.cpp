// Copyright (C) 2019 - Bruno Sanches. See the COPYRIGHT
// file at the top-level directory of this distribution.
// 
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.
// 
// This Source Code Form is "Incompatible With Secondary Licenses", as
// defined by the Mozilla Public License, v. 2.0.

#include "Wx_Renderer.h"

#include <algorithm>

#include <wx/graphics.h>

static wxColour ToWxColour(LitePanel::Render::Color_t color)
{
	return wxColour(LP_COL_GETR(color), LP_COL_GETG(color), LP_COL_GETB(color), LP_COL_GETA(color));
}

Wx_Renderer::Wx_Renderer()	
{
	//empty
}

void Wx_Renderer::DrawLine(LitePanel::FloatPoint_t p1, LitePanel::FloatPoint_t p2, LitePanel::Render::Color_t color, float thickness)
{
#if 0
	auto *gc = m_rDC.GetGraphicsContext();
	if (!gc)
		return;

	gc->SetPen(wxPen(ToWxColour(color), thickness));
	gc->StrokeLine(p1.m_tX, p1.m_tY, p2.m_tX, p2.m_tY);
#else
	auto *gc = m_pclDC->GetGraphicsContext();
	if (!gc)
		return;

	const auto delta = p2 - p1;
	const float length = std::sqrt(delta.m_tX * delta.m_tX + delta.m_tY * delta.m_tY);

	if (length == 0.0f)
		return;

	const LitePanel::FloatPoint_t normal{
		-delta.m_tY / length * thickness * 0.5f,
		 delta.m_tX / length * thickness * 0.5f
	};

	auto path = gc->CreatePath();

	path.MoveToPoint(p1.m_tX + normal.m_tX, p1.m_tY + normal.m_tY);
	path.AddLineToPoint(p2.m_tX + normal.m_tX, p2.m_tY + normal.m_tY);
	path.AddLineToPoint(p2.m_tX - normal.m_tX, p2.m_tY - normal.m_tY);
	path.AddLineToPoint(p1.m_tX - normal.m_tX, p1.m_tY - normal.m_tY);
	path.CloseSubpath();

	gc->SetPen(*wxTRANSPARENT_PEN);
	gc->SetBrush(wxBrush(ToWxColour(color)));
	gc->FillPath(path);
#endif
}

void Wx_Renderer::DrawRect(LitePanel::FloatPoint_t p1, LitePanel::FloatSize_t size, LitePanel::Render::Color_t color)
{
	auto *gc = m_pclDC->GetGraphicsContext();
	if (!gc)
		return;

	gc->SetPen(wxPen(ToWxColour(color), 1.0));
	gc->SetBrush(*wxTRANSPARENT_BRUSH);

	gc->DrawRectangle(p1.m_tX, p1.m_tY, size.m_tWidth, size.m_tHeight);
}

void Wx_Renderer::DrawFilledRect(LitePanel::FloatPoint_t p1, LitePanel::FloatSize_t size, LitePanel::Render::Color_t color)
{
	auto *gc = m_pclDC->GetGraphicsContext();
	if (!gc)
		return;

	gc->SetPen(*wxTRANSPARENT_PEN);
	gc->SetBrush(wxBrush(ToWxColour(color)));

	gc->DrawRectangle(p1.m_tX, p1.m_tY, size.m_tWidth, size.m_tHeight);
}

void Wx_Renderer::PushClipRect(LitePanel::FloatPoint_t p1, LitePanel::FloatPoint_t p2)
{
	auto *gc = m_pclDC->GetGraphicsContext();
	if (!gc)
		return;

	const auto minX = std::min(p1.m_tX, p2.m_tX);
	const auto minY = std::min(p1.m_tY, p2.m_tY);
	const auto maxX = std::max(p1.m_tX, p2.m_tX);
	const auto maxY = std::max(p1.m_tY, p2.m_tY);

	gc->PushState();
	gc->Clip(minX, minY, maxX - minX, maxY - minY);

	++m_uClipDepth;
}

void Wx_Renderer::PopClipRect()
{
	auto *gc = m_pclDC->GetGraphicsContext();
	if (!gc || m_uClipDepth == 0)
		return;

	gc->PopState();

	--m_uClipDepth;
}

void Wx_Renderer::DrawText(float fontSize, LitePanel::FloatPoint_t pos, LitePanel::Render::Color_t color, const char *textBegin, const char *textEnd)
{
	auto *gc = m_pclDC->GetGraphicsContext();
	if (!gc || !textBegin || !textEnd || textEnd <= textBegin)
		return;

	const auto textLength = static_cast<std::size_t>(textEnd - textBegin);
	const wxString text = wxString::FromUTF8(textBegin, textLength);

	const int requestedFontSize = std::max(1, static_cast<int>(std::round(fontSize)));

	if (m_iTextFontSize != requestedFontSize)
	{
		m_clTextFont = wxFont{ wxFontInfo(requestedFontSize).Family(wxFONTFAMILY_DEFAULT) };

		m_iTextFontSize = requestedFontSize;
		m_pclDC->SetFont(m_clTextFont);
	}

	const auto wxColor = ToWxColour(color);

	if (!m_fTextColorValid || m_clTextColor != wxColor)
	{
		m_clTextColor = wxColor;
		m_fTextColorValid = true;
		m_pclDC->SetTextForeground(m_clTextColor);
	}

	m_pclDC->DrawText(text, pos.m_tX, pos.m_tY);
}
