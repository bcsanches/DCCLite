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

#include <wx/dc.h>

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
	if (!m_pclDC || thickness <= 0.0f)
		return;

	// Calculate the direction vector and length of the line.
	const auto delta = p2 - p1;
	const float length = std::sqrt(delta.m_tX * delta.m_tX + delta.m_tY * delta.m_tY);

	if (length == 0.0f)
		return;

	// Calculate the perpendicular unit vector, scaled to half the line thickness.
	// This vector defines the offset from the line center to each side of the polygon.
	const LitePanel::FloatPoint_t normal{ -delta.m_tY / length * thickness * 0.5f, delta.m_tX / length * thickness * 0.5f };

	// Build a rectangle around the line using the perpendicular offset.
	// The four vertices define the two parallel sides of the thick line.
	wxPoint points[4] = {
		{
			static_cast<int>(std::round(p1.m_tX + normal.m_tX)),
			static_cast<int>(std::round(p1.m_tY + normal.m_tY))
		},
		{
			static_cast<int>(std::round(p2.m_tX + normal.m_tX)),
			static_cast<int>(std::round(p2.m_tY + normal.m_tY))
		},
		{
			static_cast<int>(std::round(p2.m_tX - normal.m_tX)),
			static_cast<int>(std::round(p2.m_tY - normal.m_tY))
		},
		{
			static_cast<int>(std::round(p1.m_tX - normal.m_tX)),
			static_cast<int>(std::round(p1.m_tY - normal.m_tY))
		}
	};

	m_pclDC->SetPen(*wxTRANSPARENT_PEN);
	m_pclDC->SetBrush(wxBrush(ToWxColour(color)));
	m_pclDC->DrawPolygon(4, points);
}

void Wx_Renderer::DrawRect(LitePanel::FloatPoint_t p1, LitePanel::FloatSize_t size, LitePanel::Render::Color_t color)
{
	assert(m_pclDC);	

	m_pclDC->SetPen(wxPen(ToWxColour(color), 1));
	m_pclDC->SetBrush(*wxTRANSPARENT_BRUSH);

	m_pclDC->DrawRectangle(
		static_cast<int>(std::round(p1.m_tX)),
		static_cast<int>(std::round(p1.m_tY)),
		static_cast<int>(std::round(size.m_tWidth)),
		static_cast<int>(std::round(size.m_tHeight))
	);
}

void Wx_Renderer::DrawFilledRect(LitePanel::FloatPoint_t p1, LitePanel::FloatSize_t size, LitePanel::Render::Color_t color)
{
	assert(m_pclDC);

	m_pclDC->SetPen(*wxTRANSPARENT_PEN);
	m_pclDC->SetBrush(wxBrush(ToWxColour(color)));

	m_pclDC->DrawRectangle(
		static_cast<int>(std::round(p1.m_tX)),
		static_cast<int>(std::round(p1.m_tY)),
		static_cast<int>(std::round(size.m_tWidth)),
		static_cast<int>(std::round(size.m_tHeight))
	);
}

void Wx_Renderer::PushClipRect(LitePanel::FloatPoint_t p1, LitePanel::FloatPoint_t p2)
{
	assert(m_pclDC);

	const auto minX = std::min(p1.m_tX, p2.m_tX);
	const auto minY = std::min(p1.m_tY, p2.m_tY);
	const auto maxX = std::max(p1.m_tX, p2.m_tX);
	const auto maxY = std::max(p1.m_tY, p2.m_tY);

	m_pclDC->SetClippingRegion(
		static_cast<int>(std::floor(minX)),
		static_cast<int>(std::floor(minY)),
		static_cast<int>(std::ceil(maxX) - std::floor(minX)),
		static_cast<int>(std::ceil(maxY) - std::floor(minY))
	);

	++m_uClipDepth;
	
	assert(m_uClipDepth == 1); // Ensure that clipping regions are not nested.
}

void Wx_Renderer::PopClipRect()
{
	assert(m_pclDC);

	if (m_uClipDepth == 0)
		return;

	m_pclDC->DestroyClippingRegion();

	--m_uClipDepth;
}

void Wx_Renderer::DrawText(
	float fontSize,
	LitePanel::FloatPoint_t pos,
	LitePanel::Render::Color_t color,
	const char *textBegin,
	const char *textEnd)
{
	assert(m_pclDC);

	if (!textBegin || !textEnd || textEnd <= textBegin)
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

	m_pclDC->DrawText(text, static_cast<int>(std::round(pos.m_tX)), static_cast<int>(std::round(pos.m_tY)));
}
