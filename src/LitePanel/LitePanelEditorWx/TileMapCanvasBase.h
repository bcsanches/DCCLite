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

#include "RenderTimer.h"
#include "TileEvent.h"

#include <LitePanelLib/Point.h>
#include <LitePanelLib/TileMap.h>
#include <LitePanelLib/Render/IRenderer.h>
#include <LitePanelLib/Render/TileMapRenderer.h>

#include <optional>

namespace LitePanel::Gui
{
	template<typename TCanvas>
	class TileMapCanvasBase : public TCanvas
	{
		public:
			TileMapCanvasBase(wxWindow *parent, int id = -1) :
				TCanvas{ parent, id },
				m_clRenderTimer{ *this }
			{
				this->Bind(wxEVT_LEFT_DOWN, &TileMapCanvasBase::OnMouseLeftDown, this);
				this->Bind(wxEVT_MIDDLE_DOWN, &TileMapCanvasBase::OnMouseMiddleDown, this);
				this->Bind(wxEVT_MOUSEWHEEL, &TileMapCanvasBase::OnMouseWheel, this);
				this->Bind(wxEVT_MOTION, &TileMapCanvasBase::OnMouseMove, this);
				this->Bind(wxEVT_LEAVE_WINDOW, &TileMapCanvasBase::OnMouseLeaveWindow, this);
				this->Bind(wxEVT_CLOSE_WINDOW, &TileMapCanvasBase::OnClose, this);

				m_clTileMapRenderer.SetRenderFlags(LitePanel::Render::TileMapRendererFlags_CenterMap);
			}

			void SetTileMap(const LitePanel::TileMap *tileMap) noexcept
			{
				m_pclTileMap = tileMap;
				m_clTileMapRenderer.SetTileMap(tileMap);

				if (tileMap)
					m_clRenderTimer.Start(25);
				else
					m_clRenderTimer.Stop();

				RequestDraw();
			}

			std::optional<TileCoord_t> TryFindMouseTile(const wxMouseEvent &event) const noexcept
			{
				if (!m_pclTileMap)
					return {};

				const IntPoint_t mousePos{ event.GetX(), event.GetY() };

				return m_clTileMapRenderer.GetTilePos(LitePanel::IntPoint2Float(mousePos));
			}

			void SetRenderFlag(uint32_t flag, bool enabled)
			{
				auto flags = m_clTileMapRenderer.GetRenderFlags();
				const auto originalFlags = flags;

				if (enabled)
					flags |= flag;
				else
					flags &= ~flag;
				
				if (originalFlags != flags)
				{
					m_clTileMapRenderer.SetRenderFlags(flags);

					RequestDraw();
				}				
			}

		protected:
			void DrawTileMap(LitePanel::Render::IRenderer &renderer, const LitePanel::FloatSize_t &clientSize)
			{
				if (m_pclTileMap)
				{
					m_clTileMapRenderer.SetupFrame(renderer, clientSize);
					m_clTileMapRenderer.Draw(renderer);
				}

				m_fPendingDraw = false;
			}

			const LitePanel::Render::ViewportInfo GetTileMapViewportInfo() const noexcept
			{
				return m_clTileMapRenderer.GetViewportInfo();
			}

			LitePanel::FloatPoint_t GetTileMapOrigin() const noexcept
			{
				return m_clTileMapRenderer.GetOrigin();
			}

			void SetTileMapOrigin(const LitePanel::FloatPoint_t &origin) noexcept
			{
				m_clTileMapRenderer.SetOrigin(origin);
			}

		private:
			void RequestDraw()
			{
				if (m_fPendingDraw)
					return;

				m_fPendingDraw = true;
				this->Refresh();
			}

