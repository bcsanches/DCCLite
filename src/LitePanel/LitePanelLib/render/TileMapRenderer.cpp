// Copyright (C) 2019 - Bruno Sanches. See the COPYRIGHT
// file at the top-level directory of this distribution.
// 
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.
// 
// This Source Code Form is "Incompatible With Secondary Licenses", as
// defined by the Mozilla Public License, v. 2.0.

#include "TileMapRenderer.h"

#include <algorithm>
#include <cmath>

#include <fmt/format.h>

#include "../TileMap.h"
#include "../LitePanelLibDefs.h"
#include "../RailObject.h"

#include "ColorStyle.h"
#include "IRenderer.h"

template <typename T>
inline T Round(float x)
{
	return x >= 0 ? ((T)(x + 0.5f)) : ((T)(x - 0.5f));
}

namespace LitePanel::Render
{
	struct ScaleInfo
	{
		uint8_t m_uTileSize;
		float	m_fpLineWidth;
		uint8_t m_uDiagonalLineWidth;
	};

	constexpr auto MAX_ZOOM_LEVELS = 4;

	constexpr ScaleInfo g_tScales[MAX_ZOOM_LEVELS] =
	{		
		{16, 3, 5},
		{32, 6, 16},
		{64, 12, 32},
		{128, 24, 44}
	};

	struct RenderArgs
	{
		ViewportInfo m_tViewport;

		//First visible tile on view (upper left corner)
		TileCoord_t m_ptTilePos_FirstOrigin;

		//The last visible tile on view (right bottom corner)
		TileCoord_t m_ptTilePos_LastVisible;

		//Number of visible tiles that can fit on screen, including partially visible tiles on screen borders
		//if any of this one is zero, no visible tiles
		TileMapSize_t m_szNumVisibleTiles;		
	};

	#define CURRENT_TILE_SIZE (g_tScales[m_stInfo.m_uZoomLevel].m_uTileSize)

	TileCoord_t TileMapRenderer::ViewHelper::WorldToTile(const FloatPoint_t &worldPoint) const
	{
		auto localCoord = worldPoint / CURRENT_TILE_SIZE;

		return TileCoord_t{ Round<TileCoord_t::Type_t>(localCoord.m_tX), Round<TileCoord_t::Type_t>(localCoord.m_tY) };
	}

	TileCoord_t TileMapRenderer::ViewHelper::WorldToTileCeil(const FloatPoint_t &worldPoint) const
	{
		auto localCoord = worldPoint / CURRENT_TILE_SIZE;

		return TileCoord_t{ static_cast<TileCoord_t::Type_t>(std::ceilf(localCoord.m_tX)), static_cast<TileCoord_t::Type_t>(std::ceilf(localCoord.m_tY)) };
	}

	TileCoord_t TileMapRenderer::ViewHelper::WorldToTileFloor(const FloatPoint_t &worldPoint) const
	{
		auto localCoord = worldPoint / CURRENT_TILE_SIZE;

		return TileCoord_t{ static_cast<TileCoord_t::Type_t>(std::floorf(localCoord.m_tX)), static_cast<TileCoord_t::Type_t>(std::floorf(localCoord.m_tY)) };
	}

	inline FloatPoint_t TilePointToFloat(const TileCoord_t &tile) noexcept
	{
		return FloatPoint_t{ static_cast<float>(tile.m_tX), static_cast<float>(tile.m_tY) };
	}

	inline FloatSize_t TileMapSizeToFloat(const TileMapSize_t &size) noexcept
	{
		return FloatSize_t{ static_cast<float>(size.m_tWidth), static_cast<float>(size.m_tHeight) };
	}

	inline FloatPoint_t IntPointToFloat(const IntPoint_t &tile) noexcept
	{
		return FloatPoint_t{ static_cast<float>(tile.m_tX), static_cast<float>(tile.m_tY) };
	}

	void TileMapRenderer::UpdateViewInfo()
	{
		m_tViewHelper.m_stInfo.m_uTileSize = g_tScales[m_tViewHelper.m_stInfo.m_uZoomLevel].m_uTileSize;
		m_tViewHelper.m_stInfo.m_uHalfTileSize = g_tScales[m_tViewHelper.m_stInfo.m_uZoomLevel].m_uTileSize / 2;
		m_tViewHelper.m_stInfo.m_fpLineWidth = g_tScales[m_tViewHelper.m_stInfo.m_uZoomLevel].m_fpLineWidth;
		m_tViewHelper.m_stInfo.m_uDiagonalLineWidth = g_tScales[m_tViewHelper.m_stInfo.m_uZoomLevel].m_uDiagonalLineWidth;
	}

