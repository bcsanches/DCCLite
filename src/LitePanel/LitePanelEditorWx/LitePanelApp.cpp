// Copyright (C) 2019 - Bruno Sanches. See the COPYRIGHT
// file at the top-level directory of this distribution.
// 
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.
// 
// This Source Code Form is "Incompatible With Secondary Licenses", as
// defined by the Mozilla Public License, v. 2.0.

#include "LitePanelApp.h"

#include <wx/cmdproc.h>
#include <wx/object.h>
#include <wx/tglbtn.h>

#include <fmt/format.h>

#include <LitePanelLib/EditCmds.h>
#include <LitePanelLib/MapObject.h>
#include <LitePanelLib/Panel.h>
#include <LitePanelLib/RailObject.h>

#include <LitePanelLib/Render/ColorStyle.h>


#include "MainFrame.h"
#include "PanelDocument.h"
#include "PanelDocumentView.h"
#include "TempObjects.h"
#include "TileEvent.h"

#include "Wx_TileMapCanvas.h"
#include "GL_TileMapCanvas.h"

wxIMPLEMENT_APP(LitePanel::Gui::LiteApp);

namespace LitePanel::Gui
{		
	bool LiteApp::OnInit()
	{
		m_upDocManager = std::make_unique<wxDocManager>();
		m_upDocManager->SetMaxDocsOpen(1);		

		//Doc manager will take care of deleting it...
		new wxDocTemplate(
			m_upDocManager.get(),
			"Panel files",		//short description
			"*.panel",			//filter
			"panel",			//default folder
			"panel",			//extension
			"Panel Json File",	//file identifier
			"Panel View",		//view identifier
			CLASSINFO(LitePanel::Gui::PanelDocument),
			CLASSINFO(LitePanel::Gui::PanelDocumentView)
		);

		m_pclMainFrame = new MainFrame(m_upDocManager.get());

		m_upDocManager->CreateNewDocument();

		m_pclMainFrame->Show(true);		

		return true;
	}

	void LiteApp::SetCurrentView(PanelDocumentView &view)
	{
		m_pclMainFrame->SetCurrentView(view);		
		view.SetFrame(m_pclMainFrame);
	}

	void LiteApp::RemoveCurrentView()
	{
		m_pclMainFrame->RemoveCurrentView();
	}

	void LiteApp::CreateChildFrame(PanelDocumentView &view)
	{
		auto subFrame = new wxDocChildFrame(
			view.GetDocument(),
			&view,
			wxStaticCast(GetTopWindow(), wxDocParentFrame),
			wxID_ANY,
			"child frame",
			wxDefaultPosition,
			wxSize(300, 300)
		);

		subFrame->Centre();
	}

	int LiteApp::OnExit()
	{
		m_upDocManager.reset();

		return wxApp::OnExit();
	}
}
