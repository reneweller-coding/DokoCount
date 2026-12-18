/** @file Widgets.cpp
 *  @brief The memory techniques' widgets (PLAN 4c): first worked by hand and visible, then faded, then gone.
 *
 *  Zählwerk (wheels per key card), Was fehlt mir (a bar per suit counting down), Porzellanladen (a piece of china
 *  per key card that breaks), Waage (a beam for the deviation from the average trick), Umstecken (raising cards in
 *  the own hand as a mark). The level is the task's m_aids: 2 visible and worked by hand (the china breaks by
 *  itself), 1 faded (no numbers; the china must be broken by hand), 0 gone.
 *
 *  @author DokoCount
 */
#include "app/App.h"

#include "doko_core/Rules.h"

#include <algorithm>
#include <cmath>

namespace app
{

namespace
{

/** The six pieces of china: two each for the Dullen, the Kreuz-Damen, the Pik-Damen. */
const char *const China[ 6 ] = { "HT", "HT", "CQ", "CQ", "SQ", "SQ" };

/** @brief Draws a piece of china: a vase, a teapot or a plate, whole or broken.
 *  @param[in] kind 0 vase, 1 teapot, 2 plate
 *  @param[in] centre where
 *  @param[in] broken drawn in pieces
 *  @param[in] alpha how visible
 */
void drawChina( int kind, Vector2 centre, bool broken, float alpha )
{
    const Color body = Fade( Color{ 235, 238, 245, 255 }, alpha );
    const Color line = Fade( Color{ 40, 70, 140, 255 }, alpha );
    if ( kind == 0 )
    {
        DrawEllipse( static_cast<int>( centre.x ), static_cast<int>( centre.y + 8 ), 22, 26, body );
        DrawRectangle( static_cast<int>( centre.x - 9 ), static_cast<int>( centre.y - 30 ), 18, 20, body );
    }
    else if ( kind == 1 )
    {
        DrawEllipse( static_cast<int>( centre.x ), static_cast<int>( centre.y + 6 ), 26, 20, body );
        DrawTriangle( { centre.x + 22, centre.y }, { centre.x + 40, centre.y - 12 }, { centre.x + 24, centre.y + 8 }, body );
        DrawCircle( static_cast<int>( centre.x ), static_cast<int>( centre.y - 16 ), 6, body );
    }
    else
    {
        DrawEllipse( static_cast<int>( centre.x ), static_cast<int>( centre.y + 6 ), 32, 14, body );
        DrawEllipseLines( static_cast<int>( centre.x ), static_cast<int>( centre.y + 6 ), 22, 9, line );
    }
    DrawCircleLines( static_cast<int>( centre.x ), static_cast<int>( centre.y + 6 ), 8, line );
    if ( broken )
    {
        // Cracks and a shard.
        const Color crack = Fade( Color{ 120, 30, 30, 255 }, alpha );
        DrawLineEx( { centre.x - 20, centre.y - 18 }, { centre.x + 4, centre.y + 4 }, 3.0f, crack );
        DrawLineEx( { centre.x + 4, centre.y + 4 }, { centre.x - 6, centre.y + 26 }, 3.0f, crack );
        DrawLineEx( { centre.x + 4, centre.y + 4 }, { centre.x + 22, centre.y + 14 }, 3.0f, crack );
        DrawTriangle( { centre.x + 26, centre.y + 30 }, { centre.x + 40, centre.y + 26 }, { centre.x + 32, centre.y + 38 },
                      body );
    }
}

} // namespace

void App::widgetStart()
{
    SessionT             &s = m_session;
    const trainer::TaskT &t = s.m_task;
    s.m_widget              = WidgetT();
    auto own = [&]( const char *code )
    {
        const doko::Card c = *doko::parseCard( code );
        return static_cast<int>( std::count( t.m_hand.begin(), t.m_hand.end(), c ) );
    };
    if ( t.m_widget == "zaehlwerk" )
        for ( const char *code : { "DA", "CJ", "SQ", "HQ", "DQ" } )
            s.m_widget.m_counters[ code ] = 2 - own( code );
    if ( t.m_widget == "fehlt" )
        for ( int suit = 0; suit < 3; ++suit )
        {
            int mine = 0;
            for ( const doko::Card &c : t.m_hand )
                mine += doko::followGroup( c, doko::GameTypeE::NORMAL ) == suit ? 1 : 0;
            s.m_widget.m_bars[ suit ] = doko::groupSize( suit, doko::GameTypeE::NORMAL, t.m_rules ) - mine;
        }
    if ( t.m_widget == "porzellan" )
    {
        // The own copies are not out: they count as broken from the start (shown in the hand anyway).
        std::vector<doko::Card> hand = t.m_hand;
        for ( int i = 0; i < 6; ++i )
        {
            const doko::Card c  = *doko::parseCard( China[ i ] );
            const auto       it = std::find( hand.begin(), hand.end(), c );
            if ( it != hand.end() )
            {
                s.m_widget.m_broken[ i ] = true;
                hand.erase( it );
            }
        }
    }
}

void App::widgetTrick( const trainer::StepT &step )
{
    SessionT &s = m_session;
    if ( s.m_task.m_widget != "porzellan" || s.m_task.m_aids < 2 )
        return;
    // At the first level the china breaks by itself when its card falls (not the own cards: they were never out).
    for ( size_t k = 0; k < step.m_cards.size(); ++k )
    {
        if ( ( step.m_leader + static_cast<int>( k ) ) % doko::PlayerCount == 0 )
            continue;
        for ( int i = 0; i < 6; ++i )
            if ( !s.m_widget.m_broken[ i ] && doko::code( step.m_cards[ k ] ) == China[ i ] )
            {
                s.m_widget.m_broken[ i ] = true;
                break;
            }
    }
}

bool App::widgetShown() const
{
    const SessionT       &s = m_session;
    const trainer::TaskT &t = s.m_task;
    if ( t.m_aids <= 0 || ( s.m_phase != PhaseE::SHOW && s.m_phase != PhaseE::PLAY ) )
        return false;
    if ( t.m_widget == "waage" )
        return !s.m_game;
    if ( t.m_widget == "umstecken" )
        return s.m_game.has_value();
    return t.m_widget == "zaehlwerk" || t.m_widget == "fehlt" || t.m_widget == "porzellan";
}

float App::widgetHeight( float width ) const
{
    if ( !widgetShown() )
        return 0.0f;
    const bool         wide  = m_ui.layer() == CanvasE::LANDSCAPE;
    const float        label = wide ? 26.0f : 32.0f;
    const std::string &kind  = m_session.m_task.m_widget;
    if ( kind == "zaehlwerk" )
        return label + ( width < 400.0f ? 96.0f : 112.0f );
    if ( kind == "fehlt" )
        return label + 3.0f * ( wide ? 42.0f : 52.0f );
    if ( kind == "porzellan" )
        return label + ( width < 560.0f ? 2.0f * 84.0f : 96.0f );
    if ( kind == "waage" )
        return label + 84.0f + ( wide ? 56.0f : 68.0f );
    return wide ? 56.0f : 68.0f; // umstecken: the switch of the marks
}

void App::drawWidget( RectT area )
{
    SessionT             &s     = m_session;
    const trainer::TaskT &t     = s.m_task;
    const int             level = t.m_aids;
    if ( !widgetShown() )
        return;
    const bool  wide    = m_ui.layer() == CanvasE::LANDSCAPE;
    const float alpha   = level >= 2 ? 1.0f : 0.45f;
    const bool  numbers = level >= 2;
    WidgetT    &w       = s.m_widget;
    if ( t.m_widget == "umstecken" )
    {
        // The switch: taps on the hand raise cards as marks instead of playing them.
        if ( m_ui.pill( rectOf( area ), m_ui.text( "ui.mark" ), PillE::SECONDARY,
                        w.m_markMode ? IconE::CHECK : IconE::HAND_FINGER ) )
            w.m_markMode = !w.m_markMode;
        if ( w.m_markMode )
            DrawRectangleRoundedLinesEx( rectOf( area ), 1.0f, 16, 2.0f, theme::Gold );
        return;
    }
    // The technique's name over it.
    const float label = wide ? 26.0f : 32.0f;
    m_ui.draw( m_ui.text( "lesson." + t.m_lesson ), area.m_x, area.m_y, wide ? 16.0f : 20.0f, theme::Soft,
               AlignE::LEFT, FontE::SEMIBOLD );
    RectT body = area;
    takeTop( body, label, 0.0f );
    const Color ink = Fade( theme::Cream, alpha );

    if ( t.m_widget == "zaehlwerk" )
    {
        // A wheel per key card: its corner and the copies still out; a tap turns it down (past zero back to two).
        const int   n  = static_cast<int>( w.m_counters.size() );
        const float gap = 8.0f, tw = ( body.m_w - ( n - 1 ) * gap ) / std::max( 1, n );
        int         i  = 0;
        for ( auto &[ code, count ] : w.m_counters )
        {
            const Rectangle box = { body.m_x + i * ( tw + gap ), body.m_y, tw, body.m_h };
            if ( m_ui.card( box, 14.0f, GlassE::HIGH ) )
                count = count > 0 ? count - 1 : 2;
            const float cw = std::min( tw * 0.46f, 40.0f ), ch = cw * 1.6f;
            const bool  side = tw > 90.0f; // the number beside the corner, else below it
            m_ui.drawCorner( *doko::parseCard( code ),
                             { side ? box.x + 10.0f : box.x + ( tw - cw ) * 0.5f, box.y + 10.0f, cw, ch } );
            const float size = side ? 44.0f : 28.0f;
            m_ui.draw( numbers ? std::to_string( count ) : "?",
                       side ? box.x + 10.0f + cw + ( tw - cw - 10.0f ) * 0.5f : box.x + tw * 0.5f,
                       side ? box.y + ( box.height - size ) * 0.5f : box.y + 14.0f + ch, size, ink, AlignE::CENTRE,
                       FontE::SEMIBOLD );
            ++i;
        }
    }
    else if ( t.m_widget == "fehlt" )
    {
        // A bar per plain suit counting down; a tap takes one off.
        const float rowH = body.m_h / 3.0f, size = wide ? 18.0f : 22.0f, nameW = wide ? 70.0f : 90.0f;
        for ( int suit = 0; suit < 3; ++suit )
        {
            const Rectangle box  = { body.m_x, body.m_y + suit * rowH, body.m_w, rowH - 6.0f };
            const int       full = doko::groupSize( suit, doko::GameTypeE::NORMAL, t.m_rules );
            if ( m_ui.card( box, 12.0f, GlassE::HIGH ) && w.m_bars[ suit ] > 0 )
                --w.m_bars[ suit ];
            const float cy = box.y + box.height * 0.5f;
            m_ui.draw( m_ui.text( "suit." + std::to_string( suit ) ), box.x + 12.0f, cy - size * 0.55f, size, ink,
                       AlignE::LEFT, FontE::MEDIUM );
            const float frac = full > 0 ? static_cast<float>( w.m_bars[ suit ] ) / full : 0.0f;
            m_ui.progressBar( { box.x + 12.0f + nameW, cy - 5.0f, box.width - nameW - 70.0f, 10.0f }, frac,
                              Fade( theme::Gold, alpha ) );
            if ( numbers )
                m_ui.draw( std::to_string( w.m_bars[ suit ] ), box.x + box.width - 14.0f, cy - size * 0.6f,
                           size + 4.0f, theme::Cream, AlignE::RIGHT, FontE::SEMIBOLD );
        }
    }
    else if ( t.m_widget == "porzellan" )
    {
        // Six pieces of china, in two rows of three where the panel is narrow; at the faded level they break by hand.
        const int   perRow = body.m_w < 560.0f ? 3 : 6;
        const float cellW = body.m_w / perRow, cellH = body.m_h / ( 6 / perRow );
        for ( int i = 0; i < 6; ++i )
        {
            const Vector2 centre = { body.m_x + ( i % perRow + 0.5f ) * cellW,
                                     body.m_y + ( i / perRow + 0.5f ) * cellH - 4.0f };
            drawChina( i / 2, centre, w.m_broken[ i ], alpha );
            if ( level == 1 && m_ui.tapped( { centre.x - cellW * 0.5f, centre.y - cellH * 0.5f, cellW, cellH } ) )
                w.m_broken[ i ] = !w.m_broken[ i ];
        }
    }
    else if ( t.m_widget == "waage" )
    {
        // The beam tilts with the deviation entered; the keys enter each trick's deviation.
        const float   tilt   = std::clamp( w.m_balance / 40.0f, -1.0f, 1.0f ) * 0.35f;
        const float   half   = std::min( 150.0f, body.m_w * 0.4f );
        const Vector2 centre = { body.m_x + body.m_w * 0.5f, body.m_y + 16.0f };
        const Vector2 left   = { centre.x - half * std::cos( tilt ), centre.y + half * std::sin( tilt ) };
        const Vector2 right  = { centre.x + half * std::cos( tilt ), centre.y - half * std::sin( tilt ) };
        DrawLineEx( left, right, 6.0f, Fade( theme::Gold, alpha ) );
        DrawTriangle( centre, { centre.x - 18, centre.y + 36 }, { centre.x + 18, centre.y + 36 },
                      Fade( theme::Gold, alpha ) );
        if ( numbers )
            m_ui.draw( m_ui.text( "ui.waage", { ( w.m_balance > 0 ? "+" : "" ) + std::to_string( w.m_balance ) } ),
                       centre.x, centre.y + 44.0f, wide ? 20.0f : 24.0f, theme::Cream, AlignE::CENTRE, FontE::MEDIUM );
        const int   steps[] = { -5, -1, 1, 5 };
        const float d = wide ? 54.0f : 66.0f, gap = std::min( 24.0f, ( body.m_w - 4.0f * d ) / 3.0f );
        const float x0 = body.m_x + ( body.m_w - 4.0f * d - 3.0f * gap ) * 0.5f + d * 0.5f;
        for ( int i = 0; i < 4; ++i )
            if ( m_ui.numberKey( { x0 + i * ( d + gap ), body.m_y + 84.0f + d * 0.5f },
                                 ( steps[ i ] > 0 ? "+" : "" ) + std::to_string( steps[ i ] ), IconE::NONE, false, d ) )
                w.m_balance += steps[ i ];
    }
}

} // namespace app
