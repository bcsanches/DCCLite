#include <gtest/gtest.h>

#include "Block.h"
#include "Panel.h"
#include "RailObject.h"

using namespace LitePanel;

static const RailLink g_lnkWestBound{ ObjectAngles::EAST, ObjectAngles::WEST };
static const RailLink g_lnkLeftCurveNorthEast{ ObjectAngles::WEST, ObjectAngles::NORTHEAST };
static const RailLink g_lnkNorthBound{ ObjectAngles::NORTH, ObjectAngles::SOUTH };

TEST(PanelUnitTest, RegisterSingleRailCreatesBlock)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t position{ 4, 5 };

	auto &rail = panel.RegisterRail(std::make_unique<SimpleRailObject>(position, g_lnkWestBound));

	ASSERT_TRUE(rail.GetBlockIndex());

	auto &block = panel.GetBlock(rail.GetBlockIndex());

	ASSERT_EQ(block.GetLeftTile(), position);
	ASSERT_EQ(block.GetRightTile(), position);	
}

// Before:
//     L
//   ----
//
// After:
//     L   R
//   -------
//       Same block
TEST(PanelUnitTest, RegisterRailToTheRightExpandsExistingBlock)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t leftPosition{ 4, 5 };
	const TileCoord_t rightPosition{ 5, 5 };

	const auto &leftRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition, g_lnkWestBound));
	 
	const auto originalBlockIndex = leftRail.GetBlockIndex();

	const auto &rightRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition, g_lnkWestBound));

	ASSERT_EQ(leftRail.GetBlockIndex(), rightRail.GetBlockIndex());
	ASSERT_EQ(leftRail.GetBlockIndex(), originalBlockIndex);

	const auto &block = panel.GetBlock(leftRail.GetBlockIndex());
	ASSERT_EQ(block.GetLeftTile(), leftRail.GetPosition());
	ASSERT_EQ(block.GetRightTile(), rightRail.GetPosition());	
}

// Before:
//     L
//   -- \
//
// After:
//     L   R
//   -- \  ----
//   Separate blocks
TEST(PanelUnitTest, RegisterRailToTheRightNoConnectionWithUnsuitableTrack)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t leftPosition{ 4, 5 };
	const TileCoord_t rightPosition{ 5, 5 };

	const auto &leftRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition, g_lnkLeftCurveNorthEast));

	const auto originalBlockIndex = leftRail.GetBlockIndex();

	const auto &rightRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition, g_lnkWestBound));

	//We made:
	//      
	//   -- \- 
	//

	ASSERT_NE(leftRail.GetBlockIndex(), rightRail.GetBlockIndex());
	ASSERT_EQ(leftRail.GetBlockIndex(), originalBlockIndex);	

	{
		const auto &block = panel.GetBlock(leftRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), leftRail.GetPosition());
		ASSERT_EQ(block.GetRightTile(), leftRail.GetPosition());
	}

	{
		const auto &block = panel.GetBlock(rightRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), rightRail.GetPosition());
		ASSERT_EQ(block.GetRightTile(), rightRail.GetPosition());
	}
}

// Before:
//     L
//   ----|
//
// After:
//     L   R
//   ----|----
//   Separate blocks
TEST(PanelUnitTest, RegisterRailToTheRightDoesNotConnectAcrossLeftRailRightSplitter)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t leftPosition{ 4, 5 };
	const TileCoord_t rightPosition{ 5, 5 };

	//make a block splitter on left side
	const auto &leftRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition, g_lnkWestBound, BlockSplitTypes::RIGHT));

	const auto originalBlockIndex = leftRail.GetBlockIndex();

	const auto &rightRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition, g_lnkWestBound));

	ASSERT_NE(leftRail.GetBlockIndex(), rightRail.GetBlockIndex());
	ASSERT_EQ(leftRail.GetBlockIndex(), originalBlockIndex);

	{
		const auto &block = panel.GetBlock(leftRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), leftRail.GetPosition());
		ASSERT_EQ(block.GetRightTile(), leftRail.GetPosition());
	}

	{
		const auto &block = panel.GetBlock(rightRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), rightRail.GetPosition());
		ASSERT_EQ(block.GetRightTile(), rightRail.GetPosition());
	}
}

