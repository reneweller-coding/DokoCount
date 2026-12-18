/** @file PlayView.cpp
 *  @brief The table of the course Spielführung (S1 to S7), of „Meine Fehler“ and of the Einstieg (E2, E5): the three
 *         other seats as glass panels over the cards to choose from, each with its party, its announcement, the
 *         groups it is out of, its card in the running trick and, in the open endgame (and the first game E5), its
 *         hand; in the hidden endgame the cards still out below them.
 *  @author DokoCount
 */
#include "app/App.h"

#include <algorithm>

namespace app
{

namespace
{

constexpr float ColumnGap = 12.0f; ///< the space between two seats' panels
constexpr float Inner     = 12.0f; ///< a panel's inner margin
constexpr float CornerW   = 0.64f; ///< a card corner's width over its height
constexpr float MinShow   = 0.62f; ///< the least share of an open hand's corner left uncovered (its index shows)

/** The sizes of the view in one orientation. */
struct ViewLookT
{
    float m_name;   ///< the seat's line
    float m_note;   ///< the line of its announcement and voids
    float m_corner; ///< a card corner's height
};

/** @brief The sizes for an orientation.
 *  @param[in] wide the landscape canvas
 *  @return the sizes
 */
ViewLookT viewLookOf( bool wide )
{
    return wide ? ViewLookT{ 19.0f, 16.0f, 66.0f } : ViewLookT{ 22.0f, 18.0f, 64.0f };
}

} // namespace

float App::drawPlayView( const trainer::StepT &step, RectT area )
{
    const trainer::TableViewT &v = step.m_view;
    const trainer::TaskT      &t = m_session.m_task;
    if ( !v.m_shown )
        return 0.0f;
    const ViewLookT k = viewLookOf( m_ui.layer() == CanvasE::LANDSCAPE );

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

    // The row of cards only when a seat has one to show (the trick so far, an open hand).
    bool anyCard = !v.m_trick.empty();
    for ( int seat = 1; seat < doko::PlayerCount; ++seat )
        anyCard = anyCard || !v.m_hands[ seat ].empty();
    const float colW   = ( area.m_w - 2.0f * ColumnGap ) / 3.0f;
    const float cardsY = Inner + k.m_name * 1.3f + ( anyNote ? k.m_note * 1.35f : 0.0f ) + 6.0f;
    // A long open hand (the first game E5): the corners as large as one line allows while their indices show, down to
    // four fifths of their size; smaller still, the hand takes two lines.
    int held = 0;
    for ( int seat = 1; seat < doko::PlayerCount; ++seat )
        held = std::max( held, static_cast<int>( v.m_hands[ seat ].size() ) );
    float h    = k.m_corner;
    int   most = 1;
    if ( held > 1 )
    {
        const float fit = ( colW - 2.0f * Inner ) / ( CornerW * ( 1.0f + MinShow * ( held - 1 ) ) );
        if ( fit < 0.8f * h )
            most = 2;
        else
            h = std::min( h, fit );
    }
    const float w    = h * CornerW;
    const float colH = anyCard ? cardsY + most * ( h + 6.0f ) - 6.0f + Inner : cardsY - 6.0f + Inner;
    for ( int seat = 1; seat < doko::PlayerCount; ++seat )
    {
        const float x = area.m_x + ( seat - 1 ) * ( colW + ColumnGap );
        // An open wedding: the Hochzeiter, the others still open (no partner known yet). „Meine Fehler“: a party the
        // player could not know yet is open as well.
        const bool wedding = v.m_wedding >= 0;
        const bool unknown = t.m_parties[ seat ] < 0;
        const bool partner = !wedding && !unknown && !v.m_noParties && t.m_parties[ seat ] == t.m_parties[ 0 ];
        m_ui.glass( { x, area.m_y, colW, colH }, 16.0f, partner ? GlassE::GOLDEN : GlassE::PLAIN );
        const std::string side  = v.m_noParties         ? std::string()
                                  : seat == v.m_solo    ? m_ui.text( "s.soloist" )
                                  : seat == v.m_wedding ? m_ui.text( "s.wedding" )
                                  : wedding             ? m_ui.text( "s.open" )
                                  : unknown             ? m_ui.text( "party.open" )
                                                        : m_ui.text( "party." + std::to_string( t.m_parties[ seat ] ) );
        const std::string name  = m_ui.text( "seat." + std::to_string( seat ) );
        const std::string rest =
            side.empty() ? std::string() : " · " + side + ( partner ? " " + m_ui.text( "s.partner" ) : "" );
        const float       room  = colW - 2.0f * Inner;
        // Smaller where a line is long, so that it stays in its panel.
        const float size  = m_ui.fitted( name + rest, k.m_name, room, FontE::SEMIBOLD );
        const float nameW = m_ui.width( name, size, FontE::SEMIBOLD );
        const Color party = unknown || wedding || seat == v.m_solo ? theme::Soft
                            : t.m_parties[ seat ] == 0             ? theme::GoldText
                                                                   : theme::Kontra;
        m_ui.draw( name, x + Inner, area.m_y + Inner, size, partner ? theme::TitleGold : theme::Cream, AlignE::LEFT,
                   FontE::SEMIBOLD );
        m_ui.draw( rest, x + Inner + nameW, area.m_y + Inner, size, party, AlignE::LEFT, FontE::MEDIUM );
        if ( !notes[ seat ].empty() )
            m_ui.draw( notes[ seat ], x + Inner, area.m_y + Inner + k.m_name * 1.3f,
                       m_ui.fitted( notes[ seat ], k.m_note, room ), theme::Soft );
        // Its card in the running trick (the leading one with a gold rim), then its open hand.
        float     at   = x + Inner;
        const float y  = area.m_y + cardsY;
        const int pos  = ( seat - v.m_leader + doko::PlayerCount ) % doko::PlayerCount; // its place in the trick
        const int count = static_cast<int>( v.m_hands[ seat ].size() );
        if ( pos < static_cast<int>( v.m_trick.size() ) )
        {
            const Rectangle box = { at, y, w, h };
            m_ui.drawCorner( v.m_trick[ pos ], box );
            DrawRectangleRoundedLinesEx( { box.x - 3, box.y - 3, box.width + 6, box.height + 6 }, 0.15f, 6, 3.0f,
                                         pos == lead ? theme::Gold : theme::Soft );
            at += w + 14.0f;
        }
        else if ( !v.m_trick.empty() && count == 0 )
            m_ui.draw( m_ui.text( "s.after" ), at, y + h * 0.3f, k.m_note + 2.0f, theme::Soft );
        const int   perLine = ( count + most - 1 ) / most;
        const float span    = x + colW - Inner - at - w;
        const float pitch   = perLine > 1 ? std::min( w + 4.0f, span / ( perLine - 1 ) ) : 0.0f;
        for ( int i = 0; i < count; ++i )
        {
            const float line = static_cast<float>( i / perLine ) * ( h + 6.0f );
            m_ui.drawCorner( v.m_hands[ seat ][ i ], { at + ( i % perLine ) * pitch, y + line, w, h } );
        }
    }
    float used = colH;

    // The hidden endgame (the player leads, so the panels hold no cards): the cards still out, whose is unknown.
    if ( !v.m_pool.empty() )
    {
        const float y     = area.m_y + colH + 12.0f;
        const std::string label = m_ui.text( "s.pool" );
        m_ui.draw( label, area.m_x + 4.0f, y + h * 0.3f, k.m_name, theme::Cream, AlignE::LEFT, FontE::MEDIUM );
        const float left  = area.m_x + m_ui.width( label, k.m_name, FontE::MEDIUM ) + 20.0f;
        const int   n     = static_cast<int>( v.m_pool.size() );
        const float pitch = n > 1 ? std::min( w + 4.0f, ( area.m_x + area.m_w - left - w ) / ( n - 1 ) ) : 0.0f;
        for ( int i = 0; i < n; ++i )
            m_ui.drawCorner( v.m_pool[ i ], { left + i * pitch, y, w, h } );
        used += 12.0f + h;
    }
    return used;
}

} // namespace app