	void TileMapRenderer::ZoomIn(const FloatPoint_t &mousePosition) noexcept
	{
		if (m_tViewHelper.m_stInfo.m_uZoomLevel >= MAX_ZOOM_LEVELS - 1)
			return;

		this->Zoom(m_tViewHelper.m_stInfo.m_uZoomLevel + 1, mousePosition);
	}

	void TileMapRenderer::ZoomOut(const FloatPoint_t &mousePosition) noexcept
	{
		if (m_tViewHelper.m_stInfo.m_uZoomLevel == 0)
			return;

		this->Zoom(m_tViewHelper.m_stInfo.m_uZoomLevel - 1, mousePosition);
	}

	void TileMapRenderer::Zoom(uint8_t newZoomLevel, const FloatPoint_t &mousePosition) noexcept
	{
		if (!m_pclTileMap)
			return;		

		if (newZoomLevel == m_tViewHelper.m_stInfo.m_uZoomLevel)
			return;

		const auto oldTileSize = m_tViewHelper.m_stInfo.m_uTileSize;

		// World position currently under the mouse cursor.
		const auto worldPoint = m_ptOrigin + mousePosition - m_ptMapOffset;

		// Change zoom level.
		m_tViewHelper.m_stInfo.m_uZoomLevel = newZoomLevel;
		this->UpdateViewInfo();

		const auto newTileSize = m_tViewHelper.m_stInfo.m_uTileSize;

		// Recalculate map offset for the new zoom level.
		m_ptOrigin = {};
		this->ClipOrigin();

		// Calculate the new origin, preserving the mouse anchor.
		const float scale = static_cast<float>(newTileSize) / oldTileSize;

		m_ptOrigin = worldPoint * scale - mousePosition + m_ptMapOffset;

		// Keep the viewport inside the map boundaries.
		this->ClipOrigin();
	}

	void TileMapRenderer::SetupFrame(IRenderer &renderer, const FloatSize_t &clientSize)
	{
		m_ptClientSize = clientSize;

		if (!m_pclTileMap)
			return;

		this->ClipOrigin();
	}

	void TileMapRenderer::ClipOrigin()
	{
		assert(m_pclTileMap);

		const auto &tileMapSize = m_pclTileMap->GetSize();

		const auto mapSizeInPixels = TileMapSizeToFloat(tileMapSize) * static_cast<float>(m_tViewHelper.m_stInfo.m_uTileSize);

		const bool centerMap = (m_u32Flags & TileMapRendererFlags_CenterMap);

		// Horizontal
		if (centerMap && m_ptClientSize.m_tWidth > mapSizeInPixels.m_tWidth)
		{
			m_ptOrigin.m_tX = 0.0f;
			m_ptMapOffset.m_tX = (m_ptClientSize.m_tWidth - mapSizeInPixels.m_tWidth) / 2.0f;
		}
		else
		{
			m_ptMapOffset.m_tX = 0.0f;

			if (mapSizeInPixels.m_tWidth <= m_ptClientSize.m_tWidth)
			{
				m_ptOrigin.m_tX = 0.0f;
			}
			else
			{
				m_ptOrigin.m_tX = std::clamp(m_ptOrigin.m_tX, 0.0f, mapSizeInPixels.m_tWidth - m_ptClientSize.m_tWidth);
			}
		}

		// Vertical
		if (centerMap && m_ptClientSize.m_tHeight > mapSizeInPixels.m_tHeight)
		{
			m_ptOrigin.m_tY = 0.0f;
			m_ptMapOffset.m_tY = (m_ptClientSize.m_tHeight - mapSizeInPixels.m_tHeight) / 2.0f;
		}
		else
		{
			m_ptMapOffset.m_tY = 0.0f;

			if (mapSizeInPixels.m_tHeight <= m_ptClientSize.m_tHeight)
			{
				m_ptOrigin.m_tY = 0.0f;
			}
			else
			{
				m_ptOrigin.m_tY = std::clamp(m_ptOrigin.m_tY, 0.0f, mapSizeInPixels.m_tHeight - m_ptClientSize.m_tHeight);
			}
		}
	}

