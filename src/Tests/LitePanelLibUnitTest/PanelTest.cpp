#include <gtest/gtest.h>

#include "Block.h"
#include "Panel.h"
#include "RailObject.h"

using namespace LitePanel;

static const RailLink g_lnkWestBound{ ObjectAngles::EAST, ObjectAngles::WEST };
static const RailLink g_lnkLeftCurveNorthEast{ ObjectAngles::WEST, ObjectAngles::NORTHEAST };
static const RailLink g_lnkNorthBound{ ObjectAngles::NORTH, ObjectAngles::SOUTH };
static const RailLink g_lnkLeftCurveSouth{ ObjectAngles::SOUTH, ObjectAngles::NORTHWEST };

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

TEST(PanelUnitTest, RegisterRailBetweenTwoExistingBlocksReleasesMergedBlock)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t leftPosition{ 3, 5 };
	const TileCoord_t centerPosition{ 4, 5 };
	const TileCoord_t rightPosition{ 5, 5 };
	const TileCoord_t isolatedPosition{ 8, 8 };

	// Create two independent blocks.
	const auto &leftRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition, g_lnkWestBound));
	const auto &rightRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition, g_lnkWestBound));

	const auto leftBlockIndex = leftRail.GetBlockIndex();
	const auto rightBlockIndex = rightRail.GetBlockIndex();

	ASSERT_NE(leftBlockIndex, rightBlockIndex);

	// Connect both blocks by registering the center rail.
	const auto &centerRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(centerPosition, g_lnkWestBound));

	ASSERT_EQ(centerRail.GetBlockIndex(), leftBlockIndex);
	ASSERT_EQ(rightRail.GetBlockIndex(), leftBlockIndex);

	// Register an isolated rail. The released block slot should be reused.
	const auto &isolatedRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(isolatedPosition, g_lnkWestBound));

	ASSERT_EQ(isolatedRail.GetBlockIndex(), rightBlockIndex);

	const auto &isolatedBlock = panel.GetBlock(isolatedRail.GetBlockIndex());

	ASSERT_EQ(isolatedBlock.GetLeftTile(), isolatedPosition);
	ASSERT_EQ(isolatedBlock.GetRightTile(), isolatedPosition);
}


TEST(PanelUnitTest, RegisterRailBetweenBlocksMergesBlockWithMultipleRails)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t leftPosition{ 3, 5 };
	const TileCoord_t centerPosition{ 4, 5 };
	const TileCoord_t rightPosition1{ 5, 5 };
	const TileCoord_t rightPosition2{ 6, 5 };
	const TileCoord_t rightPosition3{ 7, 5 };

	// Before:
	//
	//   L   C       R1  R2  R3
	//  ----     ----------------
	//  Block A       Block B
	//
	// Create the left block.
	const auto &leftRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition, g_lnkWestBound));

	const auto leftBlockIndex = leftRail.GetBlockIndex();

	// Create the right block, registering rails from right to left.
	const auto &rightRail3 = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition3, g_lnkWestBound));

	const auto &rightRail2 = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition2, g_lnkWestBound));

	const auto &rightRail1 = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition1, g_lnkWestBound));

	const auto rightBlockIndex = rightRail1.GetBlockIndex();

	ASSERT_NE(leftBlockIndex, rightBlockIndex);

	ASSERT_EQ(rightRail2.GetBlockIndex(), rightBlockIndex);
	ASSERT_EQ(rightRail3.GetBlockIndex(), rightBlockIndex);

	// Now register the center rail, connecting both blocks.
	const auto &centerRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(centerPosition, g_lnkWestBound));

	// After:
	//
	//   L   C   R1  R2  R3
	//  --------------------
	//         Block A
	//
	// All rails must belong to the left block.
	ASSERT_EQ(leftRail.GetBlockIndex(), leftBlockIndex);
	ASSERT_EQ(centerRail.GetBlockIndex(), leftBlockIndex);
	ASSERT_EQ(rightRail1.GetBlockIndex(), leftBlockIndex);
	ASSERT_EQ(rightRail2.GetBlockIndex(), leftBlockIndex);
	ASSERT_EQ(rightRail3.GetBlockIndex(), leftBlockIndex);

	const auto &block = panel.GetBlock(leftBlockIndex);

	ASSERT_EQ(block.GetLeftTile(), leftPosition);
	ASSERT_EQ(block.GetRightTile(), rightPosition3);
}

