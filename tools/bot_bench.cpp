/** @file bot_bench.cpp
 *  @brief The yardstick for the bots: fixed positions from fixed seeds, each with a card that is clearly right, and
 *         how often each level of opponents plays it.
 *
 *      bot_bench [positions per kind, default 25]
 *
 *  A position counts only when a simple rule of the game and a deep search (300 samples) agree, with the right
 *  cards at least half a game point (20 utility) ahead of every other card; ties such as a ten smeared instead of
 *  the Fuchs are left out.
 *
 *  The kinds, all for the last card of a trick from the player's own view (PartyView):
 *  - smear: the known partner holds the trick and no card of the hand can take it: give the most Augen.
 *  - cheap: a known opponent holds the trick and no card can take it: give the fewest Augen.
 *  - take: a known opponent holds a trick of 10 Augen or more and a card can take it: take it.
 *  - partner: the known partner holds the trick and a card that does not take it exists: do not take it.
 *
 *  The same seeds give the same positions, so the numbers are comparable between versions of the bots. The rules
 *  can lose against the bots' deeper search now and then (keeping a trump for later is sometimes worth more), so
 *  100 % is not the aim; a drop between versions is what to look for.
 *  @author DokoCount
 */
#include "doko_core/Bot.h"
#include "doko_core/Round.h"
#include "doko_core/Strong.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace doko;

namespace
{

/** One position: the game before the card, and the cards that are right. */
struct PositionT
{
    Game              m_game;  ///< the game, the player to play is judged
    std::vector<Card> m_right; ///< the right cards
};

/** The kinds of positions. */
const char *const Kinds[] = { "smear", "cheap", "take", "partner" };

/** @brief Which kind a position is, and the right cards.
 *  @param[in] game the game before the last card of a trick
 *  @param[out] right the right cards
 *  @return the kind 0 to 3, or -1 when the position is none of them
 */
int classify( const Game &game, std::vector<Card> &right )
{
    const TrickT &trick = game.current();
    if ( trick.m_played != PlayerCount - 1 )
        return -1;
    const int        seat = game.toPlay();
    const PartyView  view( game, seat );
    int              best = 0;
    for ( int i = 1; i < trick.m_played; ++i )
        if ( beats( trick.m_cards[ i ], trick.m_cards[ best ], game.type(), game.rules() ) )
            best = i;
    const int               holder = trick.playerAt( best );
    const std::vector<Card> legal  = game.legal();
    if ( legal.size() < 2 )
        return -1;
    std::vector<Card> taking, other;
    for ( const Card &c : legal )
        ( beats( c, trick.m_cards[ best ], game.type(), game.rules() ) ? taking : other ).push_back( c );
    right.clear();
    auto byPoints = [&]( const std::vector<Card> &cards, bool most )
    {
        int edge = most ? -1 : 99;
        for ( const Card &c : cards )
            edge = most ? std::max( edge, points( c ) ) : std::min( edge, points( c ) );
        for ( const Card &c : cards )
            if ( points( c ) == edge )
                right.push_back( c );
        // Only a real choice counts.
        return right.size() < cards.size();
    };
    if ( view.isPartner( holder ) && taking.empty() )
        return byPoints( other, true ) ? 0 : -1;
    if ( view.isOpponent( holder ) && taking.empty() )
        return byPoints( other, false ) ? 1 : -1;
    if ( view.isOpponent( holder ) && !taking.empty() && !other.empty() && trick.points() >= 10 )
    {
        right = taking;
        return 2;
    }
    if ( view.isPartner( holder ) && !taking.empty() && !other.empty() )
    {
        right = other;
        return 3;
    }
    return -1;
}

/** @brief Whether the deep search agrees clearly with the rule.
 *  @param[in] game the position
 *  @param[in] right the rule's cards
 *  @param[in] seed the search's seed
 *  @return true when the best card is a right one and every other card is at least 20 utility behind
 */
bool clear( const Game &game, const std::vector<Card> &right, std::uint64_t seed )
{
    const std::vector<CardValueT> values = evaluateCards( game, 300, seed );
    if ( values.empty() || std::find( right.begin(), right.end(), values.front().m_card ) == right.end() )
        return false;
    for ( const CardValueT &v : values )
        if ( std::find( right.begin(), right.end(), v.m_card ) == right.end() )
            return values.front().m_value - v.m_value >= 20.0;
    return false;
}

} // namespace

int main( int argc, char **argv )
{
    const int count = argc > 1 ? std::max( 1, std::atoi( argv[ 1 ] ) ) : 25;
    // Collect the positions from games of simple bots with fixed seeds.
    std::vector<PositionT> positions[ 4 ];
    const RulesT           rules;
    for ( std::uint64_t seed = 1; seed < 100000; ++seed )
    {
        bool full = true;
        for ( const auto &p : positions )
            full = full && static_cast<int>( p.size() ) >= count;
        if ( full )
            break;
        Rng  rng( seed );
        Game game( rules, dealHands( rules, rng ), static_cast<int>( seed % PlayerCount ) );
        while ( !game.isOver() )
        {
            botCalls( game, BotStyleT(), rng );
            std::vector<Card> right;
            const int         kind = classify( game, right );
            // One position per game and kind keeps them varied.
            if ( kind >= 0 && static_cast<int>( positions[ kind ].size() ) < count &&
                 ( positions[ kind ].empty() || positions[ kind ].back().m_game.dealt( 0 ) != game.dealt( 0 ) ) &&
                 clear( game, right, seed ) )
                positions[ kind ].push_back( { game, right } );
            game.play( botCard( game, BotStyleT(), rng ) );
        }
    }
    std::printf( "positions per kind: %d (same seeds every run)\n\n%-8s", count, "level" );
    for ( const char *k : Kinds )
        std::printf( " %8s", k );
    std::printf( " %8s %10s\n", "all", "ms/card" );
    for ( int level = 0; level < LevelCount; ++level )
    {
        std::printf( "%-8d", level );
        int        right = 0, all = 0;
        const auto start = std::chrono::steady_clock::now();
        for ( int kind = 0; kind < 4; ++kind )
        {
            int hits = 0;
            for ( size_t i = 0; i < positions[ kind ].size(); ++i )
            {
                const PositionT &p    = positions[ kind ][ i ];
                const Card       card = levelCard( p.m_game, level, 1000 + i );
                hits += std::find( p.m_right.begin(), p.m_right.end(), card ) != p.m_right.end() ? 1 : 0;
            }
            right += hits;
            all += static_cast<int>( positions[ kind ].size() );
            std::printf( " %7.0f%%", positions[ kind ].empty() ? 0.0 : 100.0 * hits / positions[ kind ].size() );
        }
        const double ms =
            std::chrono::duration<double, std::milli>( std::chrono::steady_clock::now() - start ).count() / std::max( 1, all );
        std::printf( " %7.0f%% %10.1f\n", all ? 100.0 * right / all : 0.0, ms );
    }
    return 0;
}