	RenderArgs TileMapRenderer::MakeRenderArgs() const
	{		
		assert(m_pclTileMap);

		RenderArgs rargs;		

		rargs.m_tViewport.m_szView = m_ptClientSize;		

		const auto &tileMapSize = m_pclTileMap->GetSize();

		rargs.m_tViewport.m_szMap = TileMapSizeToFloat(tileMapSize) * static_cast<float>(m_tViewHelper.m_stInfo.m_uTileSize);

		rargs.m_ptTilePos_FirstOrigin = m_tViewHelper.WorldToTileFloor(m_ptOrigin);				

		auto fvisibleTiles = m_ptClientSize / static_cast<float>(m_tViewHelper.m_stInfo.m_uTileSize);

		rargs.m_szNumVisibleTiles.m_tWidth = static_cast<TileCoord_t::Type_t>(roundf(fvisibleTiles.m_tWidth));
		rargs.m_szNumVisibleTiles.m_tHeight = static_cast<TileCoord_t::Type_t>(roundf(fvisibleTiles.m_tHeight));

		rargs.m_ptTilePos_LastVisible.m_tX = std::min(
			static_cast<TileCoord_t::Type_t>(rargs.m_szNumVisibleTiles.m_tWidth + rargs.m_ptTilePos_FirstOrigin.m_tX), 
			static_cast<TileCoord_t::Type_t>(tileMapSize.m_tWidth - 1)
		);

		rargs.m_ptTilePos_LastVisible.m_tY = std::min(
			static_cast<TileCoord_t::Type_t>(rargs.m_szNumVisibleTiles.m_tHeight + rargs.m_ptTilePos_FirstOrigin.m_tY), 
			static_cast<TileCoord_t::Type_t>(tileMapSize.m_tHeight - 1)
		);

		rargs.m_szNumVisibleTiles = TileMapSize_t{ (rargs.m_ptTilePos_LastVisible - rargs.m_ptTilePos_FirstOrigin) + TileCoord_t{ 1, 1 } };

		return rargs;
	}

	std::optional<TileCoord_t> TileMapRenderer::GetTilePos(const FloatPoint_t &worldPoint) const noexcept
	{
		if(!m_pclTileMap)
			return {};

		auto point = worldPoint - m_ptMapOffset + m_ptOrigin;

		auto tilePos = m_tViewHelper.WorldToTileFloor(point);

		auto &mapSize = m_pclTileMap->GetSize();

		if (tilePos.m_tX >= mapSize.m_tWidth)
			return {};

		if (tilePos.m_tY >= mapSize.m_tHeight)
			return {};

		return tilePos;
	}

	ViewportInfo TileMapRenderer::GetViewportInfo() const noexcept
	{
		ViewportInfo info{};

		info.m_szView = m_ptClientSize;

		if (m_pclTileMap)
		{
			const auto &tileMapSize = m_pclTileMap->GetSize();

			info.m_szMap = TileMapSizeToFloat(tileMapSize) * static_cast<float>(m_tViewHelper.m_stInfo.m_uTileSize);
		}

		return info;
	}

