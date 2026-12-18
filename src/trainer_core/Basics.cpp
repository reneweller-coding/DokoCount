/** @file Basics.cpp
 *  @brief The rules a beginner learns first, in one sentence each.
 *  @author DokoCount
 */
#include "trainer_core/Basics.h"

#include <algorithm>

namespace trainer
{

using doko::Card;

namespace
{

constexpr Card HeartTen   = { doko::SuitE::HEARTS, doko::RankE::TEN };     ///< the Dulle
constexpr Card ClubsQueen = { doko::SuitE::CLUBS, doko::RankE::QUEEN };    ///< the Kreuz-Dame
constexpr Card Fox        = { doko::SuitE::DIAMONDS, doko::RankE::ACE };   ///< the Fuchs (a Schwein in force)

/** @brief The value for a text naming a card with its article ("the.CQ": „die Kreuz-Dame“).
 *  @param[in] card the card
 *  @return the value
 */
std::string the( Card card )
{
    return "the." + doko::code( card );
}

/** @brief The value for a text naming a group to follow ("suit.0" Kreuz … "suit.4" Trumpf).
 *  @param[in] group a suit 0 to 3 or doko::TrumpGroup
 *  @return the value
 */
std::string groupArg( int group )
{
    return "suit." + std::to_string( group );
}

} // namespace

TrickWhyE trickReason( const std::array<doko::Card, doko::PlayerCount> &cards, doko::GameTypeE type,
                       const doko::RulesT &rules, int &winner )
{
    winner          = doko::trickWinner( cards, type, rules );
    const Card win  = cards[ winner ];
    const int  led  = doko::followGroup( cards[ 0 ], type );
    const bool karo = type == doko::GameTypeE::NORMAL || type == doko::GameTypeE::SOLO_DIAMONDS;
    if ( rules.m_swinesLive && karo && win == Fox )
        return TrickWhyE::SWINE;
    // The same card twice: the first one played wins (TSR 5.3.3), the second Herz-Zehn only by the house rule.
    for ( int i = 0; i < doko::PlayerCount; ++i )
        if ( i != winner && cards[ i ] == win )
            return i < winner ? TrickWhyE::DULLE2 : TrickWhyE::EQUAL;
    if ( led == doko::TrumpGroup )
        return TrickWhyE::TRUMP;
    if ( doko::followGroup( win, type ) == doko::TrumpGroup )
    {
        int trumps = 0;
        for ( const Card &c : cards )
            trumps += doko::followGroup( c, type ) == doko::TrumpGroup ? 1 : 0;
        return trumps > 1 ? TrickWhyE::OVERRUFF : TrickWhyE::RUFF;
    }
    int followed = 0;
    for ( int i = 1; i < doko::PlayerCount; ++i )
        followed += doko::followGroup( cards[ i ], type ) == led ? 1 : 0;
    if ( followed == doko::PlayerCount - 1 )
        return TrickWhyE::PLAIN_ALL;
    return winner == 0 && followed == 0 ? TrickWhyE::LEAD : TrickWhyE::PLAIN_SOME;
}

WhyT trickWhy( const std::array<doko::Card, doko::PlayerCount> &cards, doko::GameTypeE type,
               const doko::RulesT &rules )
{
    int             winner = 0;
    const TrickWhyE why    = trickReason( cards, type, rules, winner );
    WhyT            out;
    out.m_args = { the( cards[ winner ] ), groupArg( doko::followGroup( cards[ 0 ], type ) ), the( cards[ 0 ] ) };
    switch ( why )
    {
    case TrickWhyE::PLAIN_ALL: out.m_key = "why.trick.plain"; break;
    case TrickWhyE::PLAIN_SOME: out.m_key = "why.trick.plain_some"; break;
    case TrickWhyE::LEAD: out.m_key = "why.trick.lead"; break;
    case TrickWhyE::TRUMP: out.m_key = "why.trick.trump"; break;
    case TrickWhyE::RUFF: out.m_key = "why.trick.ruff"; break;
    case TrickWhyE::OVERRUFF: out.m_key = "why.trick.overruff"; break;
    case TrickWhyE::EQUAL:
        // Two Herz-Zehnen without the house rule: the TSR say so for them in so many words.
        out.m_key = cards[ winner ] == HeartTen && doko::isTrump( HeartTen, type ) ? "why.trick.dulle1"
                                                                                   : "why.trick.equal";
        break;
    case TrickWhyE::DULLE2: out.m_key = "why.trick.dulle2"; break;
    case TrickWhyE::SWINE: out.m_key = "why.trick.swine"; break;
    }
    return out;
}

WhyT followWhy( const std::vector<doko::Card> &hand, const doko::Card *led, doko::GameTypeE type )
{
    if ( led == nullptr )
        return { "why.follow.lead", {} };
    const int  group = doko::followGroup( *led, type );
    const bool has   = std::any_of( hand.begin(), hand.end(),
                                    [&]( const Card &c ) { return doko::followGroup( c, type ) == group; } );
    const std::vector<std::string> args = { the( *led ), groupArg( group ) };
    if ( has )
        return { "why.follow.must", args };
    return { group == doko::TrumpGroup ? "why.follow.free_trump" : "why.follow.free", args };
}

std::vector<doko::Card> sortHand( std::vector<doko::Card> cards, doko::GameTypeE type )
{
    auto rank = [&]( Card c )
    {
        const int group = doko::followGroup( c, type );
        return ( group == doko::TrumpGroup ? 0 : 1 + group ) * 10000 - doko::strength( c, type );
    };
    std::stable_sort( cards.begin(), cards.end(), [&]( Card a, Card b ) { return rank( a ) < rank( b ); } );
    return cards;
}

QueensT queensTell( const std::vector<doko::Card> &hand, const std::vector<doko::TrickT> &tricks )
{
    QueensT q;
    const int own = static_cast<int>( std::count( hand.begin(), hand.end(), ClubsQueen ) );
    q.m_re        = own > 0;
    for ( const doko::TrickT &t : tricks )
        for ( int i = 0; i < doko::PlayerCount; ++i )
            if ( t.m_cards[ i ] == ClubsQueen && t.playerAt( i ) != 0 )
                q.m_shown.push_back( t.playerAt( i ) );
    if ( q.m_re )
    {
        // Re with one Kreuz-Dame: whoever plays the other one is the partner (both in one hand is a wedding).
        if ( own == 1 && !q.m_shown.empty() )
            q.m_partner = q.m_shown.front();
    }
    else if ( q.m_shown.size() >= 2 )
    {
        // Kontra: both Kreuz-Damen seen, the seat left is the other Kontra player.
        for ( int seat = 1; seat < doko::PlayerCount; ++seat )
            if ( std::find( q.m_shown.begin(), q.m_shown.end(), seat ) == q.m_shown.end() )
                q.m_partner = seat;
    }
    return q;
}

} // namespace trainer
