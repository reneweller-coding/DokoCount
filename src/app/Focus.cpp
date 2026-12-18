/** @file Focus.cpp
 *  @brief The gamepad's focus: which box comes next in a direction.
 *  @author DokoCount
 */
#include "app/Focus.h"

#include <algorithm>
#include <cmath>

namespace app
{

namespace
{

constexpr float MaxSideGap = 300.0f; ///< up and down skip boxes further to the side than this (canvas units)
constexpr float SideStep   = 2000.0f; ///< left and right go to another row only when the start's row has no box ahead

/** @brief The gap between two spans on a line (0 when they overlap).
 *  @param[in] a0 the first span's start
 *  @param[in] a1 its end
 *  @param[in] b0 the second span's start
 *  @param[in] b1 its end
 *  @return the gap
 */
float gapBetween( float a0, float a1, float b0, float b1 )
{
    return std::max( 0.0f, std::max( a0, b0 ) - std::min( a1, b1 ) );
}

/** @brief Whether two boxes lie in the same row (their centres closer than half the first's height).
 *  @param[in] a the first box
 *  @param[in] b the second box
 *  @return true then
 */
bool sameRow( const FocusBoxT &a, const FocusBoxT &b )
{
    return std::fabs( ( a.m_y + a.m_h * 0.5f ) - ( b.m_y + b.m_h * 0.5f ) ) < a.m_h * 0.5f;
}

/** @brief The best box ahead of a box in a direction.
 *  @param[in] boxes the boxes
 *  @param[in] from the start
 *  @param[in] dx the direction's x
 *  @param[in] dy the direction's y
 *  @param[in] only 0 any box, 1 only cards of the start's row, 2 only boxes that are no cards
 *  @return the box, or -1 when none lies ahead
 */
int bestAhead( const std::vector<FocusBoxT> &boxes, int from, int dx, int dy, int only )
{
    const FocusBoxT &s     = boxes[ from ];
    const float      sx    = s.m_x + s.m_w * 0.5f;
    const float      sy    = s.m_y + s.m_h * 0.5f;
    int              best  = -1;
    float            score = 0.0f;
    for ( size_t i = 0; i < boxes.size(); ++i )
    {
        const FocusBoxT &b = boxes[ i ];
        if ( static_cast<int>( i ) == from || ( only == 1 && ( !b.m_card || !sameRow( s, b ) ) ) ||
             ( only == 2 && b.m_card ) )
            continue;
        const float cx    = b.m_x + b.m_w * 0.5f - sx;
        const float cy    = b.m_y + b.m_h * 0.5f - sy;
        const float along = cx * dx + cy * dy;
        if ( along <= 4.0f )
            continue;
        // Boxes in line with the start come first; the offset of the centres decides between equals.
        const float gap    = dx != 0 ? gapBetween( s.m_y, s.m_y + s.m_h, b.m_y, b.m_y + b.m_h )
                                     : gapBetween( s.m_x, s.m_x + s.m_w, b.m_x, b.m_x + b.m_w );
        const float across = std::fabs( dx != 0 ? cy : cx );
        // Up and down do not jump far to the side (in the split view: not from the right half to the left one).
        if ( dy != 0 && gap > MaxSideGap )
            continue;
        // Left and right stay in the row when there is a box in it (a row of cards above a row of tiles).
        const float d = along + 2.0f * gap + 0.2f * across + ( dx != 0 && gap > 0.0f ? SideStep : 0.0f );
        if ( best < 0 || d < score )
        {
            best  = static_cast<int>( i );
            score = d;
        }
    }
    return best;
}

} // namespace

int nextFocus( const std::vector<FocusBoxT> &boxes, int from, int dx, int dy )
{
    if ( boxes.empty() )
        return -1;
    if ( from < 0 || from >= static_cast<int>( boxes.size() ) )
        return 0;
    if ( dx == 0 && dy == 0 )
        return from;
    int to = -1;
    if ( boxes[ from ].m_card && dx != 0 )
        to = bestAhead( boxes, from, dx, 0, 1 );
    else if ( boxes[ from ].m_card )
    {
        to = bestAhead( boxes, from, 0, dy, 2 );
        if ( to < 0 )
            to = bestAhead( boxes, from, 0, dy, 0 );
    }
    else
        to = bestAhead( boxes, from, dx, dy, 0 );
    return to < 0 ? from : to;
}

int nearestFocus( const std::vector<FocusBoxT> &boxes, float x, float y )
{
    int   best = -1;
    float near = 0.0f;
    for ( size_t i = 0; i < boxes.size(); ++i )
    {
        const float cx = boxes[ i ].m_x + boxes[ i ].m_w * 0.5f - x;
        const float cy = boxes[ i ].m_y + boxes[ i ].m_h * 0.5f - y;
        const float d  = cx * cx + cy * cy;
        if ( best < 0 || d < near )
        {
            best = static_cast<int>( i );
            near = d;
        }
    }
    return best;
}

int nextCard( const std::vector<FocusBoxT> &boxes, int from, int dx )
{
    if ( from >= 0 && from < static_cast<int>( boxes.size() ) && boxes[ from ].m_card )
    {
        const int to = bestAhead( boxes, from, dx, 0, 1 );
        return to < 0 ? from : to;
    }
    // From elsewhere: into the hand at its start (right) or its end (left); the lowest hand when there are two.
    int best = -1;
    for ( size_t i = 0; i < boxes.size(); ++i )
    {
        if ( !boxes[ i ].m_card )
            continue;
        if ( best < 0 )
        {
            best = static_cast<int>( i );
            continue;
        }
        const FocusBoxT &b = boxes[ i ], &c = boxes[ best ];
        if ( b.m_y > c.m_y + c.m_h * 0.5f || ( sameRow( c, b ) && ( dx > 0 ? b.m_x < c.m_x : b.m_x > c.m_x ) ) )
            best = static_cast<int>( i );
    }
    return best < 0 ? from : best;
}

} // namespace app