	void TileMapRenderer::Draw(IRenderer &renderer)
	{		
		if (!m_pclTileMap)
			return;
			
		auto &colorStyle = GetCurrentColorStyle();

		auto rargs = this->MakeRenderArgs();
		
		const auto borderSize = rargs.m_tViewport.m_szMap;		
		renderer.DrawFilledRect(m_ptMapOffset, borderSize, colorStyle.m_tBackground);		

		const FloatPoint_t tileSize{ static_cast<float>(m_tViewHelper.m_stInfo.m_uTileSize), static_cast<float>(m_tViewHelper.m_stInfo.m_uTileSize) };

		for (int layerIndex = 0, numLayers = m_pclTileMap->GetNumLayers(); layerIndex < numLayers; ++layerIndex)
		{
			const auto &layer = m_pclTileMap->GetLayers()[layerIndex];

			for (int x = rargs.m_ptTilePos_FirstOrigin.m_tX; x <= rargs.m_ptTilePos_LastVisible.m_tX; ++x)
			{
				for (int y = rargs.m_ptTilePos_FirstOrigin.m_tY; y <= rargs.m_ptTilePos_LastVisible.m_tY; ++y)
				{
					TileCoord_t tilePos{ static_cast<uint16_t>(x), static_cast<uint16_t>(y) };
					auto *obj = layer.TryGetMapObject(tilePos);

					if (!obj)
						continue;

					auto tileWorldOrigin = TilePointToFloat(tilePos) * static_cast<float>(m_tViewHelper.m_stInfo.m_uTileSize) - m_ptOrigin + m_ptMapOffset;

					renderer.PushClipRect(tileWorldOrigin, tileWorldOrigin + tileSize);

					obj->Draw(renderer, m_tViewHelper.m_stInfo, tileWorldOrigin);

					if (m_u32Flags & TileMapRendererFlags_ShowBlockNumbers)
					{
						if (const auto *railObject = dynamic_cast<const RailObject *>(obj))
						{
							const auto blockIndex = railObject->GetBlockIndex();

							if (blockIndex)
							{
								const auto str = fmt::format("{}", blockIndex.GetValue());

								const auto labelOffset = railObject->GetBlockLabelPosition() * static_cast<float>(m_tViewHelper.m_stInfo.m_uTileSize);
								const auto textPos = tileWorldOrigin + labelOffset;

								renderer.DrawText(
									5.0f,
									textPos,
									colorStyle.m_tTileCoordinateText,
									str.data(),
									str.data() + str.size()
								);
							}
						}
					}

					renderer.PopClipRect();
				}
			}
		}

		//
		//
		//Draw grid lines

		for (int i = rargs.m_ptTilePos_FirstOrigin.m_tX + 1; i <= rargs.m_ptTilePos_LastVisible.m_tX; ++i)
		{
			//LitePanel::IntPoint_t tilePos{ rargs.m_tTilePos_ViewOrigin.m_tX + i, rargs.m_tTilePos_ViewOrigin.m_tY };			
			LitePanel::IntPoint_t tilePos{ i, rargs.m_ptTilePos_FirstOrigin.m_tY };

			auto tileWorldPos = IntPointToFloat(tilePos * m_tViewHelper.m_stInfo.m_uTileSize);

			renderer.DrawLine(
				tileWorldPos - m_ptOrigin + m_ptMapOffset,
				FloatPoint_t{ 
					tileWorldPos.m_tX - m_ptOrigin.m_tX + m_ptMapOffset.m_tX,
					static_cast<float>((rargs.m_szNumVisibleTiles.m_tHeight) * m_tViewHelper.m_stInfo.m_uTileSize) + m_ptMapOffset.m_tY
				},
				colorStyle.m_tGridLine
			);
		}		

		for (int i = rargs.m_ptTilePos_FirstOrigin.m_tY + 1; i <= rargs.m_ptTilePos_LastVisible.m_tY; ++i)
		{
			//LitePanel::IntPoint_t tilePos{ rargs.m_tTilePos_ViewOrigin.m_tX, rargs.m_tTilePos_ViewOrigin.m_tY + i};			
			LitePanel::IntPoint_t tilePos{ rargs.m_ptTilePos_FirstOrigin.m_tX, i };

			auto tileWorldPos = IntPointToFloat(tilePos * m_tViewHelper.m_stInfo.m_uTileSize);

			renderer.DrawLine(
				tileWorldPos - m_ptOrigin + m_ptMapOffset,
				FloatPoint_t{ 
					static_cast<float>((rargs.m_szNumVisibleTiles.m_tWidth) * m_tViewHelper.m_stInfo.m_uTileSize) + m_ptMapOffset.m_tX,
					tileWorldPos.m_tY - m_ptOrigin.m_tY + m_ptMapOffset.m_tY
				},
				colorStyle.m_tGridLine
			);
		}

		//map border
		const auto borderOrigin = m_ptMapOffset - m_ptOrigin;		

		renderer.DrawRect(borderOrigin, borderSize, colorStyle.m_tTileMapBorder);

		if (m_u32Flags & TileMapRendererFlags_ShowTileNumbers)
		{
			for (int x = rargs.m_ptTilePos_FirstOrigin.m_tX; x <= rargs.m_ptTilePos_LastVisible.m_tX; ++x)
			{
				for (int y = rargs.m_ptTilePos_FirstOrigin.m_tY; y <= rargs.m_ptTilePos_LastVisible.m_tY; ++y)
				{
					TileCoord_t tilePos{ static_cast<uint16_t>(x), static_cast<uint16_t>(y) };

					auto str = fmt::format("{},{}", tilePos.m_tX, tilePos.m_tY);

					const auto tileSize = FloatPoint_t{
							static_cast<float>(m_tViewHelper.m_stInfo.m_uHalfTileSize),
							static_cast<float>(m_tViewHelper.m_stInfo.m_uHalfTileSize)
					};

					auto tileWorldPos = TilePointToFloat(tilePos) * static_cast<float>(m_tViewHelper.m_stInfo.m_uTileSize) + tileSize;

					auto screenPos = tileWorldPos - m_ptOrigin + m_ptMapOffset;

					renderer.DrawText(
						5.0f,
						screenPos,
						colorStyle.m_tTileCoordinateText,
						str.data(),
						str.data() + str.size()
					);
				}
			}
		}
	}

	void TileMapRenderer::SetTileMap(const TileMap *map)
	{
		m_pclTileMap = map;

		m_ptOrigin = {};
		m_tViewHelper.m_stInfo.m_uZoomLevel = DEFAULT_ZOOM_LEVEL;

		this->UpdateViewInfo();
	}
}