// Before:
//     L
//   ----
//
// New Rail:
//          R
//        |----
// After:
//     L   R
//   ----|----
//   Separate blocks
TEST(PanelUnitTest, RegisterRailToTheRightDoesNotConnectAcrossNewRailLeftSplitter)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t leftPosition{ 4, 5 };
	const TileCoord_t rightPosition{ 5, 5 };

	const auto &leftRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition, g_lnkWestBound));

	const auto originalBlockIndex = leftRail.GetBlockIndex();

	// Make a block splitter on the left side of the new rail.
	const auto &rightRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition, g_lnkWestBound, BlockSplitTypes::LEFT));

	ASSERT_NE(leftRail.GetBlockIndex(), rightRail.GetBlockIndex());
	ASSERT_EQ(leftRail.GetBlockIndex(), originalBlockIndex);

	{
		const auto &block = panel.GetBlock(leftRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), leftRail.GetPosition());
		ASSERT_EQ(block.GetRightTile(), leftRail.GetPosition());
	}

	{
		const auto &block = panel.GetBlock(rightRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), rightRail.GetPosition());
		ASSERT_EQ(block.GetRightTile(), rightRail.GetPosition());
	}
}

// Before:
//         R
//       ----
//
// After:
//     L   R
//   -------
//       Same block
TEST(PanelUnitTest, RegisterRailToTheLeftExpandsExistingBlock)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t leftPosition{ 4, 5 };
	const TileCoord_t rightPosition{ 5, 5 };

	// Register the right rail first.
	const auto &rightRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition, g_lnkWestBound));

	const auto originalBlockIndex = rightRail.GetBlockIndex();

	// Now register a rail to its left.
	const auto &leftRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition, g_lnkWestBound));

	ASSERT_EQ(leftRail.GetBlockIndex(), rightRail.GetBlockIndex());
	ASSERT_EQ(leftRail.GetBlockIndex(), originalBlockIndex);

	const auto &block = panel.GetBlock(rightRail.GetBlockIndex());

	ASSERT_EQ(block.GetLeftTile(), leftPosition);
	ASSERT_EQ(block.GetRightTile(), rightPosition);
}

// Before:
//         R
//        / --
//
// After:
//     L   R
//   ---- / --
//   Separate blocks
TEST(PanelUnitTest, RegisterRailToTheLeftNoConnectionWithUnsuitableTrack)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t leftPosition{ 4, 5 };
	const TileCoord_t rightPosition{ 5, 5 };

	const auto &rightRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition, g_lnkWestBound));

	const auto originalBlockIndex = rightRail.GetBlockIndex();

	const auto &leftRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition, g_lnkLeftCurveNorthEast));

	ASSERT_NE(leftRail.GetBlockIndex(), rightRail.GetBlockIndex());
	ASSERT_EQ(rightRail.GetBlockIndex(), originalBlockIndex);

	{
		const auto &block = panel.GetBlock(leftRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), leftPosition);
		ASSERT_EQ(block.GetRightTile(), leftPosition);
	}

	{
		const auto &block = panel.GetBlock(rightRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), rightPosition);
		ASSERT_EQ(block.GetRightTile(), rightPosition);
	}
}

// Before:
//         R
//       |----
//
// After:
//     L   R
//   ----|----
//   Separate blocks
TEST(PanelUnitTest, RegisterRailToTheLeftAgainstBlockSplitterOnRightTile)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t leftPosition{ 4, 5 };
	const TileCoord_t rightPosition{ 5, 5 };

	const auto &rightRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition, g_lnkWestBound, BlockSplitTypes::LEFT));

	const auto originalBlockIndex = rightRail.GetBlockIndex();

	const auto &leftRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition, g_lnkWestBound));

	ASSERT_NE(leftRail.GetBlockIndex(), rightRail.GetBlockIndex());
	ASSERT_EQ(rightRail.GetBlockIndex(), originalBlockIndex);

	{
		const auto &block = panel.GetBlock(leftRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), leftPosition);
		ASSERT_EQ(block.GetRightTile(), leftPosition);
	}

	{
		const auto &block = panel.GetBlock(rightRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), rightPosition);
		ASSERT_EQ(block.GetRightTile(), rightPosition);
	}
}

