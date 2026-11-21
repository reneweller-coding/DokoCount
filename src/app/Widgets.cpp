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

constexpr float PanelY = 990.0f; ///< the top of the widget panel (below the table, where answers go later)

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

void App::drawWidget()
{
    SessionT             &s     = m_session;
    const trainer::TaskT &t     = s.m_task;
    const int             level = t.m_aids;
    if ( t.m_widget.empty() || level <= 0 || s.m_phase == PhaseE::ASK || s.m_phase == PhaseE::FEEDBACK )
        return;
    const float alpha   = level >= 2 ? 1.0f : 0.45f;
    const bool  numbers = level >= 2;
    WidgetT    &w       = s.m_widget;

    if ( t.m_widget == "zaehlwerk" )
    {
        int i = 0;
        for ( auto &[ code, count ] : w.m_counters )
        {
            const Rectangle box = { 30.0f + i * 136.0f, PanelY, 124.0f, 110.0f };
            DrawRectangleRounded( box, 0.2f, 6, Fade( colours::Paper, 0.9f * alpha ) );
            m_ui.drawCorner( *doko::parseCard( code ), { box.x + 8, box.y + 8, 52.0f, 84.0f } );
            m_ui.draw( numbers ? std::to_string( count ) : "?", box.x + 92, box.y + 26, 52.0f, Fade( colours::Ink, alpha ),
                       AlignE::CENTRE );
            if ( m_ui.tapped( box ) )
                count = count > 0 ? count - 1 : 2; // a wheel: past zero it turns back
            ++i;
        }
    }
    else if ( t.m_widget == "fehlt" )
    {
        for ( int suit = 0; suit < 3; ++suit )
        {
            const Rectangle box  = { 30.0f + suit * 224.0f, PanelY, 212.0f, 110.0f };
            const int       full = doko::groupSize( suit, doko::GameTypeE::NORMAL, t.m_rules );
            DrawRectangleRounded( box, 0.2f, 6, Fade( colours::Paper, 0.9f * alpha ) );
            m_ui.draw( m_ui.text( "suit." + std::to_string( suit ) ), box.x + 12, box.y + 8, 28.0f, Fade( colours::Ink, alpha ) );
            const float frac = full > 0 ? static_cast<float>( w.m_bars[ suit ] ) / full : 0.0f;
            DrawRectangleRec( { box.x + 12, box.y + 54, ( box.width - 24 ) * frac, 22 }, Fade( colours::Gold, alpha ) );
            if ( numbers )
                m_ui.draw( std::to_string( w.m_bars[ suit ] ), box.x + box.width - 14, box.y + 8, 32.0f, colours::Ink,
                           AlignE::RIGHT );
            if ( m_ui.tapped( box ) && w.m_bars[ suit ] > 0 )
                --w.m_bars[ suit ];
        }
    }
    else if ( t.m_widget == "porzellan" )
    {
        for ( int i = 0; i < 6; ++i )
        {
            const Vector2 centre = { 70.0f + i * 116.0f, PanelY + 50.0f };
            drawChina( i / 2, centre, w.m_broken[ i ], alpha );
            if ( level == 1 && m_ui.tapped( { centre.x - 50, centre.y - 50, 100, 100 } ) )
                w.m_broken[ i ] = !w.m_broken[ i ];
        }
    }
    else if ( t.m_widget == "waage" && !s.m_game )
    {
        // The beam tilts with the deviation entered; the buttons enter each trick's deviation.
        const float   tilt   = std::clamp( w.m_balance / 40.0f, -1.0f, 1.0f ) * 0.35f;
        const Vector2 centre = { CanvasW * 0.5f, PanelY + 20.0f };
        const Vector2 left   = { centre.x - 200.0f * std::cos( tilt ), centre.y + 200.0f * std::sin( tilt ) };
        const Vector2 right  = { centre.x + 200.0f * std::cos( tilt ), centre.y - 200.0f * std::sin( tilt ) };
        DrawLineEx( left, right, 6.0f, Fade( colours::Gold, alpha ) );
        DrawTriangle( centre, { centre.x - 20, centre.y + 40 }, { centre.x + 20, centre.y + 40 }, Fade( colours::Gold, alpha ) );
        if ( numbers )
            m_ui.draw( m_ui.text( "ui.waage", { ( w.m_balance > 0 ? "+" : "" ) + std::to_string( w.m_balance ) } ),
                       centre.x, centre.y + 46.0f, 28.0f, colours::Light, AlignE::CENTRE );
        const int steps[] = { -5, -1, 1, 5 };
        for ( int i = 0; i < 4; ++i )
            if ( m_ui.button( { 40.0f + i * 166.0f, PanelY + 90.0f, 150.0f, 60.0f },
                              ( steps[ i ] > 0 ? "+" : "" ) + std::to_string( steps[ i ] ), 30.0f, true,
                              Fade( colours::Paper, alpha ) ) )
                w.m_balance += steps[ i ];
    }
    else if ( t.m_widget == "umstecken" && s.m_game )
    {
        if ( m_ui.button( { 380.0f, 960.0f, 280.0f, 80.0f }, m_ui.text( "ui.mark" ), 32.0f, true,
                          w.m_markMode ? colours::Gold : Fade( colours::Paper, alpha ) ) )
            w.m_markMode = !w.m_markMode;
    }
}

} // namespace app
