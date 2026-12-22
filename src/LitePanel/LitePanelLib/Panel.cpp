// Copyright (C) 2019 - Bruno Sanches. See the COPYRIGHT
// file at the top-level directory of this distribution.
// 
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.
// 
// This Source Code Form is "Incompatible With Secondary Licenses", as
// defined by the Mozilla Public License, v. 2.0.

#include "MapObject.h"
#include "Panel.h"
#include "RailObject.h"

#include <stdexcept>

namespace LitePanel
{
	enum Layers
	{
		kTEMP_LAYER,
		kRAIL_LAYER,		

		kNUM_LAYERS
	};

	Panel::Panel(const TileMapSize_t size, const char *name):
		m_mapTileMap(size, kNUM_LAYERS),
		m_strName{ name }
	{
		if (m_strName.empty())
			throw std::invalid_argument("[LitePanel::Panel] Name cannot be blank");
	}

	Panel::Panel(const rapidjson::Value& data) :
		m_mapTileMap(data["tileMap"]),
		m_strName{ data["name"].GetString() }
	{
		if (m_mapTileMap.GetNumLayers() != kNUM_LAYERS)
			throw std::invalid_argument("[Panel::Panel] File contains invalid number of layers");		
	}

	void Panel::UpdateRailSequenceBlock(SimpleRailObject *startingObj, const BlockIndex newBlockIndex, const TileCoord_t lastTile)
	{
		auto &newBlock = m_clBlockManager.GetBlock(newBlockIndex);
		auto mapSize = m_mapTileMap.GetSize();

		for (;;)
		{
			startingObj->SetBlockIndex(newBlockIndex);
			newBlock.SetRightTile(startingObj->GetPosition());

			if (lastTile == startingObj->GetPosition())
			{
				break;
			}
			else
			{
				auto nextRailPos = startingObj->GetRightNeighbor(mapSize);
				if (!nextRailPos)
				{
					//should never ever happen...
					throw std::runtime_error("[Panel::UpdateRailSequenceBlock] Incosistent block!! Rail link terminates before reaching block right tile");
				}

				auto nextObj = m_mapTileMap.TryGetMapObject(nextRailPos.value(), kRAIL_LAYER);
				startingObj = const_cast<SimpleRailObject *>(dynamic_cast<const SimpleRailObject *>(nextObj));

				if (!startingObj)
				{
					//should never ever happen too...
					throw std::runtime_error("[Panel::UpdateRailSequenceBlock] Incosistent block!! Found no rail following block tracks...");
				}
			}

		}
	}

