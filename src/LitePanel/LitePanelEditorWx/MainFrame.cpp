#include "MainFrame.h"

#include <wx/sizer.h>

#include <LitePanelLib/RailObject.h>

#include <LitePanelLib/Render/ColorStyle.h>

#include "LitePanelApp.h"
#include "NewPanelDialog.h"
#include "PanelDocument.h"
#include "PanelDocumentView.h"
#include "TempObjects.h"

namespace LitePanel::Gui
{
	enum ViewMenuIds
	{
		ID_FILE_NEW = wxID_HIGHEST + 1,
		ID_VIEW_TILE_NUMBERS,
		ID_VIEW_BLOCK_NUMBERS
	};


	void MainFrame::SetCurrentView(PanelDocumentView &view)
	{
		m_pclDocument = static_cast<PanelDocument *>(view.GetDocument());

		m_pclCommandProcessor = m_pclDocument->GetCommandProcessor();
		m_pclCommandProcessor->SetEditMenu(m_pclEditMenu);
		m_pclCommandProcessor->Initialize();

		m_pclMapCanvas->SetTileMap(&m_pclDocument->GetPanel()->GetTileMap());
	}

	void MainFrame::RemoveCurrentView()
	{
		m_pclMapCanvas->SetTileMap(nullptr);

		m_pclCommandProcessor = nullptr;
		m_pclDocument = nullptr;
	}

	void MainFrame::ExecuteInsertRailCmd(std::unique_ptr<LitePanel::RailObject> railObj)
	{
		const auto &coord = railObj->GetPosition();

		m_pclCommandProcessor->Submit(
			new PanelDocumentCommand{
				*m_pclDocument,
				"Insert rail object",
				m_pclDocument->GetPanel()->IsRailTileOccupied(coord) ? std::make_unique<LitePanel::RemoveRailCmd>(coord) : std::unique_ptr<LitePanel::EditCmd>{},
				std::make_unique<LitePanel::InsertRailCmd>(std::move(railObj))
			}
		);

		//force a refresh on status to update block information
		this->UpdateTileStatus(coord);
	}

	void MainFrame::ExecuteInsertJunctionRailCmd(std::unique_ptr<LitePanel::JunctionRailObject> railObj)
	{
		const auto &coord = railObj->GetPosition();

		m_pclCommandProcessor->Submit(
			new PanelDocumentCommand{
				*m_pclDocument,
				"Insert turnout object",
				m_pclDocument->GetPanel()->IsRailTileOccupied(coord) ? std::make_unique<LitePanel::RemoveRailCmd>(coord) : std::unique_ptr<LitePanel::EditCmd>{},
				std::make_unique<LitePanel::InsertRailCmd>(std::move(railObj))
			}
		);
	}

