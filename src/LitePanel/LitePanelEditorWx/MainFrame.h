// Copyright (C) 2019 - Bruno Sanches. See the COPYRIGHT
// file at the top-level directory of this distribution.
// 
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.
// 
// This Source Code Form is "Incompatible With Secondary Licenses", as
// defined by the Mozilla Public License, v. 2.0.

#include <wx/docview.h>

#include "ToolManager.h"

#define RENDER_WX_CANVAS 1

#ifdef RENDER_WX_CANVAS
#include "Wx_TileMapCanvas.h"
#else
#include "GL_TileMapCanvas.h"
#endif

namespace LitePanel
{
	class RailObject;
	class JunctionRailObject;
	class QuadObject;	
}

namespace LitePanel::Gui
{
	class TileEvent;
	class PanelDocument;
	class PanelDocumentView;

#ifdef RENDER_WX_CANVAS
	typedef LitePanel::Gui::Wx_TileMapCanvas TileMapCanvas_t;
#else
	typedef LitePanel::Gui::GL_TileMapCanvas TileMapCanvas_t;
#endif	

	class MainFrame : public wxDocParentFrame
	{
		enum class StatusBarRegion : int
		{
			MESSAGE,
			TILE_COORDINATES,
			BLOCK_INFORMATION,

			COUNT
		};

		public:
			MainFrame(wxDocManager *manager);

			void SetCurrentView(PanelDocumentView &view);
			void RemoveCurrentView();

		private:
			bool TryBefore(wxEvent &event) override;

			void OnFileNew(wxCommandEvent &event);

			void OnExit(wxCommandEvent &event);
			void OnAbout(wxCommandEvent &event);

			void OnViewTileNumbers(wxCommandEvent &event);
			void OnViewBlockNumbers(wxCommandEvent &event);

			void OnTileLeftClick(LitePanel::Gui::TileEvent &event);
			void OnTileUnderMouseChanged(LitePanel::Gui::TileEvent &event);			

			void ExecuteInsertRailCmd(std::unique_ptr<LitePanel::RailObject> railObj);
			void ExecuteInsertJunctionRailCmd(std::unique_ptr<LitePanel::JunctionRailObject> railObj);

			void InitTools(wxWindow *toolPalette, wxSizer *toolGrid);
			void InitMenuBar();

			void SetStatusMessage(const wxString &message, StatusBarRegion region = StatusBarRegion::MESSAGE);
			void UpdateTileStatus(const LitePanel::TileCoord_t &position);

		private:
			ToolManager m_clToolManager;

			LitePanel::QuadObject *m_pclMouseShadow = nullptr;
			wxDocManager *m_pclDocManager = nullptr;

			wxMenu *m_pclEditMenu = nullptr;

			wxCommandProcessor *m_pclCommandProcessor = nullptr;

			PanelDocument *m_pclDocument = nullptr;

			TileMapCanvas_t *m_pclMapCanvas = nullptr;
	};
}