TEST(PanelUnitTest, RegisterRailBetweenBlocksMergesIntoLargerLeftBlock)
{
	Panel panel({ 12, 10 }, "Test");

	const TileCoord_t leftPosition1{ 2, 5 };
	const TileCoord_t leftPosition2{ 3, 5 };
	const TileCoord_t leftPosition3{ 4, 5 };
	const TileCoord_t centerPosition{ 5, 5 };
	const TileCoord_t rightPosition{ 6, 5 };

	// Before:
	//
	//   L1  L2  L3  C   R
	//  --------------  ----
	//       Block A    Block B
	//
	// Create the left block with three rails.
	const auto &leftRail1 = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition1, g_lnkWestBound));

	const auto leftBlockIndex = leftRail1.GetBlockIndex();

	const auto &leftRail2 = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition2, g_lnkWestBound));

	const auto &leftRail3 = panel.RegisterRail(std::make_unique<SimpleRailObject>(leftPosition3, g_lnkWestBound));

	ASSERT_EQ(leftRail2.GetBlockIndex(), leftBlockIndex);
	ASSERT_EQ(leftRail3.GetBlockIndex(), leftBlockIndex);

	// Create the right block with a single rail.
	const auto &rightRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(rightPosition, g_lnkWestBound));

	const auto rightBlockIndex = rightRail.GetBlockIndex();

	ASSERT_NE(leftBlockIndex, rightBlockIndex);

	// Connect both blocks by registering the center rail.
	const auto &centerRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(centerPosition, g_lnkWestBound));

	// After:
	//
	//   L1  L2  L3  C   R
	//  -------------------
	//          Block A
	//
	// All rails must belong to the original left block.
	ASSERT_EQ(leftRail1.GetBlockIndex(), leftBlockIndex);
	ASSERT_EQ(leftRail2.GetBlockIndex(), leftBlockIndex);
	ASSERT_EQ(leftRail3.GetBlockIndex(), leftBlockIndex);
	ASSERT_EQ(centerRail.GetBlockIndex(), leftBlockIndex);
	ASSERT_EQ(rightRail.GetBlockIndex(), leftBlockIndex);

	const auto &block = panel.GetBlock(leftBlockIndex);

	ASSERT_EQ(block.GetLeftTile(), leftPosition1);
	ASSERT_EQ(block.GetRightTile(), rightPosition);
}

