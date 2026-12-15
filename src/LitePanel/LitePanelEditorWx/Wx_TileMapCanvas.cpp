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

namespace LitePanel::Gui
{
	Wx_TileMapCanvas::Wx_TileMapCanvas(wxWindow *parent, int id) :
		TileMapCanvasBase<Wx_Canvas>{ parent, id }
	{
		//empty
	}

	void Wx_TileMapCanvas::OnDraw(wxGCDC &dc)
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

		m_clRenderer.EndFrame();
	}
}
