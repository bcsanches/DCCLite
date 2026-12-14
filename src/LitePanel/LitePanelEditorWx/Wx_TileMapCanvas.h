#pragma once

#include "Wx_Canvas.h"
#include "TileEvent.h"

#include <LitePanelLib/Point.h>
#include <LitePanelLib/TileMap.h>
#include <LitePanelLib/Render/TileMapRenderer.h>

#include <memory>
#include <optional>

namespace LitePanel::Gui
{
	template<typename TCanvas>
	class RenderTimer;

	class Wx_TileMapCanvas : public Wx_Canvas
	{
		public:
			Wx_TileMapCanvas(wxWindow *parent, int id = -1);
			~Wx_TileMapCanvas() override;

			void SetTileMap(const LitePanel::TileMap *tileMap) noexcept;

			std::optional<TileCoord_t> TryFindMouseTile(const wxMouseEvent &event) const noexcept;

		protected:
			void OnDraw(wxGCDC &dc) override;

		private:
			void OnMouseWheel(wxMouseEvent &event);
			void OnMouseLeftDown(wxMouseEvent &event);
			void OnMouseMiddleDown(wxMouseEvent &event);
			void OnMouseMiddleUp(wxMouseEvent &event);
			void OnMouseMove(wxMouseEvent &event);
			void OnMouseCaptureLost(wxMouseCaptureLostEvent &event);
			void OnMouseLost();
			void OnMouseLeaveWindow(wxMouseEvent &event);

			void RequestDraw();
			void OnClose(wxCloseEvent &event);

		private:
			IntPoint_t m_tMoveStartPos;

			const TileMap *m_pclTileMap = nullptr;

			LitePanel::Render::TileMapRenderer m_clTileMapRenderer;

			std::unique_ptr<RenderTimer<Wx_TileMapCanvas>> m_upRenderTimer;

			std::optional<TileCoord_t> m_tTileUnderMouse;
			bool m_fMapMouseScroll = false;
			bool m_fPendingDraw = false;

			template<typename TCanvas>
			friend class RenderTimer;
	};
}
