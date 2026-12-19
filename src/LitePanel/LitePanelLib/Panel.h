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

#include <string>

#include "TileMap.h"

#include "Block.h"

namespace LitePanel
{
	class RailObject;
	class SimpleRailObject;

	class Panel
	{
		public:
			Panel(const TileMapSize_t size, const char *name);
			Panel(const rapidjson::Value &data);

			Panel(const Panel &) = delete;

			Panel(Panel &&) noexcept = default;

			Panel &operator=(const Panel &) = delete;

			RailObject &RegisterRail(std::unique_ptr<RailObject> object);
			std::unique_ptr<RailObject> TryUnregisterRail(const TileCoord_t &position);

			bool IsRailTileOccupied(const TileCoord_t &position) const noexcept;

			void RegisterTempObject(std::unique_ptr<MapObject> object);

			void SetTempObjectPosition(MapObject &obj, const TileCoord_t &newPosition);
			std::unique_ptr<MapObject> UnregisterTempObject(const MapObject &obj);

			const BlockIndex TryGetBlockAt(const TileCoord_t &position) const;

			const Block &GetBlock(BlockIndex index) const
			{
				return m_clBlockManager.GetBlock(index);
			}

			inline TileMap &GetTileMap() noexcept
			{
				return m_mapTileMap;
			}

			inline const TileMap &GetTileMap() const noexcept
			{
				return m_mapTileMap;
			}

			void Save(JsonOutputStream_t &stream) const;
			void Load(const rapidjson::Value &data);

			const std::string &GetName() const noexcept
			{
				return m_strName;
			}

		private:
			void UpdateRailSequenceBlock(SimpleRailObject *startingObj, const BlockIndex newBlockIndex, const TileCoord_t lastTile);

		private:
			std::string m_strName;

			TileMap			m_mapTileMap;
			BlockManager	m_clBlockManager;
	};
}
