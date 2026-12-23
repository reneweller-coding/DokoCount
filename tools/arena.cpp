/** @file arena.cpp
 *  @brief The arena: how much better one kind of player is than another, in game points per game.
 *
 *      arena <deals> <A> <B> [threads, default 16] [field]
 *
 *  A and B are players such as L1 (the simple bot) or L3 (the strong bot with 30 samples), optionally with
 *  settings of the strong bot after slashes: L3/m0.5 (reading the play, miss factor 0.5), L3/s0 (without the
 *  older fixed conclusions), L3/e4 (the last 4 tricks solved exactly), L3/n60 (60 samples), L3/c0 (no strong
 *  announcements: the simple bot's), L1/r0 or L3/r0 (the simple bot without counting the suit runs), L1/t0.2 (it
 *  leads an ace from a run chance of 20 %), L3/b-0.15 (announcement margins 0.15 lower), L3/o0.5 (in the studied
 *  seat a solo worth 0.5 more than a normal game), L3/k0.3 (reading the announcements), L0/y0 (the beginner's
 *  slips are any card), L1/z0 (no conventions), L3/z2 (the signs of the conventions always), L1/f1 (Kreuz and Pik led
 *  again after their first run).
 *
 *  Duplicate play: every deal is played once with four B, and four more times with A in one seat and B in the
 *  others. A's gain is his seat's score minus B's score in the same seat of the same deal; the good and bad hands
 *  cancel out. With a field (e.g. L1), A and B instead take turns in the same seat of the same deal with the field
 *  in the other seats: much cheaper for comparing two settings of the strong bot. Games are the dealt normal
 *  games (weddings included as dealt, no solos). The program runs at a low priority on Windows.
 *
 *  @author DokoCount
 */
#include "doko_core/Bot.h"
#include "doko_core/Round.h"
#include "doko_core/Strong.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
extern "C" __declspec( dllimport ) void *__stdcall GetCurrentProcess();
extern "C" __declspec( dllimport ) int __stdcall SetPriorityClass( void *process, unsigned long priority );
#endif

using namespace doko;

namespace
{

/** One kind of player. */
struct PlayerT
{
    int            m_level  = 1;    ///< the level (0 to LevelCount - 1)
    int            m_samples = 0;   ///< samples of the strong bot, 0: the level's
    bool           m_calls  = true; ///< strong announcements (strong levels)
    bool           m_typical = true; ///< level 0: typical slips instead of any card
    double         m_callBias = 0.0;  ///< added to the margins of the strong announcements
    double         m_soloMargin = -1.0; ///< in the studied seat: play a solo worth this much more, -1: never
    StrongOptionsT m_options;       ///< the strong bot's settings
    HabitsT        m_habits;        ///< how it keeps to the conventions
};

/** @brief Reads a player like "L3/m0.5/e4".
 *  @param[in] text the description
 *  @return the player
 */
PlayerT parse( const std::string &text )
{
    PlayerT p;
    size_t  at = 1;
    p.m_level  = std::atoi( text.c_str() + at );
    p.m_options.m_threads = 1; // the arena runs deals in parallel
    for ( size_t slash = text.find( '/' ); slash != std::string::npos; slash = text.find( '/', slash + 1 ) )
    {
        const char   key   = text[ slash + 1 ];
        const double value = std::atof( text.c_str() + slash + 2 );
        if ( key == 'm' )
            p.m_options.m_miss = value;
        else if ( key == 's' )
            p.m_options.m_softRules = value != 0.0;
        else if ( key == 'e' )
            p.m_options.m_exactTricks = static_cast<int>( value );
        else if ( key == 'n' )
            p.m_samples = static_cast<int>( value );
        else if ( key == 'c' )
            p.m_calls = value != 0.0;
        else if ( key == 'r' )
            p.m_options.m_model.m_countRuns = value != 0.0;
        else if ( key == 't' )
            p.m_options.m_model.m_aceChance = value;
        else if ( key == 'v' )
            p.m_options.m_model.m_leadRules = static_cast<int>( value );
        else if ( key == 'b' )
            p.m_callBias = value;
        else if ( key == 'o' )
            p.m_soloMargin = value;
        else if ( key == 'y' )
            p.m_typical = value != 0.0;
        else if ( key == 'k' )
            p.m_options.m_callMiss = value;
        else if ( key == 'z' )
            p.m_habits.m_signs = static_cast<SignsE>( static_cast<int>( value ) );
        else if ( key == 'f' )
            p.m_habits.m_followUp = value != 0.0;
    }
    p.m_options.m_model.m_conventions = p.m_habits.m_signs != SignsE::NONE;
    p.m_options.m_model.m_followUp    = p.m_habits.m_followUp;
    return p;
}

/** @brief One move of a player: announcements, then the card.
 *  @param[in,out] game the game; the player is toPlay()
 *  @param[in] p the player
 *  @param[in] moment the random numbers of this moment
 */
void move( Game &game, const PlayerT &p, std::uint64_t moment )
{
    const int samples = p.m_samples > 0 ? p.m_samples : levelSamples( p.m_level );
    if ( samples > 0 )
    {
        if ( p.m_calls )
            strongCalls( game, moment, p.m_callBias );
        else
        {
            Rng rng( moment );
            botCalls( game, BotStyleT(), rng );
        }
        BotStyleT asked     = p.m_options.m_model;
        asked.m_conventions = p.m_habits.m_signs == SignsE::ALWAYS;
        const std::optional<Card> sign = conventionCard( game, asked );
        game.play( sign ? *sign : strongCard( game, samples, moment, p.m_options ) );
        return;
    }
    if ( p.m_level == 1 )
    {
        // The simple bot with the arena's settings.
        Rng rng( moment );
        botCalls( game, p.m_options.m_model, rng );
        game.play( botCard( game, p.m_options.m_model, rng ) );
        return;
    }
    levelCalls( game, p.m_level, moment );
    if ( p.m_level == 0 )
    {
        Rng rng( moment );
        game.play( beginnerCard( game, rng, p.m_typical ) );
        return;
    }
    game.play( levelCard( game, p.m_level, moment ) );
}

/** @brief Plays one deal.
 *  @param[in] seed the deal
 *  @param[in] a the player in seat aSeat
 *  @param[in] b the players in the other seats
 *  @param[in] aSeat A's seat, -1 for four B
 *  @param[in] field when given, the players in the other seats (B is not used then)
 *  @return the finished game
 */
Game play( std::uint64_t seed, const PlayerT &a, const PlayerT &b, int aSeat, const PlayerT *field = nullptr )
{
    const RulesT rules;
    Rng          deal( seed );
    const auto   hands  = dealHands( rules, deal );
    const int    leader = static_cast<int>( seed % PlayerCount );
    Game         game( rules, hands, leader );
    GameTypeE    type = GameTypeE::NORMAL;
    if ( aSeat >= 0 && a.m_soloMargin >= 0.0 &&
         bestSolo( rules, hands[ aSeat ], aSeat, leader, seed + 77, type, a.m_soloMargin ) )
        game = Game::solo( rules, hands, leader, aSeat, type );
    while ( !game.isOver() )
    {
        const int           seat   = game.toPlay();
        const std::uint64_t moment = seed * 1000 + static_cast<std::uint64_t>( game.trickIndex() * 4 + game.current().m_played );
        move( game, seat == aSeat ? a : field ? *field : b, moment * 4 + static_cast<std::uint64_t>( seat ) );
    }
    return game;
}

} // namespace

