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

#include "GL_Canvas.h"

#include <LitePanelLib/Point.h>
#include <LitePanelLib/TileMap.h>
#include <LitePanelLib/Render/TileMapRenderer.h>

#include <optional>

constexpr auto DEFAULT_ZOOM_LEVEL = 1;

namespace LitePanel
{
	class SimpleRailObject;
}

namespace LitePanel::Gui
{
	class TileEvent;
	class RenderTimer;

	wxDECLARE_EVENT(EVT_TILE_UNDER_MOUSE_CHANGED, TileEvent);
	wxDECLARE_EVENT(EVT_TILE_LEFT_CLICK, TileEvent);
	wxDECLARE_EVENT(EVT_TILE_RIGHT_CLICK, TileEvent);				

	class GL_TileMapCanvas: public GL_Canvas
	{
		private:
			struct RenderArgs;

		public:
			GL_TileMapCanvas(wxWindow *parent, int id = -1);
			~GL_TileMapCanvas() override;

			void SetTileMap(const LitePanel::TileMap *tileMap) noexcept;

			std::optional<TileCoord_t> TryFindMouseTile(const wxMouseEvent &event) const noexcept;

		protected:
			void OnDraw() override;

			void OnMouseWheel(wxMouseEvent &event);
			void OnMouseLeftDown(wxMouseEvent &event);
			void OnMouseMiddleDown(wxMouseEvent &event);
			void OnMouseMiddleUp(wxMouseEvent &event);
			void OnMouseMove(wxMouseEvent &event);

			void OnMouseCaptureLost(wxMouseCaptureLostEvent &event);

			void OnMouseLost();		

			void OnMouseLeaveWindow(wxMouseEvent &event);

		private:
			RenderArgs MakeRenderArgs() const;			

			void RequestDraw();

			void OnClose(wxCloseEvent& evt);

		private:
			IntPoint_t m_tMoveStartPos;

			const TileMap *m_pclTileMap = nullptr;

			LitePanel::Render::TileMapRenderer m_clTileMapRenderer;

			std::unique_ptr<RenderTimer> m_upRenderTimer;

			std::optional<TileCoord_t> m_tTileUnderMouse;
			bool m_fMapMouseScroll = false;

			bool m_fPendingDraw = false;

			friend class RenderTimer;
	};
}


