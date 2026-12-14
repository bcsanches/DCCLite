#pragma once

#include <wx/timer.h>

namespace LitePanel::Gui
{
	template<typename TCanvas>
	class RenderTimer : public wxTimer
	{
		public:
			explicit RenderTimer(TCanvas &canvas) :
				m_rCanvas{ canvas }
			{
			}

			void Notify() override
			{
				m_rCanvas.RequestDraw();
			}

		private:
			TCanvas &m_rCanvas;
	};
}