	MainFrame::MainFrame(wxDocManager *docManager) :
		wxDocParentFrame(docManager, nullptr, wxID_ANY, "Lite Panel"),
		m_pclDocManager(docManager)
	{
		assert(docManager);

		auto contentPanel = new wxPanel(this);

		auto toolPalette = new wxScrolledWindow(contentPanel, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxVSCROLL);

		toolPalette->SetScrollRate(0, 8);

		auto paletteSizer = new wxBoxSizer(wxVERTICAL);
		auto toolGrid = new wxGridSizer(0, 2, 0, 0);

		paletteSizer->Add(toolGrid, 0, wxALIGN_TOP);
		toolPalette->SetSizer(paletteSizer);

		m_pclMapCanvas = new TileMapCanvas_t(contentPanel);

		auto contentSizer = new wxBoxSizer(wxHORIZONTAL);
		contentSizer->Add(toolPalette, 0, wxEXPAND);
		contentSizer->Add(m_pclMapCanvas, 1, wxEXPAND);

		contentPanel->SetSizer(contentSizer);

		auto frameSizer = new wxBoxSizer(wxVERTICAL);
		frameSizer->Add(contentPanel, 1, wxEXPAND);

		SetSizer(frameSizer);

		this->InitMenuBar();		

		CreateStatusBar(3);

		const int statusWidths[] = 
		{
			-5, // Messages
			-2, // Tile coordinates
			-3  // Block information
		};

		SetStatusWidths(3, statusWidths);

		this->SetStatusMessage("Welcome to LitePanel Editor!");		
		this->InitTools(toolPalette, toolGrid);

		toolPalette->FitInside();

		const int scrollbarWidth = wxSystemSettings::GetMetric(wxSYS_VSCROLL_X);

		const int gridWidth = toolGrid->GetMinSize().x;

		toolPalette->SetMinSize(wxSize(gridWidth, -1));

		toolPalette->Bind(
			wxEVT_SIZE,
			[toolPalette, contentPanel, gridWidth, scrollbarWidth]
			(wxSizeEvent &event)
			{
				event.Skip();

				//after Size is processed, check size for the toolbar and increase it or shrink for the scroolbar
				toolPalette->CallAfter(
					[toolPalette, contentPanel, gridWidth, scrollbarWidth]()
					{
						const bool needsScroll = toolPalette->GetVirtualSize().y > toolPalette->GetClientSize().y;
						const int requiredWidth = gridWidth + (needsScroll ? scrollbarWidth : 0);

						if (toolPalette->GetMinSize().x != requiredWidth)
						{
							toolPalette->SetMinSize(wxSize(requiredWidth, -1));
							contentPanel->Layout();
						}
					}
				);
			}
		);

		contentPanel->Layout();
		Layout();			

		//WE handle the event manually to allow for a dialog to be displayed before the document is created
		//Bind(wxEVT_MENU, &MainFrame::OnFileNew, this, wxID_NEW);
		Bind(wxEVT_MENU, &MainFrame::OnViewTileNumbers, this, ID_VIEW_TILE_NUMBERS);
		Bind(wxEVT_MENU, &MainFrame::OnViewBlockNumbers, this, ID_VIEW_BLOCK_NUMBERS);

		Bind(wxEVT_MENU, &MainFrame::OnAbout, this, wxID_ABOUT);
		Bind(wxEVT_MENU, &MainFrame::OnExit, this, wxID_EXIT);
		m_pclMapCanvas->Bind(LitePanel::Gui::EVT_TILE_LEFT_CLICK, &MainFrame::OnTileLeftClick, this, wxID_ANY);
		m_pclMapCanvas->Bind(LitePanel::Gui::EVT_TILE_UNDER_MOUSE_CHANGED, &MainFrame::OnTileUnderMouseChanged, this, wxID_ANY);

		LitePanel::Render::SetColorStyle(LitePanel::Render::ColorStyles::LIGHT);
	}

	void MainFrame::InitMenuBar()
	{
		wxMenu *menuFile = new wxMenu;

		menuFile->Append(wxID_NEW);
		menuFile->Append(wxID_OPEN);
		menuFile->Append(wxID_CLOSE);
		menuFile->Append(wxID_SAVE);
		menuFile->Append(wxID_SAVEAS);

		menuFile->AppendSeparator();
		menuFile->Append(wxID_EXIT);

		m_pclEditMenu = new wxMenu;
		m_pclEditMenu->Append(wxID_UNDO);
		m_pclEditMenu->Append(wxID_REDO);

		wxMenu *menuView = new wxMenu;
		menuView->AppendCheckItem(ID_VIEW_TILE_NUMBERS, "Show Tile Numbers");
		menuView->AppendCheckItem(ID_VIEW_BLOCK_NUMBERS, "Show Block Numbers");

		wxMenu *menuHelp = new wxMenu;
		menuHelp->Append(wxID_ABOUT);

		wxMenuBar *menuBar = new wxMenuBar;
		menuBar->Append(menuFile, "&File");
		menuBar->Append(m_pclEditMenu, "&Edit");
		menuBar->Append(menuView, "&View");
		menuBar->Append(menuHelp, "&Help");

		SetMenuBar(menuBar);
	}	

