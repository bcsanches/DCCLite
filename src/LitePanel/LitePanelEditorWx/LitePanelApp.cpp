// Copyright (C) 2019 - Bruno Sanches. See the COPYRIGHT
// file at the top-level directory of this distribution.
// 
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.
// 
// This Source Code Form is "Incompatible With Secondary Licenses", as
// defined by the Mozilla Public License, v. 2.0.


#include <wx/wx.h>

#include <wx/cmdproc.h>
#include <wx/object.h>
#include <wx/tglbtn.h>

#include <fmt/format.h>

#include <LitePanelLib/EditCmds.h>
#include <LitePanelLib/MapObject.h>
#include <LitePanelLib/Panel.h>
#include <LitePanelLib/RailObject.h>

#include <LitePanelLib/Render/ColorStyle.h>

#include "LitePanelApp.h"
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
		auto docManager = new wxDocManager();
		docManager->SetMaxDocsOpen(1);

		new wxDocTemplate(
			docManager,
			"Panel files",		//short description
			"*.panel",			//filter
			"panel",			//default folder
			"panel",			//extension
			"Panel Json File",	//file identifier
			"Panel View",		//view identifier
			CLASSINFO(LitePanel::Gui::PanelDocument),
			CLASSINFO(LitePanel::Gui::PanelDocumentView)
		);

		m_pclMainFrame = new MainFrame(docManager);

		docManager->CreateNewDocument();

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
		delete wxDocManager::GetDocumentManager();

		return wxApp::OnExit();
	}
}
