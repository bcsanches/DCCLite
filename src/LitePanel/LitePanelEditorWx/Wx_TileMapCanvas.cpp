
#include "Wx_TileMapCanvas.h"

#include "RenderTimer.h"
#include "Wx_Renderer.h"


namespace LitePanel::Gui
{
	Wx_TileMapCanvas::Wx_TileMapCanvas(wxWindow *parent, int id) :
		Wx_Canvas{ parent, id }
	{
		Bind(wxEVT_LEFT_DOWN, &Wx_TileMapCanvas::OnMouseLeftDown, this);
		Bind(wxEVT_MIDDLE_DOWN, &Wx_TileMapCanvas::OnMouseMiddleDown, this);
		Bind(wxEVT_MOUSEWHEEL, &Wx_TileMapCanvas::OnMouseWheel, this);
		Bind(wxEVT_MOTION, &Wx_TileMapCanvas::OnMouseMove, this);
		Bind(wxEVT_LEAVE_WINDOW, &Wx_TileMapCanvas::OnMouseLeaveWindow, this);
		Bind(wxEVT_CLOSE_WINDOW, &Wx_TileMapCanvas::OnClose, this);

		m_upRenderTimer = std::make_unique<RenderTimer<Wx_TileMapCanvas>>(*this);

		m_clTileMapRenderer.SetRenderFlags(LitePanel::Render::TileMapRendererFlags_CenterMap);
	}

	Wx_TileMapCanvas::~Wx_TileMapCanvas()
	{
		// Allows forward declaration of Wx_RenderTimer in the header.
	}

	void Wx_TileMapCanvas::SetTileMap(const LitePanel::TileMap *tileMap) noexcept
	{
		m_pclTileMap = tileMap;
		m_clTileMapRenderer.SetTileMap(m_pclTileMap);

		if (m_pclTileMap)
			m_upRenderTimer->Start(25);
		else
			m_upRenderTimer->Stop();

		this->RequestDraw();
	}

	void Wx_TileMapCanvas::RequestDraw()
	{
		if (m_fPendingDraw)
			return;

		m_fPendingDraw = true;
		this->Refresh();
	}

	void Wx_TileMapCanvas::OnDraw(wxGCDC &dc)
	{
		dc.SetBackground(*wxWHITE_BRUSH);
		dc.Clear();

		if (m_pclTileMap)
		{
			Wx_Renderer renderer{ dc };

			const auto clientSize = this->GetClientSize();

			m_clTileMapRenderer.SetupFrame(
				renderer,
				LitePanel::FloatPoint_t{
					static_cast<float>(clientSize.GetWidth()),
					static_cast<float>(clientSize.GetHeight())
				}
			);

			m_clTileMapRenderer.Draw(renderer);
		}

		m_fPendingDraw = false;
	}

	void Wx_TileMapCanvas::OnMouseWheel(wxMouseEvent &event)
	{
		const FloatPoint_t mousePosition{
			static_cast<float>(event.GetX()),
			static_cast<float>(event.GetY())
		};

		if (event.GetWheelRotation() > 0)
			m_clTileMapRenderer.ZoomIn(mousePosition);
		else
			m_clTileMapRenderer.ZoomOut(mousePosition);

		this->RequestDraw();
	}

	void Wx_TileMapCanvas::OnMouseLeftDown(wxMouseEvent &event)
	{
		event.Skip();

		auto tileCoord = this->TryFindMouseTile(event);
		if (!tileCoord)
			return;

		TileEvent ev{ EVT_TILE_LEFT_CLICK, *tileCoord };
		wxPostEvent(this, ev);
	}

	void Wx_TileMapCanvas::OnMouseMiddleDown(wxMouseEvent &event)
	{
		event.Skip();

		this->Bind(wxEVT_MIDDLE_UP, &Wx_TileMapCanvas::OnMouseMiddleUp, this);
		this->Bind(wxEVT_MOUSE_CAPTURE_LOST, &Wx_TileMapCanvas::OnMouseCaptureLost, this);

		this->CaptureMouse();

		m_tMoveStartPos = LitePanel::IntPoint_t{ event.GetX(), event.GetY() };
		m_fMapMouseScroll = true;
	}

	void Wx_TileMapCanvas::OnMouseMove(wxMouseEvent &event)
	{
		event.Skip();

		if (m_fMapMouseScroll)
		{
			const auto currentPos = LitePanel::IntPoint_t{ event.GetX(), event.GetY() };
			const auto delta = currentPos - m_tMoveStartPos;

			m_clTileMapRenderer.Move(LitePanel::IntPoint2Float(delta));
			m_tMoveStartPos = currentPos;

			this->RequestDraw();
		}
		else
		{
			auto newTilePosition = this->TryFindMouseTile(event);

			if (newTilePosition == m_tTileUnderMouse)
				return;

			m_tTileUnderMouse = newTilePosition;

			TileEvent ev{ EVT_TILE_UNDER_MOUSE_CHANGED, m_tTileUnderMouse };
			wxPostEvent(this, ev);
		}
	}

	void Wx_TileMapCanvas::OnMouseLeaveWindow(wxMouseEvent &event)
	{
		if (!m_pclTileMap)
			return;

		m_tTileUnderMouse = {};

		TileEvent ev{ EVT_TILE_UNDER_MOUSE_CHANGED, m_tTileUnderMouse };
		wxPostEvent(this, ev);
	}

	void Wx_TileMapCanvas::OnMouseCaptureLost(wxMouseCaptureLostEvent &event)
	{
		event.Skip();
		this->OnMouseLost();
	}

	void Wx_TileMapCanvas::OnMouseLost()
	{
		if (HasCapture())
			this->ReleaseMouse();

		m_fMapMouseScroll = false;

		this->Unbind(wxEVT_MIDDLE_UP, &Wx_TileMapCanvas::OnMouseMiddleUp, this);
		this->Unbind(wxEVT_MOUSE_CAPTURE_LOST, &Wx_TileMapCanvas::OnMouseCaptureLost, this);
	}

	void Wx_TileMapCanvas::OnMouseMiddleUp(wxMouseEvent &event)
	{
		event.Skip();
		this->OnMouseLost();
	}

	std::optional<TileCoord_t> Wx_TileMapCanvas::TryFindMouseTile(
		const wxMouseEvent &event) const noexcept
	{
		if (!m_pclTileMap)
			return {};

		const IntPoint_t mousePos{ event.GetX(), event.GetY() };

		return m_clTileMapRenderer.GetTilePos(LitePanel::IntPoint2Float(mousePos));
	}

	void Wx_TileMapCanvas::OnClose(wxCloseEvent &event)
	{
		event.Skip();
		m_upRenderTimer->Stop();
	}
}
