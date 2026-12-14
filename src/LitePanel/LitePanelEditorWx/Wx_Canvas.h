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

#include <wx/wx.h>
#include <wx/dcgraph.h>

namespace LitePanel::Gui
{
	class Wx_Canvas : public wxPanel
	{
		public:
			Wx_Canvas(wxWindow *parent, int id = -1);

		protected:
			virtual void OnDraw(wxGCDC &dc) = 0;

		private:
			void OnPaint(wxPaintEvent &event);
			void OnEraseBackground(wxEraseEvent &event);
	};
}
