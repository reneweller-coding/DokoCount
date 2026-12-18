/** @file Focus.h
 *  @brief The gamepad's focus: which box comes next in a direction (spatial navigation), without raylib.
 *
 *  The screens register every box that can be tapped; the D-pad moves the focus to the nearest box in the direction
 *  pressed. Cards of the hand are special: left and right go from card to card along the hand, up and down leave the
 *  hand for the buttons. The tests (tests/test_focus.cpp) run this without a window.
 *
 *  @author DokoCount
 */
#pragma once

#include <vector>

namespace app
{

/** A box the focus can go to, in canvas units. */
struct FocusBoxT
{
    float m_x    = 0.0f;  ///< the left edge
    float m_y    = 0.0f;  ///< the top
    float m_w    = 0.0f;  ///< the width
    float m_h    = 0.0f;  ///< the height
    bool  m_card = false; ///< a card of the hand (left and right stay in the hand, up and down leave it)
};

/** @brief The box the focus goes to from a box in a direction.
 *
 *  A box counts when its centre lies ahead in the direction; boxes whose span across the direction overlaps the
 *  start's come first, then the nearest. From a card, left and right only look at the cards of the same row, up and
 *  down first at the boxes that are no cards. Down from a button with nothing below it goes into the hand (the card
 *  nearest beside it), so the hand is always reached from the buttons.
 *  @param[in] boxes the boxes
 *  @param[in] from the box the focus is on
 *  @param[in] dx -1 left, 1 right, 0 neither
 *  @param[in] dy -1 up, 1 down, 0 neither
 *  @return the box to go to, or from when there is none in that direction
 */
int nextFocus( const std::vector<FocusBoxT> &boxes, int from, int dx, int dy );

/** @brief The box whose centre lies nearest a point (to find the focus again when the boxes moved).
 *  @param[in] boxes the boxes
 *  @param[in] x the point's x
 *  @param[in] y the point's y
 *  @return the box, or -1 when there are none
 */
int nearestFocus( const std::vector<FocusBoxT> &boxes, float x, float y );

/** @brief The card the shoulder buttons go to: the next card of the hand to the left or right, or from a box that is
 *         no card the hand's first (right) or last (left) card.
 *  @param[in] boxes the boxes
 *  @param[in] from the box the focus is on
 *  @param[in] dx -1 left, 1 right
 *  @return the card to go to, or from when there is none
 */
int nextCard( const std::vector<FocusBoxT> &boxes, int from, int dx );

/** @brief The box Tab (dir 1) or Shift+Tab (dir -1) goes to: the next in reading order (rows from the top, each from
 *         the left), round at the ends.
 *  @param[in] boxes the boxes
 *  @param[in] from the box the focus is on (-1: none yet)
 *  @param[in] dir 1 forward, -1 back
 *  @return the box, -1 when there are none
 */
int tabFocus( const std::vector<FocusBoxT> &boxes, int from, int dir );

} // namespace app
