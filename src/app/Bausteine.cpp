/** @file Bausteine.cpp
 *  @brief The sample of the building blocks of 1.4 (--screen bausteine): every block of Ui once, the palette, the
 *         fonts and the hint line, on the landscape canvas on a wide window and on the portrait canvas otherwise.
 *
 *  Not reachable from the menus; it is the template the screens of 1.4 are converted after and the place to look at
 *  a change of the look (docs/PLAN_1.4.md, phase P1). The rectangles come from bausteineLayout() (Layout.h).
 *
 *  @author DokoCount
 */
#include "app/App.h"
#include "app/Layout.h"

#include <algorithm>
#include <cmath>
#include <tuple>

namespace app
{

namespace
{

/** @brief Places chips one after the other, on a new line when the width is used up.
 *  @param[in] ui the shared parts
 *  @param[in] area where the chips go (the top left corner and the width)
 *  @param[in] chips text, icon and look of each
 *  @param[in] right aligned to the right edge (one line only)
 *  @return the height used
 */
float flowChips( const Ui &ui, RectT area, const std::vector<std::tuple<std::string, IconE, ChipE>> &chips, bool right )
{
    const float gap = 10.0f, high = 34.0f;
    if ( right )
    {
        float x = area.m_x + area.m_w;
        for ( auto it = chips.rbegin(); it != chips.rend(); ++it )
            x -=
                ui.chip( x, area.m_y, std::get<0>( *it ), std::get<1>( *it ), std::get<2>( *it ), AlignE::RIGHT ) + gap;
        return high;
    }
    float x = area.m_x, y = area.m_y;
    for ( const auto &[text, icon, kind] : chips )
    {
        const float w = ui.chipWidth( text, icon );
        if ( x > area.m_x && x + w > area.m_x + area.m_w )
        {
            x = area.m_x;
            y += high + 8.0f;
        }
        x += ui.chip( x, y, text, icon, kind ) + gap;
    }
    return y + high - area.m_y;
}

}   // namespace

void App::bausteine()
{
    const Ui              &ui = m_ui;
    const BausteineLayoutT l = bausteineLayout( ui.fit() );
    const bool             wide = ui.layer() == CanvasE::LANDSCAPE;

    // The head: the round back button, the title, the chips.
    const RectT back = l.m_back;
    if ( ui.toolButton( { back.m_x + back.m_w * 0.5f, back.m_y + back.m_h * 0.5f }, IconE::CHEVRON_LEFT, "", false,
                        back.m_w ) )
        m_screen = ScreenE::HOME;
    ui.draw( ui.text( "bausteine.title" ), l.m_title.m_x, l.m_title.m_y, 40.0f, theme::TitleGold, AlignE::LEFT,
             FontE::TITLE );
    ui.draw( ui.text( "bausteine.sub" ), l.m_title.m_x, l.m_title.m_y + 46.0f, 18.0f, theme::Soft );
    flowChips( ui, l.m_chips,
               { { ui.text( "bausteine.streak" ), IconE::FLAME, ChipE::GOLDEN },
                 { ui.text( "bausteine.badges" ), IconE::AWARD, ChipE::NEUTRAL } },
               wide );

    // Colours and fonts.
    {
        ui.glass( rectOf( l.m_colours ) );
        const RectT in = inset( l.m_colours, 20.0f, 18.0f );
        float       y = in.m_y;
        ui.heading( ui.text( "bausteine.colours" ), in.m_x, y );
        y += 26.0f;
        const Color swatches[] = { theme::FeltDark, theme::FeltMid,  theme::FeltLight, theme::Gold,
                                   theme::Cream,    theme::Kontra,   theme::Mint,      theme::Amber,
                                   theme::Berry,    theme::GoldDark, theme::TitleGold, theme::Paper };
        const int   perRow = in.m_w >= 600.0f ? 12 : 6;
        const float side = std::min( 54.0f, ( in.m_w - ( perRow - 1 ) * 8.0f ) / perRow );
        for ( int i = 0; i < 12; ++i )
        {
            const Rectangle sw = { in.m_x + ( i % perRow ) * ( side + 8.0f ), y + ( i / perRow ) * ( side + 8.0f ),
                                   side, side };
            DrawRectangleRounded( sw, 0.5f, 10, swatches[i] );
            DrawRectangleRoundedLinesEx( sw, 0.5f, 10, 1.0f, Color{ 255, 255, 255, 51 } );
        }
        y += ( 12 / perRow ) * ( side + 8.0f ) + 2.0f;
        ui.draw( ui.text( "bausteine.colours_note" ), in.m_x, y, 14.0f, theme::Soft );
        y += 30.0f;
        ui.heading( ui.text( "bausteine.fonts" ), in.m_x, y );
        y += 22.0f;
        ui.draw( ui.text( "bausteine.font_title" ), in.m_x, y, 30.0f, theme::TitleGold, AlignE::LEFT, FontE::TITLE );
        y += 38.0f;
        ui.draw( ui.text( "bausteine.font_text" ), in.m_x, y, 20.0f, theme::Cream );
        y += 25.0f;
        ui.draw( ui.text( "bausteine.font_medium" ), in.m_x, y, 20.0f, theme::Cream, AlignE::LEFT, FontE::MEDIUM );
        y += 25.0f;
        ui.draw( ui.text( "bausteine.font_semibold" ), in.m_x, y, 20.0f, theme::Cream, AlignE::LEFT, FontE::SEMIBOLD );
        y += 27.0f;
        ui.draw( ui.text( "bausteine.font_small" ), in.m_x, y,
                 ui.fitted( ui.text( "bausteine.font_small" ), 16.0f, in.m_w ), theme::Soft );
        y += 30.0f;
        // A panel inside, where there is room: glass over glass.
        const std::string glassText = ui.text( "bausteine.glass" );
        const float       textH = ui.measureWrapped( glassText, in.m_w - 28.0f, 16.0f );
        if ( y + textH + 24.0f <= in.m_y + in.m_h )
        {
            ui.glass( { in.m_x, y, in.m_w, textH + 24.0f }, 16.0f, GlassE::HIGH );
            ui.drawWrapped( glassText, in.m_x + 14.0f, y + 12.0f, in.m_w - 28.0f, 16.0f, theme::Cream );
        }
    }

    // Buttons, tools, feedback and chips.
    {
        ui.glass( rectOf( l.m_buttons ) );
        const RectT in = inset( l.m_buttons, 20.0f, 18.0f );
        float       y = in.m_y;
        ui.heading( ui.text( "bausteine.buttons" ), in.m_x, y );
        y += 28.0f;
        const float pillW = wide ? std::min( in.m_w, 230.0f ) : ( in.m_w - 12.0f ) * 0.5f;
        ui.pill( { in.m_x, y, pillW, 56.0f }, ui.text( "bausteine.primary" ), PillE::PRIMARY, IconE::PLAYER_PLAY );
        const Rectangle second =
            wide ? Rectangle{ in.m_x, y + 68.0f, pillW, 56.0f } : Rectangle{ in.m_x + pillW + 12.0f, y, pillW, 56.0f };
        ui.pill( second, ui.text( "bausteine.secondary" ), PillE::SECONDARY );
        y += wide ? 140.0f : 74.0f;
        const float d = 56.0f;
        ui.toolButton( { in.m_x + d * 0.5f, y + d * 0.5f }, IconE::BULB, ui.text( "tool.tip" ), false, d );
        ui.toolButton( { in.m_x + d * 1.5f + 16.0f, y + d * 0.5f }, IconE::NOTE, ui.text( "tool.crib" ), true, d );
        ui.toolButton( { in.m_x + d * 2.5f + 32.0f, y + d * 0.5f }, IconE::ARROW_BACK_UP, ui.text( "tool.undo" ), false,
                       d );
        ui.drawWrapped( ui.text( "bausteine.tools" ), in.m_x + d * 3.0f + 52.0f, y + 6.0f, in.m_w - d * 3.0f - 52.0f,
                        16.0f, theme::Soft );
        y += d + 34.0f;
        ui.heading( ui.text( "bausteine.feedback" ), in.m_x, y );
        y += 26.0f;
        const float chipsH = flowChips( ui, { in.m_x, y, in.m_w, 34.0f },
                                        { { ui.text( "bausteine.right" ), IconE::CHECK, ChipE::MINT },
                                          { ui.text( "bausteine.close" ), IconE::ARROW_BACK_UP, ChipE::AMBER },
                                          { ui.text( "bausteine.re" ), IconE::NONE, ChipE::GOLDEN },
                                          { ui.text( "bausteine.normal" ), IconE::NONE, ChipE::NEUTRAL } },
                                        false );
        y += chipsH + 26.0f;
        // The three table cloths, where there is room: the lamp's light to the rim of each.
        if ( y + 22.0f + 54.0f + 22.0f <= in.m_y + in.m_h )
        {
            ui.heading( ui.text( "bausteine.cloths" ), in.m_x, y );
            y += 22.0f;
            const float w = std::min( 110.0f, ( in.m_w - 24.0f ) / 3.0f );
            for ( int i = 0; i < 3; ++i )
            {
                const theme::FeltT f = theme::feltOf( i );
                const Rectangle    box = { in.m_x + i * ( w + 12.0f ), y, w, 54.0f };
                ui.fillRounded( box, 14.0f, f.m_light, f.m_dark );
                DrawRectangleRoundedLinesEx( box, 0.5f, 10, 1.0f, theme::Line );
                ui.draw( ui.text( "felt." + std::to_string( i ) ), box.x + w * 0.5f, y + 58.0f, 14.0f, theme::Soft,
                         AlignE::CENTRE );
            }
        }
    }

    // Progress, tiles and number keys.
    {
        ui.glass( rectOf( l.m_progress ), 22.0f, GlassE::GOLDEN );
        const RectT in = inset( l.m_progress, 20.0f, 18.0f );
        float       y = in.m_y;
        ui.heading( ui.text( "bausteine.progress" ), in.m_x, y, 15.0f, theme::GoldText );
        y += 26.0f;
        const float r = 40.0f;
        ui.progressRing( { in.m_x + r, y + r }, r, 0.6f, "3/5" );
        const float tx = in.m_x + 2.0f * r + 18.0f, tw = in.m_w - 2.0f * r - 18.0f;
        ui.draw( ui.text( "bausteine.ring" ), tx, y + 2.0f, 26.0f, theme::Cream, AlignE::LEFT, FontE::TITLE );
        ui.draw( ui.text( "bausteine.ring_sub" ), tx, y + 34.0f, 16.0f, theme::Soft );
        ui.progressBand( { tx, y + 64.0f, tw, 8.0f }, { BandE::RIGHT, BandE::RIGHT, BandE::CLOSE, BandE::CURRENT,
                                                        BandE::OPEN, BandE::OPEN, BandE::OPEN, BandE::OPEN } );
        y += 2.0f * r + 16.0f;
        ui.heading( ui.text( "bausteine.tiles" ), in.m_x, y );
        y += 24.0f;
        const int   tiles = wide ? 2 : 4;
        const float tileW = ( in.m_w - ( tiles - 1 ) * 12.0f ) / tiles, tileH = wide ? 124.0f : 116.0f;
        const IconE icons[] = { IconE::EYE, IconE::CARDS, IconE::USERS, IconE::HAND_STOP };
        const char *courses[] = { "course.A", "course.K", "course.P", "course.B" };
        const int   done[] = { 8, 4, 1, 0 }, of[] = { 11, 9, 8, 7 };
        for ( int i = 0; i < tiles; ++i )
            ui.tile( { in.m_x + i * ( tileW + 12.0f ), y, tileW, tileH }, icons[i], ui.text( courses[i] ),
                     done[i] > 0
                         ? ui.text( "bausteine.tile_of", { std::to_string( done[i] ), std::to_string( of[i] ) } )
                         : ui.text( "bausteine.tile_new" ),
                     static_cast<float>( done[i] ) / of[i] );
        y += tileH + 16.0f;
        ui.heading( ui.text( "bausteine.keys" ), in.m_x, y );
        y += 22.0f;
        const float key = 72.0f, step = std::min( 86.0f, ( in.m_w - key ) / 3.0f );
        const float cy = y + key * 0.5f + 4.0f;
        // The feedback's glow, over and over, under the keys: right on the first,
        // not quite on the second.
        const float age = static_cast<float>( std::fmod( m_now, 1.4 ) );
        const float k0 = in.m_x;
        ui.feedbackGlow( { k0, cy - key * 0.5f, key, key }, key * 0.5f, true, age * 0.5f );
        ui.feedbackGlow( { k0 + step, cy - key * 0.5f, key, key }, key * 0.5f, false, age * 0.5f );
        for ( int i = 0; i < 4; ++i )
        {
            const Vector2 c = { in.m_x + key * 0.5f + i * step, cy };
            if ( i == 3 )
                ui.numberKey( c, "", IconE::EYE, true, key );
            else if ( i == 2 )
                ui.numberKey( c, "", IconE::BACKSPACE, false, key );
            else
                ui.numberKey( c, std::to_string( i == 0 ? 2 : 7 ), IconE::NONE, false, key );
        }
    }

    ui.hintLine( { { { PadE::A }, { ui.text( "key.enter" ) }, ui.text( "hint.press" ) },
                   { { PadE::L1, PadE::R1 }, {}, ui.text( "hint.switch" ) },
                   { { PadE::X }, { "T" }, ui.text( "hint.tip" ) },
                   { { PadE::Y }, { "S" }, ui.text( "hint.crib" ) },
                   { { PadE::B }, { ui.text( "key.esc" ) }, ui.text( "hint.back" ) } } );
}

}   // namespace app
