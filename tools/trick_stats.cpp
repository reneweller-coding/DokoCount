/** @file trick_stats.cpp
 *  @brief Plays many bot games and prints what the trainer's tasks will be made of: the points of the tricks, how
 *         often which value comes up, wins, announcements and special points, for both decks.
 *
 *      trick_stats [games per deck, default 10000] [seed]
 *
 *  @author DokoCount
 */
#include "doko_core/Bot.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <vector>

using namespace doko;

namespace
{

/** @brief Plays the games of one deck and prints the figures.
 *  @param[in] nines with or without nines
 *  @param[in] games how many games
 *  @param[in] seed the first seed
 *  @return the number of broken games (illegal card, wrong total); 0 is right
 */
int report( bool nines, int games, std::uint64_t seed )
{
    RulesT rules;
    rules.m_nines = nines;
    std::map<int, int> values;
    long long          tricks     = 0;
    long long          pointsSum  = 0;
    int                broken     = 0;
    int                reWins     = 0;
    int                calls      = 0;
    int                weddings   = 0;
    int                foxes      = 0;
    int                doppelkopf = 0;
    int                karlchen   = 0;
    const auto         start      = std::chrono::steady_clock::now();
    for ( int g = 0; g < games; ++g )
    {
        const Game   game  = playBotGame( rules, seed + static_cast<std::uint64_t>( g ) );
        const ScoreT score = game.score();
        if ( !game.isOver() || score.m_points[ 0 ] + score.m_points[ 1 ] != DeckPoints )
            ++broken;
        for ( const TrickT &t : game.tricks() )
        {
            ++values[ t.points() ];
            ++tricks;
            pointsSum += t.points();
        }
        reWins += score.m_winner == PartyE::RE ? 1 : 0;
        calls += game.callEvents().empty() ? 0 : 1;
        weddings += game.declarer() >= 0 ? 1 : 0;
        for ( const ScoreLineT &line : score.m_lines )
        {
            foxes += line.m_what == "fox" ? 1 : 0;
            doppelkopf += line.m_what == "doppelkopf" ? 1 : 0;
            karlchen += line.m_what == "karlchen" ? 1 : 0;
        }
    }
    const double seconds = std::chrono::duration<double>( std::chrono::steady_clock::now() - start ).count();

    std::printf( "\n== %s: %d games, %lld tricks, %.0f games/s\n", nines ? "with nines" : "without nines", games, tricks,
                 games / seconds );
    std::printf( "mean points per trick %.2f (all cards: %.2f)\n", static_cast<double>( pointsSum ) / tricks,
                 static_cast<double>( DeckPoints ) / rules.trickCount() );
    std::printf( "Re wins %.1f %%, games with an announcement %.1f %%, weddings %.1f %%\n", 100.0 * reWins / games,
                 100.0 * calls / games, 100.0 * weddings / games );
    std::printf( "per game: Fuchs caught %.2f, Doppelkopf %.2f, Karlchen %.2f\n", static_cast<double>( foxes ) / games,
                 static_cast<double>( doppelkopf ) / games, static_cast<double>( karlchen ) / games );

    std::vector<std::pair<int, int>> sorted( values.begin(), values.end() );
    std::sort( sorted.begin(), sorted.end(), []( auto a, auto b ) { return a.second > b.second; } );
    std::printf( "most common trick values:" );
    for ( size_t i = 0; i < std::min<size_t>( 12, sorted.size() ); ++i )
        std::printf( " %d (%.1f %%)", sorted[ i ].first, 100.0 * sorted[ i ].second / tricks );
    std::printf( "\nall values:\n" );
    for ( const auto &[ value, count ] : values )
        std::printf( "  %3d %6.2f %%\n", value, 100.0 * count / tricks );
    std::printf( "broken games: %d\n", broken );
    return broken;
}

} // namespace

/** @brief Runs both decks.
 *  @param[in] argc the number of arguments
 *  @param[in] argv games per deck, seed
 *  @return 0 when no game broke
 */
int main( int argc, char **argv )
{
    const int           games = argc > 1 ? std::atoi( argv[ 1 ] ) : 10000;
    const std::uint64_t seed  = argc > 2 ? std::strtoull( argv[ 2 ], nullptr, 10 ) : 1;
    int                 broken = report( false, games, seed );
    broken += report( true, games, seed );
    return broken == 0 ? 0 : 1;
}
