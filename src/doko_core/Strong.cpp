/** @file Strong.cpp
 *  @brief The strong bot and the endgame solver.
 *  @author DokoCount
 */
#include "doko_core/Strong.h"

#include "doko_core/Bot.h"
#include "doko_core/Rollout.h"

#include <algorithm>
#include <atomic>
#include <limits>
#include <thread>

namespace doko
{

namespace
{

constexpr double ScoreWeight = 40.0; ///< game points against Augen in the utility

/** @brief The cards a player may play, each kind once.
 *  @param[in] game the game
 *  @return the different allowed cards
 */
std::vector<Card> distinctLegal( const Game &game )
{
    std::vector<Card> legal = game.legal();
    std::vector<Card> out;
    for ( const Card &c : legal )
        if ( std::find( out.begin(), out.end(), c ) == out.end() )
            out.push_back( c );
    return out;
}

/** @brief The value of a finished game for a party: its Augen, or (scored) its game points first, then its Augen.
 *  @param[in] game the finished game
 *  @param[in] party the party
 *  @param[in] scored count the game points (TSR 7.2, special points included) before the Augen
 *  @return the value
 */
int endValue( const Game &game, PartyE party, bool scored )
{
    if ( !scored )
        return game.pointsOf( party );
    const int value = game.score().m_value; // seen from Re: Re's lines minus Kontra's
    return ( party == PartyE::RE ? value : -value ) * EndgameScoreUnit + game.pointsOf( party );
}

/** @brief Alpha-beta search of the rest of a game with all hands open.
 *  @param[in] game the position
 *  @param[in] party the party whose value is maximised
 *  @param[in] alpha the best the maximising side has already
 *  @param[in] beta the best the minimising side has already
 *  @param[in] scored the value is endValue() with the game points, not only the Augen
 *  @return the party's value at the end
 */
int search( const Game &game, PartyE party, int alpha, int beta, bool scored = false )
{
    if ( game.isOver() )
        return endValue( game, party, scored );
    const bool maximise = game.partyOf( game.toPlay() ) == party;
    int        best     = maximise ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    for ( const Card &c : distinctLegal( game ) )
    {
        Game next = game;
        next.play( c );
        const int v = search( next, party, alpha, beta, scored );
        if ( maximise )
        {
            best  = std::max( best, v );
            alpha = std::max( alpha, v );
        }
        else
        {
            best = std::min( best, v );
            beta = std::min( beta, v );
        }
        if ( alpha >= beta )
            break;
    }
    return best;
}

/** @brief Plays a game to the end: the simple bots, and the last tricks solved exactly by both sides.
 *  @param[in,out] game the game
 *  @param[in,out] rng random numbers for the bots
 *  @param[in] exactTricks from this many tricks left the rest is solved exactly
 *  @param[in] style the simple bots' settings
 */
void playOut( Game &game, Rng &rng, int exactTricks, const BotStyleT &style )
{
    while ( !game.isOver() )
    {
        if ( game.rules().trickCount() - game.trickIndex() <= exactTricks && game.contract() != ContractE::WEDDING )
        {
            // Each side plays the card that is best for it with open hands.
            const PartyE mover = game.partyOf( game.toPlay() );
            Card         best  = game.legal().front();
            int          bestV = -1;
            for ( const Card &c : distinctLegal( game ) )
            {
                Game next = game;
                next.play( c );
                const int v = search( next, mover, -1, DeckPoints + 1 );
                if ( v > bestV )
                {
                    bestV = v;
                    best  = c;
                }
            }
            game.play( best );
            continue;
        }
        if ( game.current().m_played == 0 )
            botCalls( game, style, rng );
        game.play( botCard( game, style, rng ) );
    }
}

} // namespace

int solveEndgame( const Game &game, PartyE party )
{
    return search( game, party, -1, DeckPoints + 1 );
}

int solveEndgameScore( const Game &game, PartyE party )
{
    return search( game, party, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), true );
}

namespace
{

/** What one sampled world gave for each card. */
struct WorldT
{
    bool                m_ok     = false; ///< a fitting world was found
    double              m_weight = 1.0;   ///< how well it explains the others' play
    std::vector<double> m_value;          ///< per card: the utility
    std::vector<double> m_points;         ///< per card: the own party's Augen
    std::vector<double> m_score;          ///< per card: the player's game points
};

/** @brief Samples one world and plays every card in it.
 *  @param[in] game the position
 *  @param[in] cards the cards to judge
 *  @param[in] seed this world's random numbers
 *  @param[in] options how to think
 *  @return the outcome
 */
WorldT judgeWorld( const Game &game, const std::vector<Card> &cards, std::uint64_t seed, const StrongOptionsT &options )
{
    WorldT              out;
    const int           seat = game.toPlay();
    Rng                 rng( seed );
    std::optional<Game> world = sampleWorld( game, seat, rng, out.m_weight, options.m_miss, options.m_softRules, options.m_model,
                                             options.m_callMiss );
    if ( !world )
        return out;
    out.m_ok                   = true;
    const std::uint64_t branch = rng.next();
    for ( const Card &c : cards )
    {
        Game g = *world;
        g.play( c );
        Rng play( branch ); // the same bot choices for every card
        playOut( g, play, options.m_exactTricks, options.m_model );
        const double score = g.score().m_playerScores[ seat ];
        const double augen = g.pointsOf( g.partyOf( seat ) );
        out.m_value.push_back( score * ScoreWeight + augen );
        out.m_points.push_back( augen );
        out.m_score.push_back( score );
    }
    return out;
}

/** @brief Runs a job for the numbers 0 to count - 1 on several threads.
 *  @param[in] count how many
 *  @param[in] threads at most this many threads, 0 for the device's cores (at most 8)
 *  @param[in] job called once per number
 */
template <typename JobT> void parallelFor( int count, int threads, const JobT &job )
{
    int n = threads > 0 ? threads : static_cast<int>( std::min( 8u, std::max( 1u, std::thread::hardware_concurrency() ) ) );
    n     = std::min( n, count );
    if ( n <= 1 )
    {
        for ( int i = 0; i < count; ++i )
            job( i );
        return;
    }
    std::atomic<int>         next{ 0 };
    std::vector<std::thread> pool;
    for ( int t = 0; t < n; ++t )
        pool.emplace_back(
            [&]()
            {
                for ( int i = next++; i < count; i = next++ )
                    job( i );
            } );
    for ( std::thread &t : pool )
        t.join();
}

} // namespace