// Before:
//         R
//       ----
//
// New Rail:
//     L
//   ----|
// 
// After:
//     L   R
//   ----|----
//   Separate blocks
TEST(PanelUnitTest, RegisterRailToTheLeftAgainstNewRailRightSplitter)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t leftPosition{ 4, 5 };
	const TileCoord_t rightPosition{ 5, 5 };

	const auto &rightRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition, g_lnkWestBound));

	const auto originalBlockIndex = rightRail.GetBlockIndex();

	const auto &leftRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition, g_lnkWestBound, BlockSplitTypes::RIGHT));

	ASSERT_NE(leftRail.GetBlockIndex(), rightRail.GetBlockIndex());
	ASSERT_EQ(rightRail.GetBlockIndex(), originalBlockIndex);

	{
		const auto &block = panel.GetBlock(leftRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), leftPosition);
		ASSERT_EQ(block.GetRightTile(), leftPosition);
	}

	{
		const auto &block = panel.GetBlock(rightRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), rightPosition);
		ASSERT_EQ(block.GetRightTile(), rightPosition);
	}
}

TEST(PanelUnitTest, RegisterHorizontalRailWithBothSidesSplitCreatesSeparateBlocks)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t leftPosition{ 3, 5 };
	const TileCoord_t centerPosition{ 4, 5 };
	const TileCoord_t rightPosition{ 5, 5 };

	// Before:
	//
	//   L       C       R
	//  ----|   ----   |----
	//
	// The left rail has a RIGHT splitter.
	const auto &leftRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition, g_lnkWestBound, BlockSplitTypes::RIGHT));

	// The right rail has a LEFT splitter.
	const auto &rightRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition, g_lnkWestBound, BlockSplitTypes::LEFT));

	// Register the center rail between them.
	const auto &centerRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(centerPosition, g_lnkWestBound));

	ASSERT_NE(leftRail.GetBlockIndex(), centerRail.GetBlockIndex());
	ASSERT_NE(centerRail.GetBlockIndex(), rightRail.GetBlockIndex());
	ASSERT_NE(leftRail.GetBlockIndex(), rightRail.GetBlockIndex());

	// Each rail must remain in its own block.
	for (const auto *rail : { &leftRail, &centerRail, &rightRail })
	{
		const auto &block = panel.GetBlock(rail->GetBlockIndex());

		ASSERT_EQ(block.GetLeftTile(), rail->GetPosition());
		ASSERT_EQ(block.GetRightTile(), rail->GetPosition());
	}
}

TEST(PanelUnitTest, RegisterRailAboveExpandsExistingVerticalBlock)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t upperPosition{ 4, 4 };
	const TileCoord_t lowerPosition{ 4, 5 };

	// Before:
	//
	//     R
	//     |
	//     |
	//     L
	//
	// Register the lower rail first.
	const auto &lowerRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(lowerPosition, g_lnkNorthBound));

	const auto originalBlockIndex = lowerRail.GetBlockIndex();

	// Now register the upper rail.
	const auto &upperRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(upperPosition, g_lnkNorthBound));

	// After:
	//
	//     R
	//     |
	//     |
	//     L
	//
	// Both rails must belong to the same block.
	ASSERT_EQ(upperRail.GetBlockIndex(), lowerRail.GetBlockIndex());
	ASSERT_EQ(upperRail.GetBlockIndex(), originalBlockIndex);

	const auto &block = panel.GetBlock(lowerRail.GetBlockIndex());

	ASSERT_EQ(block.GetLeftTile(), upperPosition);
	ASSERT_EQ(block.GetRightTile(), lowerPosition);
}

