#include "ToolManager.h"

#include <wx/sizer.h>
#include <wx/tglbtn.h>

namespace LitePanel::Gui
{
	void ToolManager::AddTool(
		wxWindow *parent,
		wxSizer *sizer,
		const wxString &label,
		const wxBitmap &bitmap,
		ToolProc_t proc,
		const wxString &shortHelp,
		const wxString &longHelp)
	{
		auto button = new wxBitmapToggleButton(
			parent,
			wxID_ANY,
			bitmap,
			wxDefaultPosition,
			wxSize(32, 32)
		);

		if (!shortHelp.empty())
			button->SetToolTip(shortHelp);

		if (!longHelp.empty())
			button->SetHelpText(longHelp);

		sizer->Add(button, 0, wxALL, 0);

		m_vecTools.push_back({ button, std::move(proc) });

		button->Bind(wxEVT_TOGGLEBUTTON, &ToolManager::OnToolToggle, this);
	}

	void ToolManager::OnToolToggle(wxCommandEvent &event)
	{
		auto it = std::find_if(
			m_vecTools.begin(),
			m_vecTools.end(),
			[&event](const ToolInfo &info)
			{
				return info.m_pButton->GetId() == event.GetId();
			}
		);

		if (it == m_vecTools.end())
		{
			event.Skip();
			return;
		}

		if (!it->m_pButton->GetValue())
		{
			m_pfnSelectedTool = nullptr;
			return;
		}

		m_pfnSelectedTool = it->m_pfnProc;

		for (auto &tool : m_vecTools)
		{
			if (tool.m_pButton != it->m_pButton)
				tool.m_pButton->SetValue(false);
		}
	}
}