			void OnMouseWheel(wxMouseEvent &event)
			{
				const FloatPoint_t mousePosition{
					static_cast<float>(event.GetX()),
					static_cast<float>(event.GetY())
				};

				if (event.ControlDown())
				{
					if (event.GetWheelRotation() > 0)
						m_clTileMapRenderer.ZoomIn(mousePosition);
					else
						m_clTileMapRenderer.ZoomOut(mousePosition);
				}
				else
				{
					const int wheelDelta = event.GetWheelDelta();
					const int rotation = event.GetWheelRotation();

					const float scrollAmount = static_cast<float>(event.GetLinesPerAction() * rotation / wheelDelta);

					FloatPoint_t delta{ 0.0f, scrollAmount * 32.0f };

					if (event.ShiftDown())
					{
						delta.m_tX = delta.m_tY;
						delta.m_tY = 0.0f;
					}

					m_clTileMapRenderer.Move(delta * -1.0f);
				}

				RequestDraw();
			}

			void OnMouseLeftDown(wxMouseEvent &event)
			{
				event.Skip();

				auto tileCoord = TryFindMouseTile(event);
				if (!tileCoord)
					return;

				TileEvent ev{ EVT_TILE_LEFT_CLICK, *tileCoord };
				wxPostEvent(this, ev);
			}

			void OnMouseMiddleDown(wxMouseEvent &event)
			{
				event.Skip();

				this->Bind(wxEVT_MIDDLE_UP, &TileMapCanvasBase::OnMouseMiddleUp, this);
				this->Bind(wxEVT_MOUSE_CAPTURE_LOST, &TileMapCanvasBase::OnMouseCaptureLost, this);

				this->CaptureMouse();

				m_tMoveStartPos = IntPoint_t{ event.GetX(), event.GetY() };
				m_fMapMouseScroll = true;
			}

			void OnMouseMiddleUp(wxMouseEvent &event)
			{
				event.Skip();
				OnMouseLost();
			}

			void OnMouseMove(wxMouseEvent &event)
			{
				event.Skip();

				if (m_fMapMouseScroll)
				{
					const auto currentPos = IntPoint_t{ event.GetX(), event.GetY() };
					const auto delta = currentPos - m_tMoveStartPos;

					m_clTileMapRenderer.Move(LitePanel::IntPoint2Float(delta));
					m_tMoveStartPos = currentPos;

					RequestDraw();
				}
				else
				{
					auto newTilePosition = TryFindMouseTile(event);

					if (newTilePosition == m_tTileUnderMouse)
						return;

					m_tTileUnderMouse = newTilePosition;

					TileEvent ev{EVT_TILE_UNDER_MOUSE_CHANGED, m_tTileUnderMouse};

					wxPostEvent(this, ev);
				}
			}

			void OnMouseLeaveWindow(wxMouseEvent &event)
			{
				if (!m_pclTileMap)
					return;

				m_tTileUnderMouse = {};

				TileEvent ev{EVT_TILE_UNDER_MOUSE_CHANGED, m_tTileUnderMouse};

				wxPostEvent(this, ev);
			}

			void OnMouseCaptureLost(wxMouseCaptureLostEvent &event)
			{
				event.Skip();
				OnMouseLost();
			}

			void OnMouseLost()
			{
				if (this->HasCapture())
					this->ReleaseMouse();

				m_fMapMouseScroll = false;

				this->Unbind(wxEVT_MIDDLE_UP, &TileMapCanvasBase::OnMouseMiddleUp, this);

				this->Unbind(wxEVT_MOUSE_CAPTURE_LOST, &TileMapCanvasBase::OnMouseCaptureLost, this);
			}

			void OnClose(wxCloseEvent &event)
			{
				event.Skip();
				m_clRenderTimer.Stop();
			}

		private:
			IntPoint_t m_tMoveStartPos;

			const LitePanel::TileMap *m_pclTileMap = nullptr;

			LitePanel::Render::TileMapRenderer m_clTileMapRenderer;

			RenderTimer<TileMapCanvasBase<TCanvas>> m_clRenderTimer;

			std::optional<TileCoord_t> m_tTileUnderMouse;

			bool m_fMapMouseScroll = false;
			bool m_fPendingDraw = false;

			template<typename T>
			friend class RenderTimer;
	};
}