TEST(PanelUnitTest, RegisterRailBelowExpandsExistingVerticalBlock)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t upperPosition{ 4, 4 };
	const TileCoord_t lowerPosition{ 4, 5 };

	// Before:
	//
	//     U
	//     |
	//     |
	//
	// Register the upper rail first.
	const auto &upperRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(upperPosition, g_lnkNorthBound));

	const auto originalBlockIndex = upperRail.GetBlockIndex();

	// Now register the lower rail.
	const auto &lowerRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(lowerPosition, g_lnkNorthBound));

	// After:
	//
	//     U
	//     |
	//     |
	//     L
	//
	// Both rails must belong to the same block.
	ASSERT_EQ(upperRail.GetBlockIndex(), lowerRail.GetBlockIndex());
	ASSERT_EQ(upperRail.GetBlockIndex(), originalBlockIndex);

	const auto &block = panel.GetBlock(upperRail.GetBlockIndex());

	ASSERT_EQ(block.GetLeftTile(), upperPosition);
	ASSERT_EQ(block.GetRightTile(), lowerPosition);
}

static const RailLink g_lnkSouthWestToNorth{
	ObjectAngles::SOUTHWEST,
	ObjectAngles::NORTH
};

TEST(PanelUnitTest, RegisterCurveWithNorthSplitterDoesNotConnectToVerticalRailAbove)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t upperPosition{ 4, 4 };
	const TileCoord_t curvePosition{ 4, 5 };

	// Before:
	//
	//     |
	//     |
	//     | 
	//    
	//
	// Register the vertical rail first.
	const auto &upperRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(upperPosition, g_lnkNorthBound));

	const auto originalBlockIndex = upperRail.GetBlockIndex();

	// The curve has a NORTH splitter.
	const auto &curveRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(curvePosition, g_lnkSouthWestToNorth, BlockSplitTypes::LEFT));

	// After:
	//
	//     |
	//     |
	//     |
	//    ___
	//    / 
	//
	// The curve's NORTH connection is a block boundary.
	ASSERT_NE(upperRail.GetBlockIndex(), curveRail.GetBlockIndex());
	ASSERT_EQ(upperRail.GetBlockIndex(), originalBlockIndex);

	{
		const auto &block = panel.GetBlock(upperRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), upperPosition);
		ASSERT_EQ(block.GetRightTile(), upperPosition);
	}

	{
		const auto &block = panel.GetBlock(curveRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), curvePosition);
		ASSERT_EQ(block.GetRightTile(), curvePosition);
	}
}

TEST(PanelUnitTest, RegisterVerticalRailAboveCurveWithNorthSplitterDoesNotConnect)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t upperPosition{ 4, 4 };
	const TileCoord_t curvePosition{ 4, 5 };

	// Before:
	//
	//     
	//   _____
	//     |
	//    /
	//
	// Register the curve first.
	const auto &curveRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(curvePosition, g_lnkSouthWestToNorth, BlockSplitTypes::LEFT));

	const auto originalBlockIndex = curveRail.GetBlockIndex();

	// Now register the vertical rail above the curve.
	const auto &upperRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(upperPosition, g_lnkNorthBound));

	// After:
	//
	//     |
	//     |
	//   _____
	//     |
	//    /
	//
	// The curve's NORTH splitter prevents block connection.
	ASSERT_NE(curveRail.GetBlockIndex(), upperRail.GetBlockIndex());
	ASSERT_EQ(curveRail.GetBlockIndex(), originalBlockIndex);

	{
		const auto &block = panel.GetBlock(curveRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), curvePosition);
		ASSERT_EQ(block.GetRightTile(), curvePosition);
	}

	{
		const auto &block = panel.GetBlock(upperRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), upperPosition);
		ASSERT_EQ(block.GetRightTile(), upperPosition);
	}
}

