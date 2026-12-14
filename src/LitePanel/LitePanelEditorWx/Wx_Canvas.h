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
