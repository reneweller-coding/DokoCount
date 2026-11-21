/** @file LessonsParty.cpp
 *  @brief The course "Partner finden" P1 to P4 (PLAN 4b): what the play tells about the parties.
 *  @author DokoCount
 */
#include "trainer_core/Generators.h"

#include <algorithm>

namespace trainer::detail
{

using doko::Card;
using doko::PartyE;

namespace
{

/** @brief P1: after some tricks, who is surely Re, surely Kontra, still open, seen from seat 0.
 *  @param[in,out] task the task
 *  @param[in] full the game
 *  @param[in] tricks how many tricks are shown
 */
void sureSigns( TaskT &task, const doko::Game &full, int tricks )
{
    const doko::Game      now = replayPrefix( full, tricks );
    const doko::PartyView view( now, 0 );
    const int             last = static_cast<int>( task.m_steps.size() ) - 1;
    for ( int p = 1; p < doko::PlayerCount; ++p )
    {
        const std::optional<PartyE> known = view.partyOf( p );
        const int                   truth = !known.has_value() ? 2 : *known == PartyE::RE ? 0 : 1;
        QuestionT q = choiceQuestion( last, { "party.sure_re", "party.sure_kontra", "party.open" }, truth, "q.sure", p );
        q.m_promptArgs = { "seat." + std::to_string( p ) };
        q.m_explain    = "why.sure";
        task.m_questions.push_back( q );
    }
}

} // namespace

void makePartyTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const doko::Game full = botGame( task.m_rules, rng );
    setParties( task, full );
    task.m_hand = full.dealt( 0 );
    task.m_steps.push_back( handStep( full.dealt( 0 ) ) );
    const int tricks = static_cast<int>( full.tricks().size() );

    if ( task.m_type == TaskTypeE::PARTY_BETS )
    {
        // P4: after every trick a bet on each other player's party.
        const int length = rung.m_length < 0 ? tricks - 1 : std::min( rung.m_length, tricks - 1 );
        for ( int i = 0; i < length; ++i )
        {
            task.m_steps.push_back( trickStep( full.tricks()[ i ] ) );
            const int step = static_cast<int>( task.m_steps.size() ) - 1;
            for ( int p = 1; p < doko::PlayerCount; ++p )
            {
                QuestionT q = choiceQuestion(
                    step, { "bet.0", "bet.1", "bet.2", "bet.3", "bet.4" },
                    full.partyOf( p ) == PartyE::RE ? 4 : 0, "q.bet" );
                q.m_grade      = GradeE::BET;
                q.m_promptArgs = { "seat." + std::to_string( p ) };
                task.m_questions.push_back( q );
            }
        }
        task.m_passShare = 0.7;
        return;
    }

    if ( rung.m_variant == 1 )
    {
        const int shown = std::min( rung.m_length, tricks );
        for ( int i = 0; i < shown; ++i )
            task.m_steps.push_back( trickStep( full.tricks()[ i ] ) );
        sureSigns( task, full, shown );
        return;
    }

    // P2: someone gives points into a trick another takes; P3: someone leads trump or trumps an ace.
    for ( int i = 0; i < tricks - 1; ++i )
    {
        const doko::TrickT &t = full.tricks()[ i ];
        task.m_steps.push_back( trickStep( t ) );
        const int step = static_cast<int>( task.m_steps.size() ) - 1;
        if ( rung.m_variant == 2 )
        {
            for ( int pos = 0; pos < doko::PlayerCount; ++pos )
            {
                const int giver = t.playerAt( pos );
                if ( giver == t.m_winner || giver == 0 || t.m_winner == 0 || doko::points( t.m_cards[ pos ] ) < 10 )
                    continue;
                QuestionT q    = yesNo( step, full.partyOf( giver ) == full.partyOf( t.m_winner ), "q.smear" );
                q.m_promptArgs = { "seat." + std::to_string( giver ), "seat." + std::to_string( t.m_winner ) };
                q.m_explain    = "why.smear";
                task.m_questions.push_back( q );
                return;
            }
        }
        else
        {
            const int  leader     = t.m_leader;
            const bool trumpLead  = i < 3 && leader != 0 && doko::isTrump( t.m_cards[ 0 ], full.type() );
            if ( trumpLead )
            {
                QuestionT q    = yesNo( step, full.partyOf( leader ) == PartyE::RE, "q.trump_lead" );
                q.m_promptArgs = { "seat." + std::to_string( leader ) };
                q.m_explain    = "why.trump_lead";
                task.m_questions.push_back( q );
                return;
            }
        }
        if ( i >= 6 )
            break;
    }
    // No such sign in this game: ask what is sure.
    sureSigns( task, full, static_cast<int>( task.m_steps.size() ) - 1 );
}

} // namespace trainer::detail
