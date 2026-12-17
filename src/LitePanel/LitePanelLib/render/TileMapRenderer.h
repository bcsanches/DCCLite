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

#include <optional>

#include "../LitePanelLibDefs.h"
#include "../Point.h"

namespace LitePanel
{
	class TileMap;
}

namespace LitePanel::Render
{	
	class IRenderer;

	constexpr auto DEFAULT_ZOOM_LEVEL = 1;	

	struct RenderArgs;

	struct ViewInfo
	{
		uint8_t		m_uZoomLevel = 1;
		unsigned	m_uTileSize;
		unsigned	m_uHalfTileSize;
		float		m_fpLineWidth;
		unsigned	m_uDiagonalLineWidth;
	};

	struct ViewportInfo
	{
		FloatSize_t		m_szMap;		//The total map size in pixels
		FloatSize_t		m_szView;		//The view size in pixels (client size)		
	};

	enum TileMapRendererFlags
	{		
		TileMapRendererFlags_CenterMap = 0x01,
		TileMapRendererFlags_ShowTileNumbers = 0x02,
		TileMapRendererFlags_ShowBlockNumbers = 0x04
	};

	class TileMapRenderer
	{
		public:			
			TileMapRenderer(const TileMap *map = nullptr):
				m_pclTileMap{ map }
			{
				this->UpdateViewInfo();
			}

			void SetupFrame(IRenderer &renderer, const FloatPoint_t &clientSize);

			void Draw(IRenderer &renderer);

			inline FloatPoint_t GetOrigin() const noexcept
			{
				return m_ptOrigin;
			}

			inline void SetOrigin(const FloatPoint_t &origin) noexcept
			{
				m_ptOrigin = origin;

				if (m_pclTileMap)
					this->ClipOrigin();
			}

			inline void Move(FloatPoint_t delta) noexcept
			{
				m_ptOrigin += delta;				
			}

			inline void SetTileMap(const TileMap *map)
			{
				m_pclTileMap = map;

				m_ptOrigin = {};
				m_tViewHelper.m_stInfo.m_uZoomLevel = 1;
			}

			inline LitePanel::TileCoord_t WorldToTileFloor(const FloatPoint_t &worldPoint) const noexcept
			{
				return m_tViewHelper.WorldToTileFloor(worldPoint);
			}

			inline void SetRenderFlags(uint32_t flags) noexcept
			{
				m_u32Flags = flags;
			}

			inline uint32_t GetRenderFlags() const noexcept
			{
				return m_u32Flags;
			}

			std::optional<TileCoord_t> GetTilePos(const FloatPoint_t &worldPoint) const noexcept;

			void ZoomIn(const FloatPoint_t &mousePosition) noexcept;
			void ZoomOut(const FloatPoint_t &mousePosition) noexcept;

			ViewportInfo GetViewportInfo() const noexcept;

		private:			
			RenderArgs MakeRenderArgs() const;

			void UpdateViewInfo();

			void ClipOrigin();

			void Zoom(uint8_t newZoomLevel, const FloatPoint_t &mousePosition) noexcept;

		private:			
			struct ViewHelper
			{
				ViewInfo m_stInfo;

				LitePanel::TileCoord_t WorldToTile(const FloatPoint_t &worldPoint) const;
				LitePanel::TileCoord_t WorldToTileCeil(const FloatPoint_t &worldPoint) const;
				LitePanel::TileCoord_t WorldToTileFloor(const FloatPoint_t &worldPoint) const;
			};

			const TileMap	*m_pclTileMap = nullptr;

			FloatSize_t		m_ptClientSize;
			FloatPoint_t	m_ptOrigin;

			FloatPoint_t	m_ptMapOffset;

			ViewHelper		m_tViewHelper;

			uint32_t		m_u32Flags = 0;
	};
}
