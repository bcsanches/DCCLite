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
