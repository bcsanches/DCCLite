// Copyright (C) 2019 - Bruno Sanches. See the COPYRIGHT
// file at the top-level directory of this distribution.
// 
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.
// 
// This Source Code Form is "Incompatible With Secondary Licenses", as
// defined by the Mozilla Public License, v. 2.0.

#include "NewPanelDialog.h"


#include "NewPanelDialog.h"

#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/spinctrl.h>

namespace LitePanel::Gui
{
	NewPanelDialog::NewPanelDialog(wxWindow *parent) :
		wxDialog(
			parent,
			wxID_ANY,
			"New Panel",
			wxDefaultPosition,
			wxDefaultSize,
			wxDEFAULT_DIALOG_STYLE
		)
	{
		auto mainSizer = new wxBoxSizer(wxVERTICAL);

		const int gap = FromDIP(8);		

		auto dimensionsSizer = new wxFlexGridSizer(2, 2, gap, FromDIP(12));
		dimensionsSizer->AddGrowableCol(1, 1);

		dimensionsSizer->Add(
			new wxStaticText(this, wxID_ANY, "Width:"),
			0,
			wxALIGN_CENTER_VERTICAL
		);

		m_pclWidth = new wxSpinCtrl(
			this,
			wxID_ANY,
			wxEmptyString,
			wxDefaultPosition,
			wxDefaultSize,
			wxSP_ARROW_KEYS,
			16,					//min size
			4096,				//max size
			32					//initial value
		);

		dimensionsSizer->Add(m_pclWidth, 1, wxEXPAND);

		dimensionsSizer->Add(
			new wxStaticText(this, wxID_ANY, "Height:"),
			0,
			wxALIGN_CENTER_VERTICAL
		);

		m_pclHeight = new wxSpinCtrl(
			this,
			wxID_ANY,
			wxEmptyString,
			wxDefaultPosition,
			wxDefaultSize,
			wxSP_ARROW_KEYS,
			16,					//min size
			4096,				//max size
			32					//initial value
		);

		dimensionsSizer->Add(m_pclHeight, 1, wxEXPAND);

		const int border = FromDIP(12);
		mainSizer->Add(
			dimensionsSizer,
			1,
			wxALL | wxEXPAND,
			border					//border
		);

		mainSizer->Add(
			CreateStdDialogButtonSizer(wxOK | wxCANCEL),
			0,
			wxALL | wxALIGN_RIGHT,
			gap					//border
		);

		SetSizerAndFit(mainSizer);
		SetMinSize(GetSize());
		CentreOnParent();
	}

	TileMapSize_t NewPanelDialog::GetPanelSize() const
	{
		return TileMapSize_t{ static_cast<uint16_t>(m_pclWidth->GetValue()), static_cast<uint16_t>(m_pclHeight->GetValue()) };
	}
}