	bool MainFrame::TryBefore(wxEvent &event)
	{
		//Intercept the File->New event to allow for a dialog to be displayed before the document manager intercepts its...
		if (event.GetEventType() == wxEVT_MENU && event.GetId() == wxID_NEW)
		{
			OnFileNew(static_cast<wxCommandEvent &>(event));
			return true;   // handled — document manager never sees it
		}

		return wxDocParentFrame::TryBefore(event);
	}

	void MainFrame::SetStatusMessage(const wxString &message, StatusBarRegion region)
	{
		SetStatusText(message, static_cast<int>(region));
	}

	void MainFrame::OnViewTileNumbers(wxCommandEvent &event)
	{
		m_pclMapCanvas->SetRenderFlag(LitePanel::Render::TileMapRendererFlags_ShowTileNumbers, event.IsChecked());
	}

	void MainFrame::OnViewBlockNumbers(wxCommandEvent &event)
	{
		m_pclMapCanvas->SetRenderFlag(LitePanel::Render::TileMapRendererFlags_ShowBlockNumbers, event.IsChecked());
	}

	void MainFrame::OnFileNew(wxCommandEvent &)
	{
		NewPanelDialog dlg(this);
		if (dlg.ShowModal() != wxID_OK)
			return;   // old document stays open

		auto &app = wxGetApp();
		app.SetPendingNewPanelSize(dlg.GetPanelSize());

		//clear it if the doc it not created
		if (!m_pclDocManager->CreateNewDocument() && app.HasPendingNewMapSize())
			app.ConsumePendingNewPanelSize();
	}

	void MainFrame::OnExit(wxCommandEvent &event)
	{
		Close(true);
	}

	void MainFrame::OnAbout(wxCommandEvent &event)
	{
		wxMessageBox(
			"This LitePanel editor\n"
			"\n"
			"Author: Bruno C. Sanches - 2020",
			"About LitePanel", wxOK | wxICON_INFORMATION);
	}

	void MainFrame::OnTileLeftClick(LitePanel::Gui::TileEvent &event)
	{
		auto tilePos = event.GetTilePosition();

		if (!tilePos)
		{
			//should never happen
			this->SetStatusText("No tile");

			return;
		}

		auto proc = m_clToolManager.TryGetSelectedToolProc();
		if (!proc)
			return;

		proc(tilePos.value());
	}

	void MainFrame::UpdateTileStatus(const LitePanel::TileCoord_t &position)
	{
		SetStatusMessage(wxString::Format("Tile: %d, %d", position.m_tX, position.m_tY), StatusBarRegion::TILE_COORDINATES);

		auto panel = m_pclDocument->GetPanel();

		if (auto blockIndex = panel->TryGetBlockAt(position))
		{
			SetStatusMessage(wxString::Format("Block: %d", blockIndex.GetValue()), StatusBarRegion::BLOCK_INFORMATION);
		}
		else
		{
			SetStatusMessage("Block: None", StatusBarRegion::BLOCK_INFORMATION);
		}
	}

	void MainFrame::OnTileUnderMouseChanged(LitePanel::Gui::TileEvent &event)
	{
		event.Skip();

		const auto &position = event.GetTilePosition();

		auto panel = m_pclDocument->GetPanel();

		if (!position)
		{
			this->SetStatusMessage("", StatusBarRegion::TILE_COORDINATES);
			this->SetStatusMessage("", StatusBarRegion::BLOCK_INFORMATION);			

			if (m_pclMouseShadow)
			{
				panel->UnregisterTempObject(*m_pclMouseShadow);
				m_pclMouseShadow = nullptr;
			}
		}
		else
		{
			const auto &tile = position.value();

			this->UpdateTileStatus(tile);			

			if (!m_pclMouseShadow)
			{
				auto obj = std::make_unique<LitePanel::QuadObject>(position.value(), LitePanel::Render::GetCurrentColorStyle().m_tTileHighLight);

				m_pclMouseShadow = obj.get();

				panel->RegisterTempObject(std::move(obj));
			}
			else
			{
				panel->SetTempObjectPosition(*m_pclMouseShadow, position.value());
			}
		}
	}

