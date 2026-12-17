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

		protected:
			int OnExit() override;

		private:
			MainFrame						*m_pclMainFrame = nullptr;
			std::unique_ptr<wxDocManager>	m_upDocManager;
	};
}

wxDECLARE_APP(LitePanel::Gui::LiteApp);
