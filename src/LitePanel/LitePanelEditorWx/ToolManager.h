#pragma once

#include <functional>

#include <wx/string.h>

#include <LitePanelLib/LitePanelLibDefs.h>

class wxBitmap;
class wxBitmapToggleButton;
class wxCommandEvent;
class wxSizer;
class wxWindow;

namespace LitePanel::Gui
{
	typedef std::function<void(const LitePanel::TileCoord_t &)> ToolProc_t;

	class ToolManager
	{
		public:
			void AddTool(
				wxWindow *parent,
				wxSizer *sizer,
				const wxString &label,
				const wxBitmap &bitmap,
				ToolProc_t proc,
				const wxString &shortHelp = wxEmptyString,
				const wxString &longHelp = wxEmptyString
			);

			void OnToolToggle(wxCommandEvent &event);

			inline ToolProc_t TryGetSelectedToolProc() const
			{
				return m_pfnSelectedTool;
			}

		private:
			struct ToolInfo
			{
				wxBitmapToggleButton *m_pButton;
				ToolProc_t m_pfnProc;
			};

			ToolProc_t				m_pfnSelectedTool = nullptr;
			std::vector<ToolInfo>	m_vecTools;
	};
}