	RailObject &Panel::RegisterRail(std::unique_ptr<RailObject> object)
	{		
		auto *ptr = object.get();

		m_mapTileMap.RegisterObject(std::move(object), kRAIL_LAYER);

		if (auto *junction = dynamic_cast<JunctionRailObject *>(ptr))
		{
			//nothing to do?
		}
		else if (auto *simpleRail = dynamic_cast<SimpleRailObject *>(ptr))
		{
			auto &mapSize = m_mapTileMap.GetSize();

			auto nt = simpleRail->GetNeighborTiles(mapSize);
			const auto &railPosition = simpleRail->GetPosition();

			BlockIndex blockIndex;

			auto leftSplitTile = simpleRail->GetLeftSplitTile(mapSize);
			
			//arent we a left splitter and do we have a left tile?
			//We check the split tile to see if it matches with the left neighbor.

			//The left neighbor is not always the same as the tile due to vertical tiles
			//This is special due to this special case:

			// Before:
			//
			//    
			//      /
			// ----/
			//
			// Register the south-west rail first, followed by the north rail.
			//      
			//         |   Block 1
			//         |
			// 
			//        
			//
			//      /
			// ----/        Block 0
			//
			// After:
			//
			//         |    Block 1
			//         | 
			//      ______
			//         |
			//         |
			//         /     Block 0
			//        / 
			//
			//      /
			// ----/
			//
			// The curve must connect to the south-west rail,
			// while the NORTH splitter prevents connection to the north rail.
			//
			// So the southwest curve has a left neighbor located at SOUTHWEST CORNER
			// But it splits on the NORTH TILE
			//

			//so, in the end: do we have a left neighbor and do we dont have a leftSplit or is the LeftSplit Tile != from your neighbor tilepos?
			if (nt.first && (!leftSplitTile || (leftSplitTile.value() != nt.first.value())))
			{
				auto leftObj = m_mapTileMap.TryGetMapObject(nt.first.value(), kRAIL_LAYER);

				//Do we have a object on the left tile and is this object rail?
				if (auto leftRail = dynamic_cast<const SimpleRailObject *>(leftObj))
				{
					auto leftRailRightNeighborTile = leftRail->GetRightNeighbor(mapSize);
					auto leftRailRightSplitTile = leftRail->GetRightSplitTile(mapSize);

					// Check if the left rail connects to us and does not split at this connection.
					if (leftRailRightNeighborTile && (leftRailRightNeighborTile.value() == railPosition) && (!leftRailRightSplitTile || (leftRailRightSplitTile.value() != railPosition)))
					{
						//Yes, the rail on the left side connects to us...						
						blockIndex = leftRail->GetBlockIndex();
						auto &block = m_clBlockManager.GetBlock(blockIndex);

						//expand block
						block.SetRightTile(railPosition);
					}
				}
			}

			auto rightSplitTile = simpleRail->GetRightSplitTile(mapSize);

			//The same as left side: do we have a right neighbor and arent we a right splitter on the right that matches it?
			if (nt.second && (!rightSplitTile || (rightSplitTile.value() != nt.second.value())))
			{
				auto rightObj = m_mapTileMap.TryGetMapObject(nt.second.value(), kRAIL_LAYER);

				//Do we have a object on the righttile and is this object rail?
				if (auto rightRail = dynamic_cast<SimpleRailObject *>(rightObj))
				{
					auto rightRailRightNeighborTile = rightRail->GetLeftNeighbor(mapSize);

					//Check if the rightRail has a left neighbor and make sure that neighbor is us
					if(rightRailRightNeighborTile && (rightRailRightNeighborTile.value() == railPosition))
					{
						//Now check if the rightRail splits on the left tile that we are
						auto rightRailLeftSplitTile = rightRail->GetLeftSplitTile(mapSize);
						if (!rightRailLeftSplitTile || (rightRailLeftSplitTile.value() != railPosition))
						{
							//Yes, the rail on the right side connects to us...

							//Do we already have a block on the left side? If so, we need to merge the blocks
							if (blockIndex)
							{
								auto rightBlockIndex = rightRail->GetBlockIndex();
								auto &rightBlock = m_clBlockManager.GetBlock(rightBlockIndex);								

								this->UpdateRailSequenceBlock(rightRail, blockIndex, rightBlock.GetRightTile());
								m_clBlockManager.ReleaseBlock(rightBlockIndex);
							}
							else
							{
								//we do not connect to anything on left, so simple use the right side block
								blockIndex = rightRail->GetBlockIndex();
								auto &block = m_clBlockManager.GetBlock(blockIndex);

								//expand block
								block.SetLeftTile(railPosition);
							}
						}
					}
				}
			}

			if (!blockIndex)
			{
				//create a new block
				blockIndex = m_clBlockManager.TryAllocBlock(railPosition, railPosition);

				[[unlikely]]
				if (!blockIndex)
				{
					this->TryUnregisterRail(simpleRail->GetPosition());

					throw std::runtime_error("[Panel::RegisterRail] Failed to alloc new block");
				}
			}

			simpleRail->SetBlockIndex(blockIndex);
		}

		return *ptr;
	}

