/** @file Theme.h
 *  @brief The palette of the look of 1.4 ("Kartenabend", docs/PLAN_1.4.md section 3) in one place.
 *
 *  Warm and calm like a card evening under a lamp: felt in three shades (the setting "Tischdecke" picks green, blue
 *  or wine red), cream and paper, gold for the main action, mint and amber for right and not quite (no red), glass
 *  for panels and secondary buttons. The values are those of docs/design/mockup_1.4.html.
 *
 *  @author DokoCount
 */
#pragma once

#include "raylib.h"

namespace app
{

/** The colours of the look. */
namespace theme
{
constexpr Color FeltDark = { 8, 36, 29, 255 };        ///< felt at the rim (08241d)
constexpr Color FeltDeep = { 13, 51, 41, 255 };       ///< between dark and mid (0d3329): medals, inner grounds
constexpr Color FeltMid = { 18, 67, 55, 255 };        ///< felt half way (124337)
constexpr Color FeltLight = { 31, 107, 87, 255 };     ///< felt under the lamp (1f6b57)
constexpr Color Cream = { 247, 240, 224, 255 };       ///< text on the felt (f7f0e0)
constexpr Color Paper = { 255, 250, 240, 255 };       ///< speech bubbles, fields, cards (fffaf0)
constexpr Color Ink = { 29, 43, 38, 255 };            ///< text on paper (1d2b26)
constexpr Color Gold = { 237, 187, 76, 255 };         ///< main action, progress, Re (edbb4c)
constexpr Color GoldLight = { 246, 203, 98, 255 };    ///< the top of the main action's gradient (f6cb62)
constexpr Color GoldDark = { 201, 149, 44, 255 };     ///< gold in shadow (c9952c)
constexpr Color GoldInk = { 58, 42, 6, 255 };         ///< text on gold (3a2a06)
constexpr Color TitleGold = { 255, 226, 163, 255 };   ///< titles (ffe2a3)
constexpr Color GoldText = { 255, 217, 138, 255 };    ///< gold text and icons on glass (ffd98a)
constexpr Color Kontra = { 116, 176, 227, 255 };      ///< Kontra (74b0e3)
constexpr Color Mint = { 111, 208, 160, 255 };        ///< right (6fd0a0)
constexpr Color MintText = { 155, 231, 192, 255 };    ///< text of a mint chip (9be7c0)
constexpr Color Amber = { 240, 166, 70, 255 };        ///< not quite (f0a646)
constexpr Color AmberText = { 255, 201, 135, 255 };   ///< text of an amber chip (ffc987)
constexpr Color Berry = { 200, 80, 107, 255 };        ///< a figure's accent, sparingly (c8506b)
constexpr Color PipRed    = { 240, 128, 128, 255 }; ///< Herz and Karo on the dark ground
constexpr Color PipGreen  = { 122, 214, 140, 255 }; ///< Kreuz of the four-colour deck there
constexpr Color PipOrange = { 255, 168, 76, 255 }; ///< and its Karo
constexpr Color Soft = { 185, 207, 198, 255 };        ///< secondary text (b9cfc6)
constexpr Color Mute = { 134, 167, 155, 255 };        ///< fainter text, section headings (86a79b)
constexpr Color Glass = { 255, 255, 255, 17 };        ///< a panel's ground: white at 6.5 %
constexpr Color GlassHigh = { 255, 255, 255, 28 };    ///< a secondary button's or chip's ground: white at 11 %
constexpr Color Line = { 255, 255, 255, 31 };         ///< the fine rim of glass: white at 12 %
constexpr Color Track = { 255, 255, 255, 33 };        ///< the empty part of a bar or ring: white at 13 %
constexpr Color HintBar = { 6, 26, 21, 235 };         ///< the hint line's ground
constexpr Color PadA = { 127, 211, 143, 255 };        ///< the gamepad's A (green)
constexpr Color PadB = { 240, 139, 122, 255 };        ///< the gamepad's B (red)
constexpr Color PadX = { 125, 180, 240, 255 };        ///< the gamepad's X (blue)
constexpr Color PadY = { 243, 211, 107, 255 };        ///< the gamepad's Y (yellow)
constexpr Color PadGrey = { 207, 216, 212, 255 };     ///< shoulder buttons and key caps
constexpr Color PadInk = { 16, 38, 31, 255 };         ///< the letters on the gamepad's glyphs

/** The three shades of one table cloth. */
struct FeltT
{
    Color m_dark;    ///< at the rim
    Color m_mid;     ///< half way
    Color m_light;   ///< under the lamp
};

/** @brief The shades of a table cloth (the setting "Tischdecke").
 *  @param[in] cloth 0 green, 1 blue, 2 wine red (others count as green)
 *  @return the shades
 */
inline FeltT feltOf( int cloth )
{
    switch ( cloth )
    {
    case 1: return { { 8, 24, 44, 255 }, { 18, 46, 79, 255 }, { 33, 82, 128, 255 } };
    case 2: return { { 36, 9, 17, 255 }, { 67, 20, 35, 255 }, { 112, 36, 56, 255 } };
    default: return { FeltDark, FeltMid, FeltLight };
    }
}
}   // namespace theme

}   // namespace app