TEST(PanelUnitTest, RegisterVerticalRailBetweenTwoExistingBlocksMergesThem)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t upperPosition{ 4, 2 };
	const TileCoord_t centerPosition{ 4, 3 };
	const TileCoord_t lowerPosition{ 4, 4 };

	// Register the upper rail.
	const auto &upperRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(upperPosition, g_lnkNorthBound));

	const auto upperBlockIndex = upperRail.GetBlockIndex();

	// Register the lower rail.
	const auto &lowerRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(lowerPosition, g_lnkNorthBound));

	const auto lowerBlockIndex = lowerRail.GetBlockIndex();

	ASSERT_NE(upperBlockIndex, lowerBlockIndex);

	// Insert the center rail, connecting both blocks.
	const auto &centerRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(centerPosition, g_lnkNorthBound));

	// All rails must belong to the upper block.
	ASSERT_EQ(upperRail.GetBlockIndex(), upperBlockIndex);
	ASSERT_EQ(centerRail.GetBlockIndex(), upperBlockIndex);
	ASSERT_EQ(lowerRail.GetBlockIndex(), upperBlockIndex);

	// The resulting block must span the complete vertical section.
	const auto &block = panel.GetBlock(upperBlockIndex);

	ASSERT_EQ(block.GetLeftTile(), upperPosition);
	ASSERT_EQ(block.GetRightTile(), lowerPosition);

	// The absorbed block must have been released.
	ASSERT_THROW( panel.GetBlock(lowerBlockIndex), std::exception);
}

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
TEST(PanelUnitTest, RegisterCurveWithNorthSplitterConnectsSouthWestRail)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t southWestPosition{ 3, 5 };
	const TileCoord_t curvePosition{ 4, 4 };
	const TileCoord_t northPosition{ 4, 3 };

	// Register the south-west rail first.
	const auto &southWestRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(southWestPosition, g_lnkLeftCurveNorthEast));

	const auto southWestBlockIndex = southWestRail.GetBlockIndex();

	// Register the north rail.
	const auto &northRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(northPosition, g_lnkNorthBound));

	const auto northBlockIndex = northRail.GetBlockIndex();

	ASSERT_NE(southWestBlockIndex, northBlockIndex);

	// Register the curve last, with a splitter on its NORTH connection.
	const auto &curveRail = panel.RegisterRail(std::make_unique<SimpleRailObject>(curvePosition, g_lnkSouthWestToNorth, BlockSplitTypes::LEFT));

	// The curve must connect to the south-west rail.
	ASSERT_EQ(curveRail.GetBlockIndex(), southWestBlockIndex);

	// The NORTH splitter must prevent connection to the north rail.
	ASSERT_NE(curveRail.GetBlockIndex(), northRail.GetBlockIndex());

	// The resulting block must span both connected rails.
	const auto &block = panel.GetBlock(southWestBlockIndex);

	ASSERT_EQ(block.GetLeftTile(), southWestPosition);
	ASSERT_EQ(block.GetRightTile(), curvePosition);
}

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
// 
// Third:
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
// Fourth:
//
//         3    |    Block 1
//              | 
//           ______
//              |
//              |
//         2    /     Block 0
//             / 
//
//   0    1  /
// ---- ----/
// 
// The above numbers indicates the tiles sequence for orientation
//
// The curve must connect to the south-west rail,
// while the NORTH splitter prevents connection to the north rail.
TEST(PanelUnitTest, RegisterVerticalRailAboveExistingCurveWithNorthSplitterAndMerge)
{
	Panel panel({ 10, 10 }, "Test");

	const TileCoord_t curvePosition{ 4, 4 };
	const TileCoord_t upperPosition{ 4, 3 };
	const TileCoord_t position_1{ 3, 5 };
	const TileCoord_t position_0{ 2, 5 };

	// 1. Register the curve first (tile 2 on above map), with a NORTH splitter.
	const auto &curveRail_2 = panel.RegisterRail(std::make_unique<SimpleRailObject>(curvePosition, g_lnkSouthWestToNorth, BlockSplitTypes::LEFT));
	const auto curveBlockIndex_2 = curveRail_2.GetBlockIndex();

	// 2. Register the vertical rail above the curve.
	const auto &upperVerticalRail_3 = panel.RegisterRail(std::make_unique<SimpleRailObject>(upperPosition, g_lnkNorthBound));
	const auto upperVerticalRailBlockIndex_3 = upperVerticalRail_3.GetBlockIndex();

	// The NORTH splitter must prevent the connection.
	ASSERT_NE(curveBlockIndex_2, upperVerticalRailBlockIndex_3);

	// 3. Register a rail farther southwest.
	const auto &horizontalRail_0 = panel.RegisterRail(std::make_unique<SimpleRailObject>(position_0, g_lnkWestBound));
	const auto horizontalRailBlockIndex_0 = horizontalRail_0.GetBlockIndex();

	ASSERT_NE(curveBlockIndex_2, horizontalRailBlockIndex_0);
	ASSERT_NE(upperVerticalRailBlockIndex_3, horizontalRailBlockIndex_0);

	// 4. Register the intermediate tile.
	// It connects the existing curve and the previously registered rail.
	const auto &firstCurveRail_1 = panel.RegisterRail(std::make_unique<SimpleRailObject>(position_1, g_lnkLeftCurveNorthEast));

	//The curve blockIndex now has changed, as the new tile is using the tile on the far left
	// The intermediate rail must merge both blocks.
	ASSERT_EQ(firstCurveRail_1.GetBlockIndex(), horizontalRailBlockIndex_0);
	ASSERT_EQ(curveRail_2.GetBlockIndex(), horizontalRailBlockIndex_0);

	// The upper rail must remain isolated.
	ASSERT_EQ(upperVerticalRail_3.GetBlockIndex(), upperVerticalRailBlockIndex_3);

	// Verify the resulting merged block.
	const auto &mergedBlock = panel.GetBlock(horizontalRailBlockIndex_0);

	ASSERT_EQ(mergedBlock.GetLeftTile(), horizontalRail_0.GetPosition());
	ASSERT_EQ(mergedBlock.GetRightTile(), curveRail_2.GetPosition());

	// Verify that the upper rail still has its own block.
	const auto &upperBlock = panel.GetBlock(upperVerticalRailBlockIndex_3);

	ASSERT_EQ(upperBlock.GetLeftTile(), upperPosition);
	ASSERT_EQ(upperBlock.GetRightTile(), upperPosition);
}


TEST(PanelUnitTest, RegisterRailBelowCurveWithSouthSplitterDoesNotConnect)
{
	Panel panel({ 10, 10 }, "Test");

	auto &mapSize = panel.GetTileMap().GetSize();

	const TileCoord_t curvePosition{ 4, 4 };
	const TileCoord_t lowerPosition{ 4, 5 };

	const auto &curveRail = static_cast<SimpleRailObject &>(panel.RegisterRail(std::make_unique<SimpleRailObject>(curvePosition, g_lnkLeftCurveSouth, BlockSplitTypes::RIGHT)));
	const auto curveBlockIndex = curveRail.GetBlockIndex();

	//Not sure if this is right...
	ASSERT_EQ(curveRail.GetRightNeighbor(mapSize).value(), lowerPosition);

	const auto &lowerRail = panel.RegisterRail(std::make_unique<SimpleRailObject>( lowerPosition, g_lnkNorthBound));

	ASSERT_NE(curveRail.GetBlockIndex(), lowerRail.GetBlockIndex());
	ASSERT_EQ(curveRail.GetBlockIndex(), curveBlockIndex);

	const auto &curveBlock = panel.GetBlock(curveBlockIndex);

	ASSERT_EQ(curveBlock.GetLeftTile(), curvePosition);
	ASSERT_EQ(curveBlock.GetRightTile(), curvePosition);

	const auto &lowerBlock = panel.GetBlock(lowerRail.GetBlockIndex());

	ASSERT_EQ(lowerBlock.GetLeftTile(), lowerPosition);
	ASSERT_EQ(lowerBlock.GetRightTile(), lowerPosition);
}