	void MainFrame::InitTools(wxWindow *toolPalette, wxSizer *toolGrid)
	{
		// -
		m_clToolManager.AddTool(
			toolPalette,
			toolGrid,
			"track",
			wxBITMAP(rail_straight_000_icon),
			[this](const LitePanel::TileCoord_t &coord) -> void
			{
				ExecuteInsertRailCmd(std::make_unique<LitePanel::SimpleRailObject>(
					coord,
					LitePanel::RailLink{ LitePanel::ObjectAngles::WEST, LitePanel::ObjectAngles::EAST }
				));
			},
			"Horizontal track section W -> E",
			"Creates a horizontal track section"
		);

		// |
		m_clToolManager.AddTool(
			toolPalette,
			toolGrid,
			"track",
			wxBITMAP(rail_straight_090_icon),
			[this](const LitePanel::TileCoord_t &coord) -> void
			{
				ExecuteInsertRailCmd(std::make_unique<LitePanel::SimpleRailObject>(
					coord,
					LitePanel::RailLink{ LitePanel::ObjectAngles::NORTH, LitePanel::ObjectAngles::SOUTH }
				));
			},
			"Vertical track section N -> S",
			"Creates a vertical track section"
		);
		// /
		m_clToolManager.AddTool(
			toolPalette,
			toolGrid,
			"track",
			wxBITMAP(rail_straight_045_icon),
			[this](const LitePanel::TileCoord_t &coord) -> void
			{
				ExecuteInsertRailCmd(std::make_unique<LitePanel::SimpleRailObject>(
					coord,
					LitePanel::RailLink{ LitePanel::ObjectAngles::SOUTHWEST, LitePanel::ObjectAngles::NORTHEAST }
				));
			},
			"Diagonal track section / SW -> NE",
			"Creates a diagonal track section"
		);


		// \ 
			m_clToolManager.AddTool(
		toolPalette,
			toolGrid,
			"track",
			wxBITMAP(rail_straight_135_icon),
			[this](const LitePanel::TileCoord_t &coord) -> void
			{
				ExecuteInsertRailCmd(std::make_unique<LitePanel::SimpleRailObject>(
					coord,
					LitePanel::RailLink{ LitePanel::ObjectAngles::NORTHWEST, LitePanel::ObjectAngles::SOUTHEAST }
				));
			},
			"Diagonal inverted track section \\ NW -> SE",
			"Creates a inverted diagonal track section"
			);

			//toolBarLeft1->AddSeparator();
			//toolBarLeft2->AddSeparator();

			// -/
			m_clToolManager.AddTool(
				toolPalette,
				toolGrid,
				"track",
				wxBITMAP(rail_left_curve_000_icon),
				[this](const LitePanel::TileCoord_t &coord) -> void
				{
					ExecuteInsertRailCmd(std::make_unique<LitePanel::SimpleRailObject>(
						coord,
						LitePanel::RailLink{ LitePanel::ObjectAngles::WEST, LitePanel::ObjectAngles::NORTHEAST }
					));
				},
				"Left curve track section -/ W -> NE",
				"Creates a left curve track section"
			);

			// \-
			m_clToolManager.AddTool(
				toolPalette,
				toolGrid,
				"track",
				wxBITMAP(rail_right_curve_180_icon),
				[this](const LitePanel::TileCoord_t &coord) -> void
				{
					ExecuteInsertRailCmd(std::make_unique<LitePanel::SimpleRailObject>(
						coord,
						LitePanel::RailLink{ LitePanel::ObjectAngles::NORTHWEST, LitePanel::ObjectAngles::EAST }
					));
				},
				"Right curve track section \\- NW -> E",
				"Creates a right curve track section"
			);

			// -\ 
			m_clToolManager.AddTool(
			toolPalette,
				toolGrid,
				"track",
				wxBITMAP(rail_right_curve_000_icon),
				[this](const LitePanel::TileCoord_t &coord) -> void
				{
					ExecuteInsertRailCmd(std::make_unique<LitePanel::SimpleRailObject>(
						coord,
						LitePanel::RailLink{ LitePanel::ObjectAngles::WEST, LitePanel::ObjectAngles::SOUTHEAST }
					));
				},
				"Right curve track section -\\ W -> SE",
				"Creates a right curve track section"
				);

				// /-
				m_clToolManager.AddTool(
					toolPalette,
					toolGrid,
					"track",
					wxBITMAP(rail_left_curve_180_icon),
					[this](const LitePanel::TileCoord_t &coord) -> void
					{
						ExecuteInsertRailCmd(std::make_unique<LitePanel::SimpleRailObject>(
							coord,
							LitePanel::RailLink{ LitePanel::ObjectAngles::SOUTHWEST, LitePanel::ObjectAngles::EAST }
						));
					},
					"Left curve track section /- SW -> E",
					"Creates a left curve track section"
				);

				//    /
				//   |
				//  ---
				m_clToolManager.AddTool(
					toolPalette,
					toolGrid,
					"track",
					wxBITMAP(rail_right_curve_090_icon),
					[this](const LitePanel::TileCoord_t &coord) -> void
					{
						ExecuteInsertRailCmd(std::make_unique<LitePanel::SimpleRailObject>(
							coord,
							LitePanel::RailLink{ LitePanel::ObjectAngles::SOUTH, LitePanel::ObjectAngles::NORTHEAST },
							LitePanel::BlockSplitTypes::RIGHT
						));
					},
					"Right curve track section - BOTTOM - S -> NE",
					"Creates a right curve track section"
				);

				//  \
				//   |
				//  ---
				m_clToolManager.AddTool(
					toolPalette,
					toolGrid,
					"track",
					wxBITMAP(rail_left_curve_090_icon),
					[this](const LitePanel::TileCoord_t &coord) -> void
					{
						ExecuteInsertRailCmd(std::make_unique<LitePanel::SimpleRailObject>(
							coord,
							LitePanel::RailLink{ LitePanel::ObjectAngles::NORTHWEST, LitePanel::ObjectAngles::SOUTH },
							LitePanel::BlockSplitTypes::RIGHT
						));
					},
					"Left curve track section - BOTTOM - NW -> S",
					"Creates a left curve track section"
				);


				//  ___
				//   |
				//    \ 
				m_clToolManager.AddTool(
				toolPalette,
					toolGrid,
					"track",
					wxBITMAP(rail_left_curve_270_icon),
					[this](const LitePanel::TileCoord_t &coord) -> void
					{
						ExecuteInsertRailCmd(std::make_unique<LitePanel::SimpleRailObject>(
							coord,
							LitePanel::RailLink{ LitePanel::ObjectAngles::NORTH, LitePanel::ObjectAngles::SOUTHEAST },
							LitePanel::BlockSplitTypes::LEFT
						));
					},
					"Left curve track section with top block split TOP - N -> SE",
					"Creates a left curve track section"
					);

					//  ___
					//   |
					//   / 
					m_clToolManager.AddTool(
						toolPalette,
						toolGrid,
						"track",
						wxBITMAP(rail_right_curve_270_icon),
						[this](const LitePanel::TileCoord_t &coord) -> void
						{
							ExecuteInsertRailCmd(std::make_unique<LitePanel::SimpleRailObject>(
								coord,
								LitePanel::RailLink{ LitePanel::ObjectAngles::NORTH, LitePanel::ObjectAngles::SOUTHWEST },
								LitePanel::BlockSplitTypes::LEFT
							));
						},
						"Right curve track section with top block split TOP - N -> SW",
						"Creates a right curve track section"
					);

					//
					//  ----|
					//
					m_clToolManager.AddTool(
						toolPalette,
						toolGrid,
						"track terminal",
						wxBITMAP(rail_terminal_straight_180_icon),
						[this](const LitePanel::TileCoord_t &coord) -> void
						{
							ExecuteInsertRailCmd(std::make_unique<LitePanel::SimpleRailObject>(
								coord,
								LitePanel::RailLink{ LitePanel::ObjectAngles::WEST, LitePanel::ObjectAngles::EAST },
								LitePanel::BlockSplitTypes::RIGHT
							));
						},
						"Straight track section with block split --| W -> E",
						"Creates a block split track section"
					);

					//
					//  |----
					//
					m_clToolManager.AddTool(
						toolPalette,
						toolGrid,
						"track",
						wxBITMAP(rail_terminal_straight_000_icon),
						[this](const LitePanel::TileCoord_t &coord) -> void
						{
							ExecuteInsertRailCmd(std::make_unique<LitePanel::SimpleRailObject>(
								coord,
								LitePanel::RailLink{ LitePanel::ObjectAngles::EAST, LitePanel::ObjectAngles::WEST },
								LitePanel::BlockSplitTypes::LEFT
							));
						},
						"Straight track section with block split |--- E -> W",
						"Creates a block split track section"
					);

					m_clToolManager.AddTool(
						toolPalette,
						toolGrid,
						"track",
						wxBITMAP(rail_left_turnout_000_icon),
						[this](const LitePanel::TileCoord_t &coord) -> void
						{
							ExecuteInsertJunctionRailCmd(std::make_unique<LitePanel::JunctionRailObject>(
								coord,
								LitePanel::RailLink{ LitePanel::ObjectAngles::WEST, LitePanel::ObjectAngles::EAST },
								LitePanel::JunctionTypes::LEFT_TURNOUT
							));
						},
						"Left turnout W -> E",
						"Creates a left turnout"
					);

					m_clToolManager.AddTool(
						toolPalette,
						toolGrid,
						"track",
						wxBITMAP(rail_right_turnout_180_icon),
						[this](const LitePanel::TileCoord_t &coord) -> void
						{
							ExecuteInsertJunctionRailCmd(std::make_unique<LitePanel::JunctionRailObject>(
								coord,
								LitePanel::RailLink{ LitePanel::ObjectAngles::EAST, LitePanel::ObjectAngles::WEST },
								LitePanel::JunctionTypes::RIGHT_TURNOUT
							));
						},
						"Right turnout E -> W",
						"Creates a right turnout"
					);

					m_clToolManager.AddTool(
						toolPalette,
						toolGrid,
						"track",
						wxBITMAP(rail_left_turnout_180_icon),
						[this](const LitePanel::TileCoord_t &coord) -> void
						{
							ExecuteInsertJunctionRailCmd(std::make_unique<LitePanel::JunctionRailObject>(
								coord,
								LitePanel::RailLink{ LitePanel::ObjectAngles::EAST, LitePanel::ObjectAngles::WEST },
								LitePanel::JunctionTypes::LEFT_TURNOUT
							));
						},
						"Left turnout E -> W",
						"Creates a left turnout"
					);

					m_clToolManager.AddTool(
						toolPalette,
						toolGrid,
						"track",
						wxBITMAP(rail_right_turnout_000_icon),
						[this](const LitePanel::TileCoord_t &coord) -> void
						{
							ExecuteInsertJunctionRailCmd(std::make_unique<LitePanel::JunctionRailObject>(
								coord,
								LitePanel::RailLink{ LitePanel::ObjectAngles::WEST, LitePanel::ObjectAngles::EAST },
								LitePanel::JunctionTypes::RIGHT_TURNOUT
							));
						},
						"Right turnout W -> E",
						"Creates a right turnout"
					);
	}
}