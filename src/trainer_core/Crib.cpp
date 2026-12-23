/** @file Crib.cpp
 *  @brief The Spickzettel: counting the cards played and the own hand.
 *  @author DokoCount
 */
#include "trainer_core/Crib.h"

#include <algorithm>

namespace trainer
{

CribT cribSheet( const doko::Game &game, int seat )
{
    CribT                 crib;
    const doko::GameTypeE type  = game.type();
    const doko::RulesT   &rules = game.rules();
    const doko::Card      fox   = { doko::SuitE::DIAMONDS, doko::RankE::ACE };

    // Every card played, per kind, and who did not follow suit.
    std::array<int, doko::KindCount> played = {};
    std::array<int, doko::KindCount> own    = {};
    auto                             look   = [&]( const doko::TrickT &trick )
    {
        for ( int i = 0; i < trick.m_played; ++i )
        {
            ++played[ doko::kindOf( trick.m_cards[ i ] ) ];
            const int led = doko::followGroup( trick.m_cards[ 0 ], type );
            if ( doko::followGroup( trick.m_cards[ i ], type ) != led )
                crib.m_void[ trick.playerAt( i ) ][ led ] = true;
        }
    };
    for ( const doko::TrickT &trick : game.tricks() )
        look( trick );
    look( game.current() );
    if ( const int poor = game.poverty().m_poor; poor >= 0 )
    {
        // Armut: how many trumps went back was said aloud; the poor player has no others.
        const auto &hand = game.hand( poor );
        crib.m_void[ poor ][ doko::TrumpGroup ] =
            std::none_of( hand.begin(), hand.end(), [&]( doko::Card c ) { return doko::isTrump( c, type ); } );
    }
    for ( const doko::Card &card : game.hand( seat ) )
        ++own[ doko::kindOf( card ) ];

    // The groups: trumps and the plain cards of each suit.
    crib.m_trumps = doko::groupSize( doko::TrumpGroup, type, rules );
    for ( int s = 0; s < doko::SuitCount; ++s )
        crib.m_suit[ s ] = doko::groupSize( s, type, rules );
    for ( int kind = 0; kind < doko::KindCount; ++kind )
    {
        const int group = doko::followGroup( doko::cardOfKind( kind ), type );
        if ( group == doko::TrumpGroup )
        {
            crib.m_trumpsPlayed += played[ kind ];
            crib.m_trumpsOwn += own[ kind ];
        }
        else
        {
            crib.m_suitPlayed[ group ] += played[ kind ];
            crib.m_suitOwn[ group ] += own[ kind ];
        }
    }
    crib.m_trumpsOut = crib.m_trumps - crib.m_trumpsPlayed - crib.m_trumpsOwn;
    for ( int s = 0; s < doko::SuitCount; ++s )
        crib.m_suitOut[ s ] = crib.m_suit[ s ] - crib.m_suitPlayed[ s ] - crib.m_suitOwn[ s ];

    // The high trumps: everything above the Buben one by one, the Buben together (one by one when they are the
    // only trumps), below them only the trump suit's ace (the Fuchs of the normal game).
    const std::vector<doko::Card> order = doko::trumpOrder( type, rules );
    // The Schweine are public once in force; before that only their holder knows of them.
    const bool swines = doko::isTrump( fox, type ) && ( game.swinesLive() || game.swinesSeat() == seat );
    const bool together =
        std::any_of( order.begin(), order.end(), []( doko::Card c ) { return c.m_rank != doko::RankE::JACK; } );
    auto line = [&]( doko::Card card )
    {
        CribTrumpT t;
        t.m_card = card;
        t.m_own  = own[ doko::kindOf( card ) ];
        t.m_out  = 2 - played[ doko::kindOf( card ) ] - t.m_own;
        return t;
    };
    const doko::Card king  = { doko::SuitE::DIAMONDS, doko::RankE::KING };
    const bool       hyper = game.hyperLive() || ( swines && game.hyperSeat() == seat );
    if ( hyper )
    {
        CribTrumpT t = line( king );
        t.m_hyper    = true;
        crib.m_high.push_back( t );
    }
    if ( swines )
    {
        CribTrumpT t = line( fox );
        t.m_swine    = true;
        crib.m_high.push_back( t );
    }
    int jacks = -1; // the line of the Buben together, once there
    for ( const doko::Card &card : order )
    {
        const CribTrumpT one = line( card );
        if ( card.m_rank == doko::RankE::JACK && together )
        {
            if ( jacks < 0 )
            {
                jacks = static_cast<int>( crib.m_high.size() );
                crib.m_high.push_back( one );
                continue;
            }
            CribTrumpT &all = crib.m_high[ jacks ];
            ++all.m_kinds;
            all.m_out += one.m_out;
            all.m_own += one.m_own;
            continue;
        }
        if ( ( jacks >= 0 && card.m_rank != doko::RankE::ACE ) || ( swines && card == fox ) )
            continue;
        crib.m_high.push_back( one );
    }
    return crib;
}

} // namespace trainer
