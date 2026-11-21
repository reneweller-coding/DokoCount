/** @file rollout.cpp
 *  @brief Phase 9's measures (PLAN 8): do the bots give readable signs, how fast is the rollout, is it the same
 *         from the same seed. Also the hands of known strength the rollout must judge right.
 *
 *      rollout [games for the signs, default 5000] [deals per rollout, default 1000]
 *
 *  @author DokoCount
 */
#include "doko_core/Bot.h"
#include "doko_core/Rollout.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>

using namespace doko;

namespace
{

/** @brief A game from fixed hands, seat 0 first to lead.
 *  @param[in] rules the deck
 *  @param[in] own seat 0's hand as codes
 *  @param[in] seed the rest is dealt from this
 *  @return the game before the first card
 */
Game fixedHand( const RulesT &rules, const char *own, std::uint64_t seed )
{
    std::vector<Card> mine = parseCards( own );
    std::vector<Card> rest = makeDeck( rules.m_nines );
    for ( const Card &c : mine )
        rest.erase( std::find( rest.begin(), rest.end(), c ) );
    Rng rng( seed );
    rng.shuffle( rest );
    std::array<std::vector<Card>, PlayerCount> hands;
    hands[ 0 ] = mine;
    const int size = rules.handSize();
    for ( int p = 1; p < PlayerCount; ++p )
        hands[ p ].assign( rest.begin() + ( p - 1 ) * size, rest.begin() + p * size );
    return Game( rules, hands, 0 );
}

} // namespace

/** @brief Prints the measures.
 *  @param[in] argc the number of arguments
 *  @param[in] argv games, deals
 *  @return 0 when all measures pass
 */
int main( int argc, char **argv )
{
    const int    games = argc > 1 ? std::atoi( argv[ 1 ] ) : 5000;
    const int    deals = argc > 2 ? std::atoi( argv[ 2 ] ) : 1000;
    const RulesT rules;
    bool         pass = true;

    // Schmieren: a card of 10 or more points into a trick another player takes. How often is he a partner?
    int smears = 0, toPartner = 0, trumpLeads = 0, trumpLeadsRe = 0;
    for ( int g = 0; g < games; ++g )
    {
        const Game game = playBotGame( rules, 1000 + static_cast<std::uint64_t>( g ) );
        if ( game.contract() != ContractE::NORMAL )
            continue;
        std::array<std::vector<Card>, PlayerCount> held = { game.dealt( 0 ), game.dealt( 1 ), game.dealt( 2 ),
                                                            game.dealt( 3 ) };
        for ( size_t i = 0; i < game.tricks().size(); ++i )
        {
            const TrickT &t = game.tricks()[ i ];
            for ( int pos = 0; pos < PlayerCount; ++pos )
            {
                const int  p     = t.playerAt( pos );
                const Card card  = t.m_cards[ pos ];
                if ( pos > 0 && p != t.m_winner && points( card ) >= 10 )
                {
                    // Only a gift by choice: a cheaper card would have been allowed.
                    int cheapest = 99;
                    for ( const Card &c : legalCards( held[ p ], &t.m_cards[ 0 ], game.type() ) )
                        cheapest = std::min( cheapest, points( c ) );
                    // ... and the card did not take the lead of the trick (that is playing to win, not giving).
                    int best = 0;
                    for ( int k = 1; k < pos; ++k )
                        if ( beats( t.m_cards[ k ], t.m_cards[ best ], game.type(), game.rules() ) )
                            best = k;
                    if ( cheapest < points( card ) && !beats( card, t.m_cards[ best ], game.type(), game.rules() ) )
                    {
                        ++smears;
                        toPartner += game.partyOf( p ) == game.partyOf( t.m_winner ) ? 1 : 0;
                    }
                }
                held[ p ].erase( std::find( held[ p ].begin(), held[ p ].end(), card ) );
            }
            if ( i < 3 && isTrump( t.m_cards[ 0 ], game.type() ) )
            {
                ++trumpLeads;
                trumpLeadsRe += game.partyOf( t.m_leader ) == PartyE::RE ? 1 : 0;
            }
        }
    }
    const double smearShare = smears ? 100.0 * toPartner / smears : 0.0;
    std::printf( "signs over %d games:\n", games );
    std::printf( "  points of 10+ into another's trick: %d, to a partner %.1f %% (aim: over 80 %%)\n", smears, smearShare );
    std::printf( "  trump leads in the first three tricks: %d, by Re %.1f %%\n", trumpLeads,
                 trumpLeads ? 100.0 * trumpLeadsRe / trumpLeads : 0.0 );
    pass = pass && smearShare > 80.0;

    // Speed and sameness.
    const Game start = fixedHand( rules, "HT CQ SQ DJ DA DK CA CT SA HK", 1 );
    const auto   t0 = std::chrono::steady_clock::now();
    const RolloutT a  = rollout( start, 0, deals, 42 );
    const double   seconds = std::chrono::duration<double>( std::chrono::steady_clock::now() - t0 ).count();
    const RolloutT b  = rollout( start, 0, deals, 42 );
    std::printf( "rollout: %d deals in %.2f s on this PC (each with three branches), %d played\n", deals, seconds,
                 a.m_games );
    std::printf( "  same seed, same result: %s\n", a.m_evPass == b.m_evPass && a.m_win == b.m_win ? "yes" : "NO" );
    pass = pass && a.m_evPass == b.m_evPass && a.m_games > deals * 9 / 10;

    // Hands of known strength.
    struct Known
    {
        const char *hand;
        bool        strong;
    };
    const Known known[] = { { "HT HT CQ SQ HQ CJ CA SA HA DA", true }, // both Dullen, an Alte, aces
                            { "CK CK SK SK HK HK ST DK CJ HJ", false }, // three low trumps, no ace
                            { "HT HT CQ SQ SQ HQ DQ CJ SJ DA", true } };
    for ( const Known &k : known )
    {
        const char *hand = k.hand;
        std::vector<Card> cards = parseCards( hand );
        bool              ok    = true;
        for ( const Card &c : cards )
            ok = ok && c.m_rank != RankE::NINE;
        if ( !ok || cards.size() != 10 )
            continue;
        const RolloutT r = rollout( fixedHand( rules, hand, 3 ), 0, 400, 9 );
        std::printf( "  %s: wins %.0f %%, %.1f tricks, Re or Kontra worth %+.2f\n", hand, 100.0 * r.m_win, r.m_tricks,
                     r.m_evCall - r.m_evPass );
        const bool right = k.strong ? r.m_win > 0.8 : r.m_win < 0.4;
        pass             = pass && right;
    }
    std::printf( "%s\n", pass ? "all measures passed" : "SOME MEASURES FAILED" );
    return pass ? 0 : 1;
}
