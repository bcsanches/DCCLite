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
#include <wx/docview.h>

#include <LitePanelLib/LitePanelLibDefs.h>

namespace LitePanel::Gui
{
	class MainFrame;
	class PanelDocumentView;

	class LiteApp : public wxApp
	{
		public:
			virtual bool OnInit();

			void SetCurrentView(PanelDocumentView &view);
			void RemoveCurrentView();

			void CreateChildFrame(PanelDocumentView &view);

			void SetPendingNewPanelSize(const LitePanel::TileMapSize_t &size)
			{
				m_optPendingNewMapSize = size;
			}

			inline bool HasPendingNewMapSize() const noexcept 
			{ 
				return m_optPendingNewMapSize.has_value(); 
			}

			TileMapSize_t ConsumePendingNewPanelSize()
			{
				auto mapSize = m_optPendingNewMapSize.value();

				m_optPendingNewMapSize.reset();

				return mapSize;
			}

		protected:
			int OnExit() override;

		private:
			MainFrame						*m_pclMainFrame = nullptr;
			std::unique_ptr<wxDocManager>	m_upDocManager;

			std::optional<TileMapSize_t>	m_optPendingNewMapSize;
	};
}

wxDECLARE_APP(LitePanel::Gui::LiteApp);