	std::unique_ptr<RailObject> Panel::TryUnregisterRail(const TileCoord_t &position)
	{	
		auto *obj = m_mapTileMap.TryGetMapObject(position, kRAIL_LAYER);

		if (auto *simpleRail = dynamic_cast<SimpleRailObject *>(obj))
		{
			auto nt = simpleRail->GetNeighborTiles(m_mapTileMap.GetSize());
			auto blockIndex = simpleRail->GetBlockIndex();

			std::optional<TileCoord_t> originalBlockRightTile;
			bool blockStillInUse = false;

			if (nt.first)
			{
				auto leftNeighbor = m_mapTileMap.TryGetMapObject(nt.first.value(), kRAIL_LAYER);
				auto leftRail = dynamic_cast<const SimpleRailObject *>(leftNeighbor);
				if (leftRail)
				{
					auto leftRailBlockIndex = leftRail->GetBlockIndex();
					if (leftRailBlockIndex == blockIndex)
					{
						auto &block = m_clBlockManager.GetBlock(blockIndex);
						originalBlockRightTile = block.GetRightTile();

						//left side use the same block, so we need to shrink the block to the left side
						block.SetRightTile(leftRail->GetPosition());
						blockStillInUse = true;
					}
				}
			}

			if (nt.second)
			{
				auto rightNeighbor = m_mapTileMap.TryGetMapObject(nt.second.value(), kRAIL_LAYER);
				auto rightRail = dynamic_cast<SimpleRailObject *>(rightNeighbor);

				if (rightRail)
				{
					auto rightRailBlockIndex = rightRail->GetBlockIndex();

					if (rightRailBlockIndex == blockIndex)
					{
						//right side use the same block

						//If left side not using the block?
						if (!originalBlockRightTile)
						{
							//left side does not use the same block, so we can simple shrink the block to the right side
							m_clBlockManager.GetBlock(blockIndex).SetLeftTile(rightRail->GetPosition());
							blockStillInUse = true;
						}
						else
						{
							auto newBlockIndex = m_clBlockManager.TryAllocBlock(rightRail->GetPosition(), rightRail->GetPosition());

							[[unlikely]]
							if (!newBlockIndex)
							{
								//block allocation failed, restore the block to the original state and fail...
								auto &block = m_clBlockManager.GetBlock(blockIndex);
								block.SetRightTile(originalBlockRightTile.value());								

								//fail...
								return nullptr;
							}


							//got a new block, update the right side rail tiles to use it
							this->UpdateRailSequenceBlock(rightRail, newBlockIndex, originalBlockRightTile.value());
						}
					}
				}
			}	

			if(!blockStillInUse)
			{
				m_clBlockManager.ReleaseBlock(blockIndex);
			}
		}

		auto tmp = m_mapTileMap.TryUnregisterObject(position, kRAIL_LAYER);
		return std::unique_ptr<RailObject>(static_cast<RailObject *>(tmp.release()));
	}

	bool Panel::IsRailTileOccupied(const TileCoord_t &position) const noexcept
	{
		return m_mapTileMap.IsTileOccupied(position, kRAIL_LAYER);
	}

	void Panel::RegisterTempObject(std::unique_ptr<MapObject> object)
	{
		m_mapTileMap.RegisterObject(std::move(object), kTEMP_LAYER);
	}

	std::unique_ptr<MapObject> Panel::UnregisterTempObject(const MapObject& object)
	{
		return m_mapTileMap.UnregisterObject(object, kTEMP_LAYER);
	}

	void Panel::SetTempObjectPosition(MapObject& object, const TileCoord_t& newPosition)
	{		
		auto obj = this->UnregisterTempObject(object);
		
		obj->SetPosition(newPosition);

		this->RegisterTempObject(std::move(obj));
	}

	const BlockIndex Panel::TryGetBlockAt(const TileCoord_t &position) const
	{
		auto obj = m_mapTileMap.TryGetMapObject(position, kRAIL_LAYER);

		if (auto railObj = dynamic_cast<const SimpleRailObject *>(obj))
		{
			return railObj->GetBlockIndex();			
		}

		return {};
	}

	void Panel::Save(JsonOutputStream_t &stream) const
	{
		{
			auto tileMapObj = stream.AddObject("tileMap");

			m_mapTileMap.Save(tileMapObj);
		}

		{
			auto blocksObj = stream.AddObject("blocks");

			m_clBlockManager.Save(blocksObj);
		}

		stream.AddStringValue("name", m_strName);
	}

	void Panel::Load(const rapidjson::Value &data)
	{
		m_mapTileMap.Load(data["tileMap"]);

		m_strName = data["name"].GetString();
	}
}
