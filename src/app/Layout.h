/** @file Layout.h
 *  @brief Where the seats' cards and names lie on the table (shared by lessons and the free game).
 *  @author DokoCount
 */
#pragma once

#include "app/Ui.h"

#include <utility>

namespace app
{

/** @brief Where each seat's card of a trick lies: you at the bottom, left, opposite, right.
 *  @param[in] seat 0 to 3
 *  @return the top left corner
 */
inline Vector2 trickPlace( int seat )
{
    static const Vector2 places[] = { { 300.0f, 405.0f }, { 110.0f, 268.0f }, { 300.0f, 128.0f }, { 490.0f, 268.0f } };
    return places[ seat ];
}

/** @brief Where each seat's name is written.
 *  @param[in] seat 0 to 3
 *  @return the point and how it is aligned
 */
inline std::pair<Vector2, AlignE> labelPlace( int seat )
{
    switch ( seat )
    {
    case 0: return { { 290.0f, 470.0f }, AlignE::RIGHT };
    case 1: return { { 170.0f, 228.0f }, AlignE::CENTRE };
    case 2: return { { 432.0f, 150.0f }, AlignE::LEFT };
    default: return { { 550.0f, 228.0f }, AlignE::CENTRE };
    }
}

} // namespace app
