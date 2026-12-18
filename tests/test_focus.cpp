/** @file test_focus.cpp
 *  @brief Tests of the gamepad's focus: the next box in a direction, the cards of the hand, finding the focus again.
 *  @author DokoCount
 */
#include "doctest.h"

#include "app/Focus.h"

using namespace app;

namespace
{

/** @brief A box that is no card.
 *  @param[in] x the left edge
 *  @param[in] y the top
 *  @param[in] w the width
 *  @param[in] h the height
 *  @return the box
 */
FocusBoxT box( float x, float y, float w, float h )
{
    return { x, y, w, h, false };
}

/** @brief A card of the hand (a strip 50 wide, 150 high, at the height 900).
 *  @param[in] x the left edge
 *  @return the box
 */
FocusBoxT card( float x )
{
    return { x, 900.0f, 50.0f, 150.0f, true };
}

} // namespace

/** @brief Test: a grid of buttons: each direction to its neighbour, nothing further at the edges. */
TEST_CASE( "focus: a grid of buttons" )
{
    // 0 1
    // 2 3
    const std::vector<FocusBoxT> grid = { box( 0, 0, 100, 50 ), box( 200, 0, 100, 50 ), box( 0, 100, 100, 50 ),
                                          box( 200, 100, 100, 50 ) };
    CHECK( nextFocus( grid, 0, 1, 0 ) == 1 );
    CHECK( nextFocus( grid, 0, 0, 1 ) == 2 );
    CHECK( nextFocus( grid, 3, -1, 0 ) == 2 );
    CHECK( nextFocus( grid, 3, 0, -1 ) == 1 );
    // Nothing further: the focus stays.
    CHECK( nextFocus( grid, 0, -1, 0 ) == 0 );
    CHECK( nextFocus( grid, 0, 0, -1 ) == 0 );
    CHECK( nextFocus( grid, 3, 1, 0 ) == 3 );
    // No direction, no focus yet, no boxes.
    CHECK( nextFocus( grid, 2, 0, 0 ) == 2 );
    CHECK( nextFocus( grid, -1, 1, 0 ) == 0 );
    CHECK( nextFocus( {}, 0, 1, 0 ) == -1 );
}

/** @brief Test: boxes in line come before nearer ones beside; up and down do not jump far to the side. */
TEST_CASE( "focus: boxes in line come before nearer ones beside" )
{
    // A wide row on top, a button far below it in line and one nearer but off to the side.
    const std::vector<FocusBoxT> boxes = { box( 0, 0, 200, 50 ), box( 50, 400, 100, 50 ), box( 400, 120, 100, 50 ) };
    CHECK( nextFocus( boxes, 0, 0, 1 ) == 1 );
    // Of three buttons below a wide row, the nearest row first, then the middle of it.
    const std::vector<FocusBoxT> row = { box( 0, 0, 660, 90 ),   box( 0, 200, 210, 70 ), box( 220, 200, 210, 70 ),
                                         box( 440, 200, 210, 70 ), box( 220, 300, 210, 70 ) };
    CHECK( nextFocus( row, 0, 0, 1 ) == 2 );
    CHECK( nextFocus( row, 2, 0, 1 ) == 4 );
    CHECK( nextFocus( row, 3, 0, -1 ) == 0 );
    // Up and down do not jump far to the side: a button above, but 400 to the left.
    const std::vector<FocusBoxT> apart = { box( 0, 0, 100, 50 ), box( 500, 200, 100, 50 ) };
    CHECK( nextFocus( apart, 1, 0, -1 ) == 1 );
    CHECK( nextFocus( apart, 1, -1, 0 ) == 0 );
}

/** @brief Test: the cards of the hand: left and right along it, up and down out of it, the shoulder buttons. */
TEST_CASE( "focus: the cards of the hand" )
{
    // Two buttons above the hand, four cards, one button below.
    const std::vector<FocusBoxT> boxes = { box( 0, 700, 300, 80 ), box( 400, 700, 300, 80 ), card( 100 ), card( 150 ),
                                           card( 200 ),            card( 250 ),            box( 200, 1100, 300, 80 ) };
    // Left and right go along the hand and stop at its ends.
    CHECK( nextFocus( boxes, 2, 1, 0 ) == 3 );
    CHECK( nextFocus( boxes, 3, 1, 0 ) == 4 );
    CHECK( nextFocus( boxes, 4, -1, 0 ) == 3 );
    CHECK( nextFocus( boxes, 5, 1, 0 ) == 5 );
    CHECK( nextFocus( boxes, 2, -1, 0 ) == 2 );
    // Up and down leave the hand for the buttons.
    CHECK( nextFocus( boxes, 2, 0, -1 ) == 0 );
    CHECK( nextFocus( boxes, 5, 0, -1 ) == 0 );
    CHECK( nextFocus( boxes, 4, 0, 1 ) == 6 );
    // From a button down into the hand: a card below it (of two equally near, the first).
    CHECK( nextFocus( boxes, 0, 0, 1 ) == 2 );
    // The shoulder buttons: along the hand, or into it from a button.
    CHECK( nextCard( boxes, 3, 1 ) == 4 );
    CHECK( nextCard( boxes, 3, -1 ) == 2 );
    CHECK( nextCard( boxes, 5, 1 ) == 5 );
    CHECK( nextCard( boxes, 0, 1 ) == 2 );
    CHECK( nextCard( boxes, 6, -1 ) == 5 );
    CHECK( nextCard( { box( 0, 0, 10, 10 ) }, 0, 1 ) == 0 );
}

/** @brief Test: the focus is found again after the boxes moved. */
TEST_CASE( "focus: found again after the boxes moved" )
{
    const std::vector<FocusBoxT> boxes = { box( 0, 0, 100, 50 ), box( 0, 100, 100, 50 ), box( 0, 200, 100, 50 ) };
    CHECK( nearestFocus( boxes, 50, 130 ) == 1 );
    CHECK( nearestFocus( boxes, 500, 900 ) == 2 );
    CHECK( nearestFocus( {}, 0, 0 ) == -1 );
}

/** @brief Test: focus: left and right stay in their row. */
TEST_CASE( "focus: left and right stay in their row" )
{
    // Three wide cards in a row, six tiles below them: right from the middle card is the right card, not the nearer
    // tile below; from the last card of the row it goes down to the tiles only when nothing is ahead.
    const std::vector<FocusBoxT> boxes = { box( 0, 300, 360, 70 ),    box( 375, 300, 360, 70 ),
                                           box( 750, 300, 360, 70 ),  box( 0, 415, 170, 130 ),
                                           box( 185, 415, 170, 130 ), box( 370, 415, 170, 130 ),
                                           box( 555, 415, 170, 130 ), box( 740, 415, 170, 130 ),
                                           box( 925, 415, 170, 130 ) };
    CHECK( nextFocus( boxes, 1, 1, 0 ) == 2 );
    CHECK( nextFocus( boxes, 1, -1, 0 ) == 0 );
    CHECK( nextFocus( boxes, 2, 1, 0 ) == 8 );
    CHECK( nextFocus( boxes, 4, 1, 0 ) == 5 );
}
