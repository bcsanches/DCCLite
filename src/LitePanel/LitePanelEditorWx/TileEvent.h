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

#include <wx/event.h>

#include "LitePanelLib/LitePanelLibDefs.h"

namespace LitePanel::Gui
{
	class TileEvent : public wxEvent
	{
		public:
			TileEvent(wxEventType commandType, std::optional<TileCoord_t> tilePos, int id = 0) :
				wxEvent(id, commandType),
				m_tTilePosition(tilePos)
			{
				//empty
			}

			TileEvent(const TileEvent &other) :
				wxEvent(other),
				m_tTilePosition(other.m_tTilePosition)
			{
				//empty
			}

			wxEvent *Clone() const
			{
				return new TileEvent(*this);
			}

			const std::optional<TileCoord_t> &GetTilePosition() const
			{
				return m_tTilePosition;
			}

		private:
			const std::optional<TileCoord_t> m_tTilePosition;
	};

	wxDECLARE_EVENT(EVT_TILE_UNDER_MOUSE_CHANGED, TileEvent);
	wxDECLARE_EVENT(EVT_TILE_LEFT_CLICK, TileEvent);
	wxDECLARE_EVENT(EVT_TILE_RIGHT_CLICK, TileEvent);
}