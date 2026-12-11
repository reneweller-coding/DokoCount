/** @file HandAdvice.cpp
 *  @brief What a hand from the real table is worth, and the rollout of a wedding.
 *  @author DokoCount
 */
#include "trainer_core/HandAdvice.h"

#include "doko_core/Bot.h"
#include "doko_core/Game.h"
#include "doko_core/Rollout.h"

#include <algorithm>
#include <array>

namespace trainer
{

namespace
{

using doko::Card;

const Card ClubQueen = { doko::SuitE::CLUBS, doko::RankE::QUEEN }; ///< a Kreuz-Dame

/** @brief Deals the cards a hand leaves over to seats 1 to 3 at random.
 *  @param[in] rules the settings
 *  @param[in] hand seat 0's hand
 *  @param[in,out] rng random numbers
 *  @param[in] noWedding deal again while another seat holds both Kreuz-Damen
 *  @return the four hands
 */
std::array<std::vector<Card>, doko::PlayerCount> dealAround( const doko::RulesT &rules, const std::vector<Card> &hand,
                                                             doko::Rng &rng, bool noWedding )
{
    std::vector<Card> rest = doko::makeDeck( rules.m_nines );
    for ( const Card &c : hand )
        rest.erase( std::find( rest.begin(), rest.end(), c ) );
    std::array<std::vector<Card>, doko::PlayerCount> hands;
    for ( int tries = 0; tries < 100; ++tries )
    {
        rng.shuffle( rest );
        hands[ 0 ] = hand;
        bool ok    = true;
        for ( int p = 1; p < doko::PlayerCount; ++p )
        {
            hands[ p ].assign( rest.begin() + ( p - 1 ) * rules.handSize(), rest.begin() + p * rules.handSize() );
            ok = ok && ( !noWedding || std::count( hands[ p ].begin(), hands[ p ].end(), ClubQueen ) < 2 );
        }
        if ( ok )
            break;
    }
    return hands;
}

} // namespace

bool soloWorthTrying( const std::vector<doko::Card> &hand, doko::GameTypeE kind )
{
    int strong = 0;
    for ( const Card &c : hand )
        strong += kind == doko::GameTypeE::SOLO_ACES
                      ? ( c.m_rank == doko::RankE::ACE || c.m_rank == doko::RankE::TEN ? 1 : 0 )
                      : ( doko::isTrump( c, kind ) ? 1 : 0 );
    return strong * 2 >= static_cast<int>( hand.size() );
}

double rolloutWedding( const doko::RulesT &rules, const std::vector<doko::Card> &hand, int leader, bool silent, int games,
                       std::uint64_t seed )
{
    doko::Rng rng( seed );
    double    sum = 0.0;
    for ( int g = 0; g < games; ++g )
    {
        doko::Game game( rules, dealAround( rules, hand, rng, false ), leader, silent );
        while ( !game.isOver() )
            game.play( doko::botCard( game, doko::BotStyleT(), rng ) );
        sum += game.score().m_playerScores[ 0 ];
    }
    return games > 0 ? sum / games : 0.0;
}

HandAdviceT adviseHand( const doko::RulesT &rules, const std::vector<doko::Card> &hand, int leader, int deals,
                        std::uint64_t seed )
{
    HandAdviceT         a;
    std::array<bool, 3> has = {};
    for ( const Card &c : hand )
        if ( doko::isTrump( c, doko::GameTypeE::NORMAL ) )
        {
            ++a.m_trumps;
            a.m_high += doko::strength( c, doko::GameTypeE::NORMAL ) >= 92 ? 1 : 0;
        }
        else
        {
            has[ static_cast<int>( c.m_suit ) ] = true;
            a.m_aces += c.m_rank == doko::RankE::ACE ? 1 : 0;
        }
    a.m_missing = ( has[ 0 ] ? 0 : 1 ) + ( has[ 1 ] ? 0 : 1 ) + ( has[ 2 ] ? 0 : 1 );
    a.m_wedding = std::count( hand.begin(), hand.end(), ClubQueen ) == 2;
    doko::Rng rng( seed );
    if ( a.m_wedding )
    {
        // Hochzeit announced (4.4.3) or silent (4.4.5); the same deals for both.
        const std::uint64_t same = rng.next();
        a.m_evPass               = rolloutWedding( rules, hand, leader, false, deals, same );
        a.m_evNo90               = rolloutWedding( rules, hand, leader, true, deals, same );
    }
    else
    {
        doko::Rng            deal( rng.next() );
        const doko::Game     state( rules, dealAround( rules, hand, deal, true ), leader );
        const doko::RolloutT r = doko::rollout( state, 0, deals, rng.next() );
        a.m_evPass             = r.m_evPass;
        a.m_evCall             = r.m_evCall;
        a.m_evNo90             = r.m_evNo90;
    }
    // The solos with a chance (as doko::bestSolo asks), the same deals for each.
    const std::uint64_t same = rng.next();
    for ( const doko::GameTypeE kind :
          { doko::GameTypeE::SOLO_QUEENS, doko::GameTypeE::SOLO_JACKS, doko::GameTypeE::SOLO_CLUBS,
            doko::GameTypeE::SOLO_SPADES, doko::GameTypeE::SOLO_HEARTS, doko::GameTypeE::SOLO_DIAMONDS,
            doko::GameTypeE::SOLO_ACES } )
    {
        if ( !soloWorthTrying( hand, kind ) )
            continue;
        const double ev = doko::rolloutSolo( rules, hand, 0, leader, kind, deals, same ).m_evPass;
        if ( !a.m_hasSolo || ev > a.m_evSolo )
        {
            a.m_hasSolo = true;
            a.m_solo    = kind;
            a.m_evSolo  = ev;
        }
    }
    return a;
}

} // namespace trainer
