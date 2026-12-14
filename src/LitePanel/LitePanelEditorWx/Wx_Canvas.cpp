// Copyright (C) 2019 - Bruno Sanches. See the COPYRIGHT
// file at the top-level directory of this distribution.
// 
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.
// 
// This Source Code Form is "Incompatible With Secondary Licenses", as
// defined by the Mozilla Public License, v. 2.0.

#include "Wx_Canvas.h"

namespace LitePanel::Gui
{
	Wx_Canvas::Wx_Canvas(wxWindow *parent, int id) :
		wxPanel(parent, id)
	{
		Bind(wxEVT_PAINT, &Wx_Canvas::OnPaint, this);
		Bind(wxEVT_ERASE_BACKGROUND, &Wx_Canvas::OnEraseBackground, this);
	}

	void Wx_Canvas::OnPaint(wxPaintEvent &event)
	{
		wxPaintDC paintDC(this);
		wxGCDC dc(paintDC);

		this->OnDraw(dc);
	}

	void Wx_Canvas::OnEraseBackground(wxEraseEvent &event)
	{
		// Background is cleared during painting.
	}
}