/** @brief Runs the arena.
 *  @param[in] argc the number of arguments
 *  @param[in] argv deals, A, B, threads
 *  @return 0, or 1 for wrong arguments
 */
int main( int argc, char **argv )
{
    if ( argc < 4 )
    {
        std::printf( "arena <deals> <A> <B> [threads]   e.g. arena 400 L3/m0.5 L3\n" );
        return 1;
    }
#ifdef _WIN32
    SetPriorityClass( GetCurrentProcess(), 0x00004000 ); // BELOW_NORMAL_PRIORITY_CLASS
#endif
    const int     deals   = std::max( 1, std::atoi( argv[ 1 ] ) );
    const PlayerT a       = parse( argv[ 2 ] );
    const PlayerT b       = parse( argv[ 3 ] );
    const int     threads = argc > 4 ? std::max( 1, std::atoi( argv[ 4 ] ) ) : 16;
    const bool    fielded = argc > 5;
    const PlayerT field   = fielded ? parse( argv[ 5 ] ) : PlayerT();

    std::mutex       lock;
    std::atomic<int> next{ 0 };
    double           sum = 0.0, squares = 0.0, augen = 0.0, wins = 0.0, baseWins = 0.0;
    int              n = 0;
    const auto       start = std::chrono::steady_clock::now();
    auto             work  = [&]()
    {
        for ( int d = next++; d < deals; d = next++ )
        {
            const std::uint64_t seed = 90000 + static_cast<std::uint64_t>( d );
            std::optional<Game> base0;
            if ( !fielded )
                base0 = play( seed, a, b, -1 );
            // One sample per deal: the mean over A's four seats, so the deals are independent for the error bar.
            double gain = 0.0, gainAugen = 0.0, won = 0.0, baseWon = 0.0;
            for ( int seat = 0; seat < PlayerCount; ++seat )
            {
                const Game g    = fielded ? play( seed, a, b, seat, &field ) : play( seed, a, b, seat );
                const Game base = fielded ? play( seed, b, b, seat, &field ) : *base0;
                gain += g.score().m_playerScores[ seat ] - base.score().m_playerScores[ seat ];
                gainAugen += g.pointsOf( g.partyOf( seat ) ) - base.pointsOf( base.partyOf( seat ) );
                won += g.score().m_winner && *g.score().m_winner == g.partyOf( seat ) ? 1.0 : 0.0;
                baseWon += base.score().m_winner && *base.score().m_winner == base.partyOf( seat ) ? 1.0 : 0.0;
            }
            gain /= PlayerCount;
            std::lock_guard<std::mutex> guard( lock );
            sum += gain;
            squares += gain * gain;
            augen += gainAugen / PlayerCount;
            wins += won / PlayerCount;
            baseWins += baseWon / PlayerCount;
            ++n;
        }
    };
    std::vector<std::thread> pool;
    for ( int t = 0; t < threads; ++t )
        pool.emplace_back( work );
    for ( std::thread &t : pool )
        t.join();
    const double seconds = std::chrono::duration<double>( std::chrono::steady_clock::now() - start ).count();
    const double mean    = sum / n;
    const double sd      = std::sqrt( std::max( 0.0, squares / n - mean * mean ) );
    std::printf( "%s vs %s%s%s: %d deals x 4 seats, %.0f s\n", argv[ 2 ], argv[ 3 ], fielded ? " among " : "",
                 fielded ? argv[ 5 ] : "", n, seconds );
    std::printf( "  gain %+.3f game points per game (95%%: +-%.3f), %+.1f Augen for its party\n", mean,
                 1.96 * sd / std::sqrt( static_cast<double>( n ) ), augen / n );
    std::printf( "  won %.1f %% of the games, B in the same seat %.1f %%\n", 100.0 * wins / n, 100.0 * baseWins / n );
    return 0;
}
