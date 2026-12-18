// Copyright (C) 2019 - Bruno Sanches. See the COPYRIGHT
// file at the top-level directory of this distribution.
// 
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.
// 
// This Source Code Form is "Incompatible With Secondary Licenses", as
// defined by the Mozilla Public License, v. 2.0.

#include "Wx_TileMapCanvas.h"

#include <cmath>

namespace LitePanel::Gui
{
	Wx_TileMapCanvas::Wx_TileMapCanvas(wxWindow *parent, int id) :
		TileMapCanvasBase<Wx_Canvas>{ parent, id }
	{
		this->Bind(wxEVT_SCROLLWIN_THUMBTRACK, &Wx_TileMapCanvas::OnScroll, this);
		this->Bind(wxEVT_SCROLLWIN_THUMBRELEASE, &Wx_TileMapCanvas::OnScroll, this);
	}

	void Wx_TileMapCanvas::OnDraw(wxDC &dc)
	{
		dc.SetBackground(*wxWHITE_BRUSH);
		dc.Clear();		

		m_clRenderer.BeginFrame(dc);

		const auto clientSize = this->GetClientSize();

		DrawTileMap(
			m_clRenderer,
			LitePanel::FloatPoint_t{
				static_cast<float>(clientSize.GetWidth()),
				static_cast<float>(clientSize.GetHeight())
			}
		);

		this->UpdateScrollbars();

		m_clRenderer.EndFrame();
	}

	void Wx_TileMapCanvas::OnScroll(wxScrollWinEvent &event)
	{
		auto origin = this->GetTileMapOrigin();

		if (event.GetOrientation() == wxHORIZONTAL)
			origin.m_tX = static_cast<float>(event.GetPosition());
		else
			origin.m_tY = static_cast<float>(event.GetPosition());

		this->SetTileMapOrigin(origin);
	}

	void Wx_TileMapCanvas::UpdateScrollbars()
	{
		const auto viewport = this->GetTileMapViewportInfo();
		const auto origin = this->GetTileMapOrigin();

		const int mapWidth = static_cast<int>(std::ceil(viewport.m_szMap.m_tWidth));
		const int mapHeight = static_cast<int>(std::ceil(viewport.m_szMap.m_tHeight));

		const int scrollX = static_cast<int>(std::floor(origin.m_tX));
		const int scrollY = static_cast<int>(std::floor(origin.m_tY));

		this->SetScrollbars(
			1, 1,					//pixels per unit
			mapWidth, mapHeight,	//number of units
			scrollX, scrollY,		//scroll position
			true					//no refresh
		);
	}
}
