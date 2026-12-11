/** @file PlayView.cpp
 *  @brief The table of the course Spielführung (S1, S2): the three other seats above the cards to choose from, each
 *         with its party, its announcement, the groups it is out of, its card in the running trick and, in the open
 *         endgame, its hand; in the hidden endgame the cards still out.
 *  @author DokoCount
 */
#include "app/App.h"

#include <algorithm>

namespace app
{

namespace
{

constexpr float BandTop  = 104.0f; ///< the top of the seats' band
constexpr float ColumnW  = 226.0f; ///< a seat's column
constexpr float ColumnX0 = 14.0f;  ///< the first column's left edge
constexpr float CornerH  = 70.0f;  ///< a card's corner at most
constexpr float CornerW  = 0.64f;  ///< a corner's width over its height

} // namespace

void App::drawPlayView( const trainer::StepT &step )
{
    const trainer::TableViewT &v = step.m_view;
    const trainer::TaskT      &t = m_session.m_task;
    if ( !v.m_shown )
        return;
    // The band ends above the cards to choose from (laid out by cardBoxes()).
    const std::vector<Rectangle> boxes  = cardBoxes( static_cast<int>( step.m_cards.size() ) );
    const float                  bottom = boxes.empty() ? 240.0f : boxes.front().y - 8.0f;

    // The card that leads the running trick so far.
    int lead = -1;
    for ( size_t i = 0; i < v.m_trick.size(); ++i )
        if ( lead < 0 ||
             doko::beats( v.m_trick[ i ], v.m_trick[ lead ], static_cast<doko::GameTypeE>( v.m_type ), t.m_rules ) )
            lead = static_cast<int>( i );

    // A second line per seat: its party's announcement and the groups it has shown to be out of.
    std::array<std::string, doko::PlayerCount> notes;
    bool                                       anyNote = false;
    for ( int seat = 1; seat < doko::PlayerCount; ++seat )
    {
        std::string &n     = notes[ seat ];
        const int    party = t.m_parties[ seat ];
        if ( party >= 0 && v.m_calls[ party ] > 0 ) // a party still open („Meine Fehler“): nothing to show
            n = m_ui.text( "call." + std::to_string( party ) + "." + std::to_string( v.m_calls[ party ] ) );
        if ( v.m_hands[ seat ].empty() )
            for ( int g = 0; g <= doko::TrumpGroup; ++g )
                if ( ( v.m_voids[ seat ] >> g ) & 1 )
                    n += ( n.empty() ? "" : ", " ) +
                         m_ui.text( "s.void", { m_ui.text( "suit." + std::to_string( g ) ) } );
        anyNote = anyNote || !n.empty();
    }

    const float cardsTop = anyNote ? BandTop + 50.0f : BandTop + 28.0f;
    const float h        = std::max( 30.0f, std::min( CornerH, bottom - cardsTop ) );
    const float w        = h * CornerW;
    for ( int seat = 1; seat < doko::PlayerCount; ++seat )
    {
        const float x = ColumnX0 + ( seat - 1 ) * ( ColumnW + 6.0f );
        // An open wedding: the Hochzeiter, the others still open (no partner known yet). „Meine Fehler“: a party the
        // player could not know yet is open as well.
        const bool wedding = v.m_wedding >= 0;
        const bool unknown = t.m_parties[ seat ] < 0;
        const bool partner = !wedding && !unknown && t.m_parties[ seat ] == t.m_parties[ 0 ];
        // Smaller where a line is long, so that it stays in its column.
        auto fit = [&]( const std::string &text, float size )
        { return std::min( size, size * ( ColumnW - 6.0f ) / std::max( 1.0f, m_ui.width( text, size ) ) ); };
        const std::string side  = seat == v.m_solo      ? m_ui.text( "s.soloist" )
                                  : seat == v.m_wedding ? m_ui.text( "s.wedding" )
                                  : wedding             ? m_ui.text( "s.open" )
                                  : unknown             ? m_ui.text( "party.open" )
                                                        : m_ui.text( "party." + std::to_string( t.m_parties[ seat ] ) );
        const std::string label = m_ui.text( "seat." + std::to_string( seat ) ) + " · " + side +
                                  ( partner ? " " + m_ui.text( "s.partner" ) : "" );
        m_ui.draw( label, x, BandTop, fit( label, 22.0f ), partner ? colours::Gold : colours::Light );
        if ( !notes[ seat ].empty() )
            m_ui.draw( notes[ seat ], x, BandTop + 26.0f, fit( notes[ seat ], 18.0f ), colours::Soft );
        float     at  = x;
        const int pos = ( seat - v.m_leader + doko::PlayerCount ) % doko::PlayerCount; // its place in the trick
        if ( pos < static_cast<int>( v.m_trick.size() ) )
        {
            const Rectangle box = { at, cardsTop, w, h };
            m_ui.drawCorner( v.m_trick[ pos ], box );
            DrawRectangleRoundedLinesEx( { box.x - 3, box.y - 3, box.width + 6, box.height + 6 }, 0.15f, 6, 3.0f,
                                         pos == lead ? colours::Gold : colours::Soft );
            at += w + 14.0f;
        }
        else if ( !v.m_trick.empty() && v.m_hands[ seat ].empty() )
            m_ui.draw( m_ui.text( "s.after" ), at, cardsTop + h * 0.3f, 20.0f, colours::Soft );
        for ( const doko::Card &c : v.m_hands[ seat ] )
        {
            m_ui.drawCorner( c, { at, cardsTop, w, h } );
            at += w + 4.0f;
        }
    }

    // The hidden endgame (the player leads, so the columns hold no cards): the cards still out, whose is unknown.
    if ( !v.m_pool.empty() )
    {
        m_ui.draw( m_ui.text( "s.pool" ), ColumnX0, cardsTop + h * 0.3f, 22.0f, colours::Light );
        float at = ColumnX0 + 150.0f;
        for ( const doko::Card &c : v.m_pool )
        {
            m_ui.drawCorner( c, { at, cardsTop, w, h } );
            at += w + 4.0f;
        }
    }
}

} // namespace app
