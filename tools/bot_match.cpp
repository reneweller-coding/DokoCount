/** @file bot_match.cpp
 *  @brief How strong is the strong bot: the same deals played twice, once with the strong bot in one seat and
 *         once with a simple bot there; the difference of that seat's score is the strong bot's gain.
 *
 *      bot_match [deals, default 200] [samples per decision, default 30]
 *
 *  @author DokoCount
 */
#include "doko_core/Bot.h"
#include "doko_core/Strong.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace doko;

namespace
{

/** @brief Plays one deal; one seat may be the strong bot.
 *  @param[in] rules the settings
 *  @param[in] seed the deal
 *  @param[in] strongSeat the strong bot's seat, -1 for none
 *  @param[in] samples worlds per decision
 *  @return the finished game
 */
Game play( const RulesT &rules, std::uint64_t seed, int strongSeat, int samples )
{
    Rng  deal( seed );
    Game game( rules, dealHands( rules, deal ), static_cast<int>( seed % PlayerCount ) );
    Rng  rng( seed * 7 + 1 );
    while ( !game.isOver() )
    {
        const int seat = game.toPlay();
        const std::uint64_t moment = seed * 1000 + static_cast<std::uint64_t>( game.trickIndex() * 4 + game.current().m_played );
        if ( seat == strongSeat )
        {
            strongCalls( game, moment );
            game.play( strongCard( game, samples, moment ) );
        }
        else
        {
            // The simple bots draw their own numbers per moment, so both runs see the same choices from them.
            Rng own( moment );
            botCalls( game, BotStyleT(), own );
            game.play( botCard( game, BotStyleT(), own ) );
        }
    }
    return game;
}

} // namespace

/** @brief Runs the match.
 *  @param[in] argc the number of arguments
 *  @param[in] argv deals, samples
 *  @return 0
 */
int main( int argc, char **argv )
{
    const int    deals   = argc > 1 ? std::atoi( argv[ 1 ] ) : 200;
    const int    samples = argc > 2 ? std::atoi( argv[ 2 ] ) : 30;
    const RulesT rules;
    double       sum = 0.0, squares = 0.0, augen = 0.0;
    int          wins = 0, baseWins = 0, n = 0;
    const auto   start = std::chrono::steady_clock::now();
    for ( int d = 0; d < deals; ++d )
    {
        const std::uint64_t seed   = 5000 + static_cast<std::uint64_t>( d );
        const int           seat   = d % PlayerCount;
        const Game          strong = play( rules, seed, seat, samples );
        const Game          simple = play( rules, seed, -1, samples );
        if ( strong.contract() != ContractE::NORMAL || simple.contract() != ContractE::NORMAL )
            continue;
        const double diff = strong.score().m_playerScores[ seat ] - simple.score().m_playerScores[ seat ];
        sum += diff;
        squares += diff * diff;
        augen += strong.pointsOf( strong.partyOf( seat ) ) - simple.pointsOf( simple.partyOf( seat ) );
        wins += strong.score().m_winner == strong.partyOf( seat ) ? 1 : 0;
        baseWins += simple.score().m_winner == simple.partyOf( seat ) ? 1 : 0;
        ++n;
    }
    const double seconds = std::chrono::duration<double>( std::chrono::steady_clock::now() - start ).count();
    const double mean    = sum / n;
    const double sd      = std::sqrt( std::max( 0.0, squares / n - mean * mean ) );
    std::printf( "%d deals (normal games), %d samples per decision, %.1f s\n", n, samples, seconds );
    std::printf( "strong bot instead of a simple one: %+.2f game points per game (+-%.2f), %+.1f Augen for its party\n",
                 mean, 1.96 * sd / std::sqrt( static_cast<double>( n ) ), augen / n );
    std::printf( "its party won %.1f %% of the games, with a simple bot in the seat %.1f %%\n", 100.0 * wins / n,
                 100.0 * baseWins / n );
    return 0;
}