// Before:
//
//     N
//     |
//     |
//     S
//
// After:
//
//     N
//     |
//     |
//     S   
//       /
//   ---/
// 
// The curve does not connect to the vertical rail.

TEST(PanelUnitTest, RegisterRailBelowWithUnsuitableTrackDoesNotConnect)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t upperPosition{ 4, 4 };
	const TileCoord_t lowerPosition{ 4, 5 };

	// Register the upper rail first.
	const auto &upperRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(upperPosition, g_lnkNorthBound));

	const auto originalBlockIndex = upperRail.GetBlockIndex();

	// The lower rail has incompatible geometry.
	const auto &lowerRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(lowerPosition, g_lnkLeftCurveNorthEast));

	// The rails must belong to separate blocks.
	ASSERT_NE(upperRail.GetBlockIndex(), lowerRail.GetBlockIndex());
	ASSERT_EQ(upperRail.GetBlockIndex(), originalBlockIndex);

	{
		const auto &block = panel.GetBlock(upperRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), upperPosition);
		ASSERT_EQ(block.GetRightTile(), upperPosition);
	}

	{
		const auto &block = panel.GetBlock(lowerRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), lowerPosition);
		ASSERT_EQ(block.GetRightTile(), lowerPosition);
	}
}

// Before:
//
//     N
//     |
//     |
//     S
//
// After:
//
//         /
//        /
//     ---
//     N
//     |
//     |
//     S
//
// The curve does not connect to the vertical rail.
TEST(PanelUnitTest, RegisterRailAboveWithUnsuitableTrackDoesNotConnect)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t upperPosition{ 4, 4 };
	const TileCoord_t lowerPosition{ 4, 5 };

	// Register the lower rail first.
	const auto &lowerRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(lowerPosition, g_lnkNorthBound));

	const auto originalBlockIndex = lowerRail.GetBlockIndex();

	// The upper rail has incompatible geometry.
	const auto &upperRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(upperPosition, g_lnkLeftCurveNorthEast));

	// The rails must belong to separate blocks.
	ASSERT_NE(upperRail.GetBlockIndex(), lowerRail.GetBlockIndex());
	ASSERT_EQ(lowerRail.GetBlockIndex(), originalBlockIndex);

	{
		const auto &block = panel.GetBlock(upperRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), upperPosition);
		ASSERT_EQ(block.GetRightTile(), upperPosition);
	}

	{
		const auto &block = panel.GetBlock(lowerRail.GetBlockIndex());
		ASSERT_EQ(block.GetLeftTile(), lowerPosition);
		ASSERT_EQ(block.GetRightTile(), lowerPosition);
	}
}

TEST(PanelUnitTest, RegisterRailBetweenTwoExistingBlocksMergesThem)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t leftPosition{ 3, 5 };
	const TileCoord_t centerPosition{ 4, 5 };
	const TileCoord_t rightPosition{ 5, 5 };

	// Before:
	//
	//   L       R
	//  ----     ----
	//  Block A  Block B
	//
	// Register the left rail.
	const auto &leftRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition, g_lnkWestBound));

	const auto leftBlockIndex = leftRail.GetBlockIndex();

	// Register the right rail.
	const auto &rightRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition, g_lnkWestBound));

	const auto rightBlockIndex = rightRail.GetBlockIndex();

	ASSERT_NE(leftBlockIndex, rightBlockIndex);

	// Now register the center rail, connecting both blocks.
	const auto &centerRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(centerPosition, g_lnkWestBound));

	// After:
	//
	//   L   C   R
	//  -----------
	//     Block A
	//
	// All rails must belong to the left block.
	ASSERT_EQ(centerRail.GetBlockIndex(), leftBlockIndex);
	ASSERT_EQ(rightRail.GetBlockIndex(), leftBlockIndex);

	const auto &block = panel.GetBlock(leftBlockIndex);

	ASSERT_EQ(block.GetLeftTile(), leftPosition);
	ASSERT_EQ(block.GetRightTile(), rightPosition);
}