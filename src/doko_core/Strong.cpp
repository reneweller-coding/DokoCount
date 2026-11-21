/** @file Strong.cpp
 *  @brief The strong bot and the endgame solver.
 *  @author DokoCount
 */
#include "doko_core/Strong.h"

#include "doko_core/Bot.h"
#include "doko_core/Rollout.h"

#include <algorithm>
#include <limits>

namespace doko
{

namespace
{

constexpr int ExactTricks = 3;  ///< from this many tricks left the rest is solved exactly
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

/** @brief Alpha-beta search of the rest of a game with all hands open.
 *  @param[in] game the position
 *  @param[in] party the party whose Augen are maximised
 *  @param[in] alpha the best the maximising side has already
 *  @param[in] beta the best the minimising side has already
 *  @return the party's Augen at the end
 */
int search( const Game &game, PartyE party, int alpha, int beta )
{
    if ( game.isOver() )
        return game.pointsOf( party );
    const bool maximise = game.partyOf( game.toPlay() ) == party;
    int        best     = maximise ? -1 : DeckPoints + 1;
    for ( const Card &c : distinctLegal( game ) )
    {
        Game next = game;
        next.play( c );
        const int v = search( next, party, alpha, beta );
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
 */
void playOut( Game &game, Rng &rng )
{
    const BotStyleT style;
    while ( !game.isOver() )
    {
        if ( game.rules().trickCount() - game.trickIndex() <= ExactTricks && game.contract() != ContractE::WEDDING )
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

std::vector<CardValueT> evaluateCards( const Game &game, int samples, std::uint64_t seed )
{
    const int               seat  = game.toPlay();
    const std::vector<Card> cards = distinctLegal( game );
    std::vector<CardValueT> values;
    for ( const Card &c : cards )
        values.push_back( { c } );
    if ( cards.size() <= 1 )
        return values;
    Rng rng( seed );
    int worlds = 0;
    for ( int s = 0; s < samples * 3 && worlds < samples; ++s )
    {
        std::optional<Game> world = sampleWorld( game, seat, rng );
        if ( !world )
            continue;
        ++worlds;
        const std::uint64_t branch = rng.next();
        for ( CardValueT &v : values )
        {
            Game g = *world;
            g.play( v.m_card );
            Rng play( branch ); // the same bot choices for every card
            playOut( g, play );
            const PartyE party = g.partyOf( seat );
            const double score = g.score().m_playerScores[ seat ];
            const double augen = g.pointsOf( party );
            v.m_value += score * ScoreWeight + augen;
            v.m_points += augen;
            v.m_score += score;
        }
    }
    if ( worlds > 0 )
        for ( CardValueT &v : values )
        {
            v.m_value /= worlds;
            v.m_points /= worlds;
            v.m_score /= worlds;
        }
    std::stable_sort( values.begin(), values.end(), []( const CardValueT &a, const CardValueT &b ) { return a.m_value > b.m_value; } );
    return values;
}

Card strongCard( const Game &game, int samples, std::uint64_t seed )
{
    const std::vector<CardValueT> values = evaluateCards( game, samples, seed );
    return values.empty() ? game.legal().front() : values.front().m_card;
}

void strongCalls( Game &game, std::uint64_t seed )
{
    const int seat = game.toPlay();
    if ( game.contract() != ContractE::NORMAL || game.calls( game.partyOf( seat ) ) != CallE::NONE ||
         !game.mayCall( seat, CallE::PARTY ) || static_cast<int>( game.hand( seat ).size() ) != game.rules().handSize() )
        return;
    const RolloutT r = rollout( game, seat, 60, seed );
    if ( r.m_games < 20 )
        return;
    // A margin against the noise of 60 deals.
    if ( r.m_no90Legal && r.m_evNo90 > r.m_evCall + 0.3 && r.m_evNo90 > r.m_evPass + 0.5 )
        game.call( seat, CallE::NO90 );
    else if ( r.m_evCall > r.m_evPass + 0.25 )
        game.call( seat, CallE::PARTY );
}

bool bestSolo( const RulesT &rules, const std::vector<Card> &hand, int seat, int leader, std::uint64_t seed, GameTypeE &type )
{
    static const GameTypeE kinds[] = { GameTypeE::SOLO_QUEENS, GameTypeE::SOLO_JACKS,  GameTypeE::SOLO_CLUBS,
                                       GameTypeE::SOLO_SPADES, GameTypeE::SOLO_HEARTS, GameTypeE::SOLO_DIAMONDS,
                                       GameTypeE::SOLO_ACES };
    double best = 0.5; // a solo must bring more than about a normal game won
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
