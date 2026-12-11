/** @file CribView.cpp
 *  @brief The Spickzettel (Zählhilfe) on the free game's table: a slip of paper under the buttons that shows what the
 *         player could have counted so far (trainer::cribSheet), and the switch for it beside the hand.
 *
 *  A learning aid, off unless chosen (settings or the switch on the table). It lies wholly in the lower part of the
 *  canvas, so the split landscape view shows it on the right half with the hand and the buttons.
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

constexpr Rectangle Slip      = { 16.0f, 1172.0f, CanvasW - 32.0f, 102.0f }; ///< the slip of paper
constexpr Rectangle Switch    = { 556.0f, 890.0f, 148.0f, 50.0f };           ///< the switch beside "your turn"
constexpr float     RowH      = 31.0f;                                       ///< the height of one of its three rows
constexpr float     LabelW    = 92.0f;                                       ///< the room of a row's label
constexpr float     TextSize  = 22.0f;                                       ///< its writing
constexpr float     BadgeR    = 12.0f;                                       ///< the radius of a count's disc
constexpr float     SmallR    = 11.0f;                                       ///< the radius of a seat's small medallion
constexpr Color     RedPip    = { 186, 40, 40, 255 };                        ///< Herz and Karo on the paper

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

void App::freeCrib()
{
    const doko::Round &r  = m_free.m_round;
    const doko::Game  &g  = *r.m_game;
    const bool         on = cribOn();
    if ( m_ui.button( Switch, m_ui.text( "crib.button" ), 22.0f, true, on ? colours::Gold : colours::Paper ) )
    {
        m_progress.m_choices[ "free.crib" ] = on ? "0" : "1";
        save();
        return;
    }
    if ( !on )
        return;
    // A game the slip was open in is marked for the statistics (kept with the progress, so it survives a restart).
    const std::string mark = std::to_string( r.m_seed );
    if ( !r.m_practice && m_progress.m_choices[ "free.cribGame" ] != mark )
    {
        m_progress.m_choices[ "free.cribGame" ] = mark;
        save();
    }

    const trainer::CribT crib = trainer::cribSheet( g, 0 );
    DrawRectangleRounded( { Slip.x + 3.0f, Slip.y + 4.0f, Slip.width, Slip.height }, 0.12f, 8, Fade( BLACK, 0.3f ) );
    DrawRectangleRounded( Slip, 0.12f, 8, colours::Paper );
    DrawRectangleRoundedLinesEx( Slip, 0.12f, 8, 2.0f, colours::Gold );

    const Color faint = Fade( colours::Ink, 0.55f );
    // The width an entry needs.
    auto widthOf = [&]( const ItemT &item )
    {
        float w = item.m_pip >= 0 ? 20.0f : 0.0f;
        w += item.m_word.empty() ? 0.0f : m_ui.width( item.m_word, TextSize ) + 5.0f;
        w += item.m_count >= 0 ? 2.0f * BadgeR : 0.0f;
        w += item.m_seats.empty() ? 0.0f : 4.0f + item.m_seats.size() * ( 2.0f * SmallR + 2.0f );
        return w;
    };
    // Draws an entry from x on the row with the middle line at y; what is no longer out is faint.
    auto drawItem = [&]( const ItemT &item, float x, float y )
    {
        const bool  gone = item.m_count == 0;
        const float fade = gone ? 0.4f : 1.0f;
        if ( item.m_pip >= 0 )
        {
            const bool red = item.m_pip == static_cast<int>( doko::SuitE::HEARTS ) ||
                             item.m_pip == static_cast<int>( doko::SuitE::DIAMONDS );
            m_ui.drawPip( static_cast<PipE>( item.m_pip ), { x + 9.0f, y }, 17.0f,
                          Fade( red ? RedPip : colours::Ink, fade ) );
            x += 20.0f;
        }
        if ( !item.m_word.empty() )
        {
            m_ui.draw( item.m_word, x, y - TextSize * 0.5f, TextSize, Fade( colours::Ink, fade ) );
            x += m_ui.width( item.m_word, TextSize ) + 5.0f;
        }
        if ( item.m_count >= 0 )
        {
            const Vector2 c = { x + BadgeR, y };
            if ( gone )
                DrawRing( c, BadgeR - 1.5f, BadgeR, 0.0f, 360.0f, 24, Fade( colours::Ink, 0.35f ) );
            else
                DrawCircleV( c, BadgeR, colours::FeltDark );
            const float digits = item.m_count > 9 ? 17.0f : 20.0f;
            m_ui.draw( std::to_string( item.m_count ), c.x, c.y - digits * 0.5f, digits, gone ? faint : colours::Light,
                       AlignE::CENTRE );
            x += 2.0f * BadgeR;
        }
        x += 4.0f;
        for ( const int seat : item.m_seats )
        {
            drawCharacterMedal( { x + SmallR, y }, r.characterAt( seat ), SmallR );
            x += 2.0f * SmallR + 2.0f;
        }
    };
    // Lays a row's entries out from the label's end; the gaps shrink when the row is full.
    auto drawRow = [&]( int row, const std::string &label, const std::vector<ItemT> &items, bool spread )
    {
        const float y = Slip.y + 5.0f + RowH * ( row + 0.5f );
        m_ui.draw( label, Slip.x + 12.0f, y - 10.0f, 20.0f, faint );
        const float left  = Slip.x + LabelW;
        const float avail = Slip.x + Slip.width - 10.0f - left;
        if ( items.empty() )
            return;
        if ( spread )
        {
            // Equal columns: the plain suits stand under each other from game to game.
            const float column = avail / std::max<size_t>( items.size(), 3 );
            for ( size_t i = 0; i < items.size(); ++i )
                drawItem( items[ i ], left + i * column, y );
            return;
        }
        float sum = 0.0f;
        for ( const ItemT &item : items )
            sum += widthOf( item );
        const float gap = items.size() > 1 ? std::clamp( ( avail - sum ) / ( items.size() - 1 ), 3.0f, 18.0f ) : 0.0f;
        float       x   = left;
        for ( const ItemT &item : items )
        {
            drawItem( item, x, y );
            x += widthOf( item ) + gap;
        }
    };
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
    drawRow( 0, m_ui.text( "crib.out" ), high, false );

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
    drawRow( 1, m_ui.text( "crib.trump" ), trumps, false );

    // Row 3: the plain suits: cards in the other hands, and who is out of the suit.
    std::vector<ItemT> plain;
    for ( int s = 0; s < doko::SuitCount; ++s )
        if ( crib.m_suit[ s ] > 0 )
            plain.push_back( { s, std::string(), crib.m_suitOut[ s ], outOf( s ) } );
    drawRow( 2, m_ui.text( "crib.plain" ), plain, true );
}

} // namespace app
