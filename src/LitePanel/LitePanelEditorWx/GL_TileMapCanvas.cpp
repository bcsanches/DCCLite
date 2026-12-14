// Copyright (C) 2019 - Bruno Sanches. See the COPYRIGHT
// file at the top-level directory of this distribution.
// 
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.
// 
// This Source Code Form is "Incompatible With Secondary Licenses", as
// defined by the Mozilla Public License, v. 2.0.


#include "GL_Renderer.h"
#include "GL_TileMapCanvas.h"
#include "RenderTimer.h"
#include "TempObjects.h"
#include "TileEvent.h"

#include <LitePanelLib/RailObject.h>

namespace LitePanel::Gui
{
	GL_TileMapCanvas::GL_TileMapCanvas(wxWindow *parent, int id):
		TileMapCanvasBase<GL_Canvas>{parent, id}	
	{		
		//empty
	}

	GL_TileMapCanvas::~GL_TileMapCanvas()
	{
		//empty - only to allow forward declaring RenderTimer on header file
	}	

	void GL_TileMapCanvas::OnDraw()
	{
		// Clear
		glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);	

		glDisable(GL_LIGHTING);
		glDisable(GL_TEXTURE_2D);

		GL_Renderer renderer;

		glViewport(0, 0, GetSize().x, GetSize().y);

		glMatrixMode(GL_PROJECTION);
		glLoadIdentity();

		const auto clientSize = this->GetClientSize();

		glOrtho(0, static_cast<GLdouble>(GetSize().x), static_cast<GLdouble>(GetSize().y), 0, -1, 1);

		glMatrixMode(GL_MODELVIEW);
		glLoadIdentity();

		DrawTileMap(
			renderer,
			LitePanel::FloatPoint_t{
				static_cast<float>(clientSize.GetWidth()),
				static_cast<float>(clientSize.GetHeight())
			}
		);

		this->SwapBuffers();
	}
}
