/** @file CribView.cpp
 *  @brief The Spickzettel (Zählhilfe) on the free game's table: a glass panel that shows what the player could have
 *         counted so far (trainer::cribSheet).
 *
 *  A learning aid, off unless chosen (settings or the tool „Zettel“ on the table). In landscape it stands in the
 *  left column beside the table, in portrait below the tools. Its entries flow into as many lines as the width
 *  needs; no text is smaller than 16.
 *
 *  @author DokoCount
 */
#include "app/App.h"

#include "trainer_core/Crib.h"

#include <algorithm>
#include <string>
#include <vector>

namespace app
{

namespace
{

constexpr float TextSize  = 18.0f;                  ///< an entry's writing (landscape; portrait a tenth larger)
constexpr float LabelSize = 16.0f;                  ///< a row's label
constexpr float LineH     = 30.0f;                  ///< the height of a line of entries
constexpr float BadgeR    = 12.0f;                  ///< the radius of a count's disc
constexpr float SmallR    = 10.0f;                  ///< the radius of a seat's small medallion
constexpr Color RedPip    = { 240, 128, 128, 255 }; ///< Herz and Karo on the dark glass

/** One entry of a row: a sign (a suit's pip and a rank, or a word), the count in a disc, the seats out of it. */
struct ItemT
{
    int              m_pip = -1;  ///< the suit drawn before the word, -1 for none
    std::string      m_word;      ///< the rank's letter or a word
    int              m_count = -1; ///< the number in the disc, -1 for no disc
    std::vector<int> m_seats;     ///< the seats shown as small medallions behind it
};

/** @brief The letter on a German card for a rank.
 *  @param[in] rank the rank
 *  @return "9", "B", "D", "K", "10" or "A"
 */
const char *rankLetter( doko::RankE rank )
{
    static const char *const letters[] = { "9", "B", "D", "K", "10", "A" };
    return letters[ static_cast<int>( rank ) ];
}

} // namespace

bool App::cribOn() const
{
    if ( m_options.m_autoplay && m_options.m_screen == "freeaids" )
        return true;
    const auto it = m_progress.m_choices.find( "free.crib" );
    return it != m_progress.m_choices.end() && it->second == "1";
}

float App::freeCrib( RectT area )
{
    if ( !cribOn() || area.m_h < 60.0f )
        return 0.0f;
    const doko::Round &r = m_free.m_round;
    const doko::Game  &g = *r.m_game;
    // A game the slip was open in is marked for the statistics (kept with the progress, so it survives a restart).
    const std::string mark = std::to_string( r.m_seed );
    if ( !r.m_practice && m_progress.m_choices[ "free.cribGame" ] != mark )
    {
        m_progress.m_choices[ "free.cribGame" ] = mark;
        save();
    }
    const trainer::CribT crib = trainer::cribSheet( g, 0 );
    // In portrait everything a tenth larger (the phone); where the panel is short, back to the landscape sizes.
    float k = 0.0f, textSize = 0.0f, labelSize = 0.0f, lineH = 0.0f, badgeR = 0.0f, smallR = 0.0f;
    auto  scale = [&]( float to )
    {
        k         = to;
        textSize  = TextSize * k;
        labelSize = LabelSize * k;
        lineH     = LineH * k;
        badgeR    = BadgeR * k;
        smallR    = SmallR * k;
    };
    scale( m_ui.layer() == CanvasE::LANDSCAPE ? 1.0f : 1.1f );

    // The seats of the others that have shown to be out of a group.
    auto outOf = [&]( int group )
    {
        std::vector<int> seats;
        for ( int seat = 1; seat < doko::PlayerCount; ++seat )
            if ( crib.m_void[ seat ][ group ] )
                seats.push_back( seat );
        return seats;
    };
    // Row 1: the high trumps in the other hands.
    std::vector<ItemT> high;
    for ( const trainer::CribTrumpT &line : crib.m_high )
    {
        ItemT item;
        item.m_count = line.m_out;
        if ( line.m_swine )
            item.m_word = m_ui.text( "crib.swines" );
        else if ( line.m_kinds > 1 )
            item.m_word = m_ui.text( "crib.jacks" );
        else
        {
            item.m_pip  = static_cast<int>( line.m_card.m_suit );
            item.m_word = rankLetter( line.m_card.m_rank );
        }
        high.push_back( item );
    }
    // Row 2: the trumps as a whole and who has none left.
    std::vector<ItemT> trumps;
    if ( crib.m_trumps == 0 )
        trumps.push_back( { -1, m_ui.text( "crib.no_trumps" ), -1, {} } );
    else
    {
        trumps.push_back( { -1, m_ui.text( "crib.trumps_out" ), crib.m_trumpsOut, {} } );
        trumps.push_back( { -1, m_ui.text( "crib.trumps_rest", { std::to_string( crib.m_trumpsPlayed ),
                                                                 std::to_string( crib.m_trumpsOwn ) } ),
                            -1, {} } );
        const std::vector<int> seats = outOf( doko::TrumpGroup );
        if ( !seats.empty() )
            trumps.push_back( { -1, m_ui.text( "crib.void" ), -1, seats } );
    }
    // Row 3: the plain suits: cards in the other hands, and who is out of the suit.
    std::vector<ItemT> plain;
    for ( int s = 0; s < doko::SuitCount; ++s )
        if ( crib.m_suit[ s ] > 0 )
            plain.push_back( { s, std::string(), crib.m_suitOut[ s ], outOf( s ) } );
    const std::pair<std::string, const std::vector<ItemT> *> rows[] = {
        { m_ui.text( "crib.out" ), &high },
        { m_ui.text( "crib.trump" ), &trumps },
        { m_ui.text( "crib.plain" ), &plain } };

    // The width an entry needs.
    auto widthOf = [&]( const ItemT &item )
    {
        float w = item.m_pip >= 0 ? 20.0f * k : 0.0f;
        w += item.m_word.empty() ? 0.0f : m_ui.width( item.m_word, textSize, FontE::MEDIUM ) + 5.0f;
        w += item.m_count >= 0 ? 2.0f * badgeR : 0.0f;
        w += item.m_seats.empty() ? 0.0f : 4.0f + item.m_seats.size() * ( 2.0f * smallR + 2.0f );
        return w;
    };
    // Draws an entry from x on the line with the middle at y; what is no longer out is faint.
    auto drawItem = [&]( const ItemT &item, float x, float y )
    {
        const bool  gone = item.m_count == 0;
        const float fade = gone ? 0.45f : 1.0f;
        if ( item.m_pip >= 0 )
        {
            const bool red = item.m_pip == static_cast<int>( doko::SuitE::HEARTS ) ||
                             item.m_pip == static_cast<int>( doko::SuitE::DIAMONDS );
            m_ui.drawPip( static_cast<PipE>( item.m_pip ), { x + 9.0f * k, y }, 17.0f * k,
                          Fade( red ? RedPip : theme::Cream, fade ) );
            x += 20.0f * k;
        }
        if ( !item.m_word.empty() )
        {
            m_ui.draw( item.m_word, x, y - textSize * 0.55f, textSize, Fade( theme::Cream, fade ), AlignE::LEFT,
                       FontE::MEDIUM );
            x += m_ui.width( item.m_word, textSize, FontE::MEDIUM ) + 5.0f;
        }
        if ( item.m_count >= 0 )
        {
            const Vector2 c = { x + badgeR, y };
            if ( gone )
                DrawRing( c, badgeR - 1.5f, badgeR, 0.0f, 360.0f, 24, Fade( theme::Cream, 0.3f ) );
            else
                DrawCircleV( c, badgeR, Color{ 237, 187, 76, 56 } );
            const float digits = ( item.m_count > 9 ? 16.0f : 17.0f ) * k;
            m_ui.draw( std::to_string( item.m_count ), c.x, c.y - digits * 0.56f, digits,
                       gone ? theme::Mute : theme::GoldText, AlignE::CENTRE, FontE::SEMIBOLD );
            x += 2.0f * badgeR;
        }
        x += 4.0f;
        for ( const int seat : item.m_seats )
        {
            drawCharacterMedal( { x + smallR, y }, r.characterAt( seat ), smallR );
            x += 2.0f * smallR + 2.0f;
        }
    };
    // Lays the rows out (and draws them when asked): in a narrow panel each row's label on a line of its own, in a
    // wide one the labels in a column at the left; the entries flow into new lines when the width is used up.
    const float pad = 16.0f, inner = area.m_w - 2.0f * pad;
    const bool  narrow = inner < 400.0f;
    bool        titled = true;
    auto        layout = [&]( float top, bool draw )
    {
        const float labelW = narrow ? 0.0f : 96.0f * k;
        float       y      = top;
        if ( draw && titled )
            m_ui.heading( m_ui.text( "crib.title" ), area.m_x + pad, y, 16.0f * k, theme::GoldText );
        y += titled ? 28.0f * k : 0.0f;
        for ( int row = 0; row < 3; ++row )
        {
            if ( row > 0 )
            {
                if ( draw )
                    DrawRectangleRec( { area.m_x + pad, y + 3.0f, inner, 1.0f }, theme::Line );
                y += 8.0f;
            }
            if ( draw )
                m_ui.draw( rows[ row ].first, area.m_x + pad, y + ( narrow ? 0.0f : ( lineH - labelSize ) * 0.5f ),
                           labelSize, theme::Soft, AlignE::LEFT, FontE::SEMIBOLD );
            if ( narrow )
                y += labelSize + 6.0f;
            const float left = area.m_x + pad + labelW, right = area.m_x + pad + inner;
            float       x    = left;
            for ( ItemT item : *rows[ row ].second )
            {
                if ( x > left && x + widthOf( item ) > right )
                {
                    x = left;
                    y += lineH;
                }
                // A word that joins on ("· gespielt …") drops its dot at the start of a line.
                if ( x <= left && item.m_word.rfind( "\xC2\xB7 ", 0 ) == 0 )
                    item.m_word.erase( 0, 3 );
                const float w = widthOf( item );
                if ( draw )
                    drawItem( item, x, y + lineH * 0.5f );
                x += w + 10.0f * k;
            }
            y += lineH;
        }
        return y - top;
    };
    // Where it would be cut off (portrait, below a tip of several lines): first without its heading (the tool
    // „Zettel“ says what it is), then smaller down to the landscape sizes (no text below 16).
    auto need = [&]() { return layout( 0.0f, false ) + 2.0f * pad - 4.0f; };
    titled    = need() <= area.m_h;
    while ( need() > area.m_h && k > 1.0f )
        scale( std::max( 1.0f, k - 0.025f ) );
    const float h = std::min( area.m_h, need() );
    m_ui.glass( { area.m_x, area.m_y, area.m_w, h }, 18.0f, GlassE::FLOATING );
    m_ui.clip( { area.m_x, area.m_y, area.m_w, h } );
    layout( area.m_y + pad - 2.0f, true );
    EndScissorMode();
    return h;
}

} // namespace app
