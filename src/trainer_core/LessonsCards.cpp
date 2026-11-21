/** @file LessonsCards.cpp
 *  @brief The Karten course K2 to K7 (PLAN 4a): the own hand, some tricks, then what is still out.
 *  @author DokoCount
 */
#include "trainer_core/Generators.h"

#include "trainer_core/Play.h"

#include <algorithm>

namespace trainer::detail
{

using doko::Card;

namespace
{

/** @brief How many cards of a group are in the other players' hands.
 *  @param[in] game the game as it stands
 *  @param[in] group a suit 0 to 3 or TrumpGroup
 *  @return the count
 */
int groupOut( const doko::Game &game, int group )
{
    int n = 0;
    for ( int p = 1; p < doko::PlayerCount; ++p )
        for ( const Card &c : game.hand( p ) )
            n += doko::followGroup( c, game.type() ) == group ? 1 : 0;
    return n;
}

/** @brief The players who have shown to be out of a group (did not follow a lead of it).
 *  @param[in] game the game as it stands
 *  @param[in] group a suit 0 to 3 or TrumpGroup
 *  @return a bit per seat 1 to 3 (bit 0 for seat 1)
 */
int voidMask( const doko::Game &game, int group )
{
    int mask = 0;
    for ( const doko::TrickT &t : game.tricks() )
    {
        if ( doko::followGroup( t.m_cards[ 0 ], game.type() ) != group )
            continue;
        for ( int i = 1; i < doko::PlayerCount; ++i )
        {
            const int seat = t.playerAt( i );
            if ( seat != 0 && doko::followGroup( t.m_cards[ i ], game.type() ) != group )
                mask |= 1 << ( seat - 1 );
        }
    }
    return mask;
}

/** @brief A card code list for grids: each code twice.
 *  @param[in] codes the codes
 *  @return the list
 */
std::vector<std::string> twice( std::initializer_list<const char *> codes )
{
    std::vector<std::string> out;
    for ( const char *c : codes )
    {
        out.push_back( c );
        out.push_back( c );
    }
    return out;
}

} // namespace

void makeCardTrackTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const doko::Game full   = botGame( task.m_rules, rng );
    const int        tricks = std::min( rung.m_length, static_cast<int>( full.tricks().size() ) - 2 );
    const doko::Game now    = replayPrefix( full, tricks );
    setParties( task, full );
    task.m_hand = full.dealt( 0 );
    task.m_steps.push_back( handStep( full.dealt( 0 ) ) );
    for ( int i = 0; i < tricks; ++i )
        task.m_steps.push_back( trickStep( full.tricks()[ i ] ) );
    const int last = static_cast<int>( task.m_steps.size() ) - 1;

    switch ( rung.m_variant )
    {
    case 2: // the big six
    {
        QuestionT q = choiceQuestion( last, twice( { "HT", "CQ", "SQ" } ), 0, "q.big_six" );
        q.m_kind    = AnswerE::GRID;
        q.m_answer  = cardsOutMask( q.m_choices, now, 0 );
        task.m_questions.push_back( q );
        break;
    }
    case 3: // the plain suits: how many still out
    {
        const int suits = rung.m_estimate ? 3 : 2;
        for ( int s = 0; s < suits; ++s )
            task.m_questions.push_back( numberQuestion( last, groupOut( now, s ), "q.suit_out", s ) );
        break;
    }
    case 4: // who is void in a group
    {
        int group = doko::TrumpGroup;
        for ( const int g : { 0, 1, 2, doko::TrumpGroup } )
            if ( voidMask( now, g ) != 0 && rng.chance( 0.6 ) )
            {
                group = g;
                break;
            }
        QuestionT q = choiceQuestion( last, { "seat.1", "seat.2", "seat.3" }, 0, "q.void", group );
        q.m_kind    = AnswerE::GRID;
        q.m_answer  = voidMask( now, group );
        task.m_questions.push_back( q );
        break;
    }
    case 5: // Füchse and Karlchen, then the other queens (2-2-2)
    {
        QuestionT q = choiceQuestion( last,
                                      rung.m_estimate ? twice( { "DA", "CJ", "SQ", "HQ", "DQ" } ) : twice( { "DA", "CJ" } ),
                                      0, rung.m_estimate ? "q.fox_queens" : "q.fox_karl" );
        q.m_kind   = AnswerE::GRID;
        q.m_answer = cardsOutMask( q.m_choices, now, 0 );
        task.m_questions.push_back( q );
        break;
    }
    case 6: // trumps still out
        task.m_questions.push_back( numberQuestion( last, groupOut( now, doko::TrumpGroup ), "q.trumps_out" ) );
        break;
    default: // 7: is my card the highest still in play?
    {
        const std::vector<Card> &hand = now.hand( 0 );
        Card                     pick = hand.front();
        int                      best = -1;
        for ( const Card &c : hand )
        {
            // Prefer the cards one asks this about: plain aces and tens, high trumps.
            const int interest = ( doko::isTrump( c, now.type() ) ? doko::strength( c, now.type() ) / 10
                                                                  : doko::points( c ) ) +
                                 rng.below( 4 );
            if ( interest > best )
            {
                best = interest;
                pick = c;
            }
        }
        bool       highest = true;
        const int  group   = doko::followGroup( pick, now.type() );
        const Card fox     = { doko::SuitE::DIAMONDS, doko::RankE::ACE };
        // House rule Schweine: the holder's Karo-Asse are the highest trumps (covert ones as soon as they are played).
        const int  swines  = now.swinesSeat();
        const bool mySwine = swines == 0 && pick == fox;
        for ( int p = 1; p < doko::PlayerCount; ++p )
            for ( const Card &c : now.hand( p ) )
            {
                if ( doko::followGroup( c, now.type() ) != group )
                    continue;
                if ( mySwine )
                    continue;
                if ( swines == p && c == fox )
                    highest = false;
                else if ( c == pick )
                    // The other card of the pair: with the house rule the second Herz-Zehn beats the first.
                    highest = highest && !( now.rules().m_secondTenBeatsFirst && c == Card{ doko::SuitE::HEARTS, doko::RankE::TEN } &&
                                            doko::isTrump( c, now.type() ) );
                else if ( doko::strength( c, now.type() ) > doko::strength( pick, now.type() ) )
                    highest = false;
            }
        QuestionT q    = yesNo( last, highest, "q.standing" );
        q.m_promptArgs = { "card." + doko::code( pick ) };
        task.m_questions.push_back( q );
        break;
    }
    }
}

} // namespace trainer::detail