std::vector<CardValueT> evaluateCards( const Game &game, int samples, std::uint64_t seed, const StrongOptionsT &options )
{
    const std::vector<Card> cards = distinctLegal( game );
    std::vector<CardValueT> values;
    for ( const Card &c : cards )
        values.push_back( { c } );
    if ( cards.size() <= 1 || samples <= 0 )
        return values;
    // Worlds in batches; each world has its own seed, so the result does not depend on the threads.
    std::vector<WorldT> worlds;
    int                 found = 0;
    for ( int start = 0; found < samples && start < samples * 3; )
    {
        const int batch = samples - found;
        worlds.resize( start + batch );
        parallelFor( batch, options.m_threads,
                     [&]( int i )
                     {
                         const std::uint64_t own = seed * 0x9E3779B97F4A7C15ull + static_cast<std::uint64_t>( start + i ) + 1;
                         worlds[ start + i ]     = judgeWorld( game, cards, own, options );
                     } );
        for ( int i = start; i < start + batch; ++i )
            found += worlds[ i ].m_ok ? 1 : 0;
        start += batch;
    }
    double total = 0.0;
    for ( const WorldT &w : worlds )
    {
        if ( !w.m_ok )
            continue;
        total += w.m_weight;
        for ( size_t k = 0; k < values.size(); ++k )
        {
            values[ k ].m_value += w.m_weight * w.m_value[ k ];
            values[ k ].m_points += w.m_weight * w.m_points[ k ];
            values[ k ].m_score += w.m_weight * w.m_score[ k ];
        }
    }
    if ( total > 0.0 )
        for ( CardValueT &v : values )
        {
            v.m_value /= total;
            v.m_points /= total;
            v.m_score /= total;
        }
    // A character's liking for trump leads.
    if ( options.m_trumpLead != 0.0 && game.current().m_played == 0 )
        for ( CardValueT &v : values )
            if ( isTrump( v.m_card, game.type() ) )
                v.m_value += options.m_trumpLead;
    std::stable_sort( values.begin(), values.end(), []( const CardValueT &a, const CardValueT &b ) { return a.m_value > b.m_value; } );
    return values;
}

Card strongCard( const Game &game, int samples, std::uint64_t seed, const StrongOptionsT &options )
{
    const std::vector<CardValueT> values = evaluateCards( game, samples, seed, options );
    return values.empty() ? game.legal().front() : values.front().m_card;
}

void strongCalls( Game &game, std::uint64_t seed, double bias )
{
    const int seat = game.toPlay();
    if ( ( game.contract() != ContractE::NORMAL && game.contract() != ContractE::POVERTY ) || game.calls( game.partyOf( seat ) ) != CallE::NONE ||
         !game.mayCall( seat, CallE::PARTY ) || static_cast<int>( game.hand( seat ).size() ) != game.rules().handSize() )
        return;
    const RolloutT r = rollout( game, seat, 60, seed );
    if ( r.m_games < 20 )
        return;
    // A margin against the noise of 60 deals. Measured in the arena (11.12.2026, 1000 deals among simple bots):
    // margins 0.15 lower gained 0.03 game points per game (95 %: 0.02), 0.3 lower no more than that.
    if ( r.m_no90Legal && r.m_evNo90 > r.m_evCall + 0.15 + bias && r.m_evNo90 > r.m_evPass + 0.35 + bias )
        game.call( seat, CallE::NO90 );
    else if ( r.m_evCall > r.m_evPass + 0.1 + bias )
        game.call( seat, CallE::PARTY );
}

bool bestSolo( const RulesT &rules, const std::vector<Card> &hand, int seat, int leader, std::uint64_t seed, GameTypeE &type,
               double margin )
{
    static const GameTypeE kinds[] = { GameTypeE::SOLO_QUEENS, GameTypeE::SOLO_JACKS,  GameTypeE::SOLO_CLUBS,
                                       GameTypeE::SOLO_SPADES, GameTypeE::SOLO_HEARTS, GameTypeE::SOLO_DIAMONDS,
                                       GameTypeE::SOLO_ACES };
    double best = margin; // a solo must bring more than about a normal game won
    bool   any  = false;
    for ( const GameTypeE kind : kinds )
    {
        // Only solos the hand has a chance in: at least half the hand trumps (aces for the Fleischloser).
        int strong = 0;
        for ( const Card &c : hand )
            strong += kind == GameTypeE::SOLO_ACES ? ( c.m_rank == RankE::ACE || c.m_rank == RankE::TEN ? 1 : 0 )
                                                   : ( isTrump( c, kind ) ? 1 : 0 );
        if ( strong * 2 < static_cast<int>( hand.size() ) )
            continue;
        const RolloutT r = rolloutSolo( rules, hand, seat, leader, kind, 80, seed );
        if ( r.m_evPass > best )
        {
            best = r.m_evPass;
            type = kind;
            any  = true;
        }
    }
    return any;
}

} // namespace doko
