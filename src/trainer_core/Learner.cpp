/** @file Learner.cpp
 *  @brief Simulated learners.
 *  @author DokoCount
 */
#include "trainer_core/Learner.h"

#include <algorithm>
#include <cmath>

namespace trainer
{

namespace
{

/** @brief A wrong number near the right one that is no ten away and no trick's value (a slip in adding).
 *  @param[in] right the right number
 *  @param[in,out] rng random numbers
 *  @return the wrong number
 */
int slip( int right, doko::Rng &rng )
{
    const int d = 1 + rng.below( 4 );
    return right - d >= 0 && rng.chance( 0.5 ) ? right - d : right + d;
}

} // namespace

void SimLearner::newDay()
{
    m_today = 0;
    auto fade = [this]( double &skill, double start ) { skill = start + ( skill - start ) * ( 1.0 - m_profile.m_forget ); };
    fade( m_profile.m_value, m_start.m_value );
    fade( m_profile.m_pattern, m_start.m_pattern );
    fade( m_profile.m_memory, m_start.m_memory );
    fade( m_profile.m_side, m_start.m_side );
    fade( m_profile.m_deck, m_start.m_deck );
    fade( m_profile.m_cards, m_start.m_cards );
    fade( m_profile.m_party, m_start.m_party );
    fade( m_profile.m_hand, m_start.m_hand );
    fade( m_profile.m_decide, m_start.m_decide );
}

double &SimLearner::judgeSkill( const TaskT &task, const QuestionT &q )
{
    switch ( task.m_type )
    {
    case TaskTypeE::CARD_TRACK:
    case TaskTypeE::SUIT_RUN: return m_profile.m_cards;
    case TaskTypeE::PARTY_SIGNS:
    case TaskTypeE::PARTY_BETS: return m_profile.m_party;
    case TaskTypeE::HAND_JUDGE: return m_profile.m_hand;
    case TaskTypeE::DECISION:
    case TaskTypeE::CARD_PLAY: return m_profile.m_decide;
    case TaskTypeE::BASICS: return m_profile.m_deck;
    default: return q.m_compute == "partner" ? m_profile.m_party : q.m_kind == AnswerE::GRID ? m_profile.m_cards : m_profile.m_deck;
    }
}

std::vector<int> SimLearner::answer( const TaskT &task, double &seconds, std::vector<ErrorE> &made )
{
    std::vector<int> answers;
    made.clear();
    seconds = 0.0;
    LearnerProfileT &p = m_profile;
    for ( size_t qi = 0; qi < task.m_questions.size(); ++qi )
    {
        const QuestionT &q     = task.m_questions[ qi ];
        const StepT     &shown = task.m_steps[ std::min<int>( q.m_afterStep, static_cast<int>( task.m_steps.size() ) - 1 ) ];
        const bool running     = q.m_prompt == "q.running_sum" || q.m_prompt == "q.side_sum" || q.m_prompt == "q.watch" ||
                             q.m_prompt == "q.watch_now" || q.m_prompt == "q.opp_points";
        double     chance      = 1.0;
        double     time        = 1.0;

        // The kinds beyond counting: a skill per course, one chance per question.
        const bool judge = task.m_type == TaskTypeE::PARTY_SIGNS || task.m_type == TaskTypeE::PARTY_BETS ||
                           task.m_type == TaskTypeE::HAND_JUDGE || task.m_type == TaskTypeE::CARD_TRACK ||
                           task.m_type == TaskTypeE::SUIT_RUN || task.m_type == TaskTypeE::CARD_PLAY ||
                           task.m_type == TaskTypeE::DECISION || task.m_type == TaskTypeE::BASICS ||
                           q.m_kind == AnswerE::GRID ||
                           ( task.m_play && q.m_compute != "opp_points" );
        // Tiredness: after about 60 questions a day the chances drop a little (at most 5 %).
        const double tired = std::max( 0.95, 1.0 - 0.001 * std::max( 0, ++m_today - 60 ) );
        if ( judge )
        {
            double    &skill = judgeSkill( task, q );
            const bool ok    = m_rng.chance( skill * tired );
            int        given = q.m_answer;
            if ( q.m_grade == GradeE::SET )
            {
                // The answer is a set of right choices: pick one of them, or one outside when wrong.
                std::vector<int> in, out;
                for ( int i = 0; i < static_cast<int>( q.m_choices.size() ); ++i )
                    ( ( q.m_answer >> i ) & 1 ? in : out ).push_back( i );
                const std::vector<int> &from = ok || out.empty() ? in : out;
                given = from[ m_rng.below( static_cast<int>( from.size() ) ) ];
            }
            else if ( !ok )
            {
                if ( q.m_kind == AnswerE::GRID )
                    given = q.m_answer ^ ( 1 << m_rng.below( std::max<int>( 1, static_cast<int>( q.m_choices.size() ) ) ) );
                else if ( q.m_kind == AnswerE::CHOICE && q.m_choices.size() > 1 )
                {
                    // Off by a step at least, or on the other side of a bet.
                    given = q.m_grade == GradeE::BET ? 4 - q.m_answer
                                                     : ( q.m_answer + 1 + q.m_tolerance +
                                                         m_rng.below( static_cast<int>( q.m_choices.size() ) - 1 - q.m_tolerance ) ) %
                                                           static_cast<int>( q.m_choices.size() );
                }
                else
                    given = q.m_answer + q.m_tolerance + 1 + m_rng.below( 3 );
            }
            answers.push_back( given );
            made.push_back( isRight( q, given ) ? ErrorE::NONE : ErrorE::WRONG_CHOICE );
            learn( skill );
            seconds += 3.0 * p.m_speed;
            continue;
        }
        if ( q.m_kind == AnswerE::CHOICE )
        {
            const bool deck = task.m_type == TaskTypeE::TRUMP_HIGHER || task.m_type == TaskTypeE::WHO_TAKES;
            chance          = deck ? p.m_deck + ( task.m_showTable ? 0.5 * ( 1 - p.m_deck ) : 0.0 )
                                   : ( task.m_type == TaskTypeE::CARD_COMPARE ? 0.5 + 0.5 * p.m_value
                                                                              : std::sqrt( p.m_pattern ) );
            time            = 1.0 + 2.0 * ( 1.0 - chance );
            const bool ok   = m_rng.chance( chance );
            int        pick = q.m_answer;
            if ( !ok && q.m_choices.size() > 1 )
            {
                pick = m_rng.below( static_cast<int>( q.m_choices.size() ) - 1 );
                if ( pick >= q.m_answer )
                    ++pick;
            }
            answers.push_back( pick );
            made.push_back( pick == q.m_answer ? ErrorE::NONE : ErrorE::WRONG_CHOICE );
            learn( deck ? p.m_deck : p.m_pattern );
            seconds += time * p.m_speed;
            continue;
        }
        if ( q.m_prompt == "q.card_value" )
        {
            chance        = task.m_showTable ? 0.5 + 0.5 * p.m_value + 0.4 * ( 1 - p.m_value ) : p.m_value;
            time          = 0.6 + 1.6 * ( 1.0 - p.m_value );
            const bool ok = m_rng.chance( chance );
            answers.push_back( ok ? q.m_answer : slip( q.m_answer, m_rng ) );
            made.push_back( ok ? ErrorE::NONE : ErrorE::CARD_VALUE );
            learn( p.m_value );
            seconds += time * p.m_speed;
            continue;
        }
        if ( q.m_prompt == "q.group_count" )
        {
            const bool ok = m_rng.chance( p.m_deck );
            answers.push_back( ok ? q.m_answer : q.m_answer + ( m_rng.chance( 0.5 ) ? 2 : -2 ) );
            made.push_back( ok ? ErrorE::NONE : ErrorE::TRICK_VALUE );
            learn( p.m_deck );
            seconds += 2.0 * p.m_speed;
            continue;
        }

        // Adding up: one trick, or a running total over the tricks shown so far.
        const int first = running ? 0 : q.m_afterStep;
        std::vector<int> counted;
        std::vector<int> others;
        int              aces   = 0;
        int              unmark = 0;
        for ( int s = first; s <= q.m_afterStep; ++s )
        {
            const StepT &st = task.m_steps[ s ];
            if ( running && task.m_type == TaskTypeE::PLACEMENT && !st.m_counted )
                continue;
            const int value = doko::points( st.m_cards );
            if ( !running || st.m_counted )
            {
                counted.push_back( value );
                for ( const doko::Card &c : st.m_cards )
                    aces += c.m_rank == doko::RankE::ACE ? 1 : 0;
            }
            else
                others.push_back( value );
            if ( running && !st.m_showSide )
                ++unmark;
        }
        const int cards  = running ? 4 : static_cast<int>( shown.m_cards.size() );
        const int tricks = static_cast<int>( counted.size() + others.size() );
        chance           = std::pow( p.m_pattern, cards / 4.0 * ( running ? counted.size() : 1 ) );
        if ( running )
        {
            chance *= std::pow( p.m_memory, std::max( 0, tricks - 1 ) );
            chance *= std::pow( p.m_side, unmark );
            if ( task.m_tempoMs > 0 && task.m_tempoMs < 900 )
                chance *= task.m_tempoMs < 500 ? 0.93 : 0.97;
        }
        time = 1.0 + cards * 0.4 * ( 2.0 - p.m_pattern );
        const bool ok = m_rng.chance( chance * tired );
        int        given = q.m_answer;
        ErrorE     error = ErrorE::NONE;
        if ( !ok )
        {
            // Pick a kind of mistake that is possible here.
            for ( int tries = 0; tries < 10 && error == ErrorE::NONE; ++tries )
            {
                double roll = m_rng.unit() * ( p.m_mix[ 0 ] + p.m_mix[ 1 ] + p.m_mix[ 2 ] + p.m_mix[ 3 ] + p.m_mix[ 4 ] );
                int    kind = 0;
                while ( kind < 4 && roll >= p.m_mix[ kind ] )
                    roll -= p.m_mix[ kind++ ];
                std::vector<int> positive;
                for ( const int v : counted )
                    if ( v > 0 )
                        positive.push_back( v );
                std::vector<int> theirs;
                for ( const int v : others )
                    if ( v > 0 )
                        theirs.push_back( v );
                if ( kind == 0 && running && positive.size() > 1 )
                {
                    given = q.m_answer - positive[ m_rng.below( static_cast<int>( positive.size() ) ) ];
                    error = ErrorE::MISSED_TRICK;
                }
                else if ( kind == 1 && running && !theirs.empty() )
                {
                    given = q.m_answer + theirs[ m_rng.below( static_cast<int>( theirs.size() ) ) ];
                    error = ErrorE::WRONG_SIDE;
                }
                else if ( kind == 2 && aces > 0 )
                {
                    given = q.m_answer - aces;
                    error = ErrorE::ACE_AS_TEN;
                }
                else if ( kind == 3 && q.m_answer >= 20 )
                {
                    given = q.m_answer + ( m_rng.chance( 0.5 ) ? 10 : -10 );
                    error = ErrorE::CARRY;
                }
                else if ( kind == 4 )
                {
                    given = slip( q.m_answer, m_rng );
                    error = ErrorE::TRICK_VALUE;
                }
            }
            if ( error == ErrorE::NONE )
            {
                given = slip( q.m_answer, m_rng );
                error = ErrorE::TRICK_VALUE;
            }
        }
        answers.push_back( given );
        made.push_back( error );
        learn( p.m_pattern );
        if ( running )
        {
            learn( p.m_memory );
            if ( unmark > 0 )
                learn( p.m_side );
        }
        seconds += time * p.m_speed;
    }
    return answers;
}

LearnerProfileT randomProfile( doko::Rng &rng )
{
    LearnerProfileT p;
    p.m_value   = 0.6 + 0.35 * rng.unit();
    p.m_pattern = 0.5 + 0.4 * rng.unit();
    p.m_memory  = 0.6 + 0.3 * rng.unit();
    p.m_side    = 0.6 + 0.3 * rng.unit();
    p.m_deck    = 0.5 + 0.4 * rng.unit();
    p.m_learn   = 0.01 + 0.04 * rng.unit();
    p.m_cards   = 0.45 + 0.4 * rng.unit();
    p.m_party   = 0.45 + 0.4 * rng.unit();
    p.m_hand    = 0.40 + 0.4 * rng.unit();
    p.m_decide  = 0.55 + 0.35 * rng.unit();
    p.m_forget  = 0.005 + 0.025 * rng.unit();
    p.m_speed   = 0.7 + 0.8 * rng.unit();
    return p;
}

} // namespace trainer
