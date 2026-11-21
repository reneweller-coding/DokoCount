/** @file Errors.cpp
 *  @brief Sorting wrong counts by their probable cause.
 *  @author DokoCount
 */
#include "trainer_core/Errors.h"

#include <algorithm>
#include <cstdlib>

namespace trainer
{

std::string errorKey( ErrorE error )
{
    switch ( error )
    {
    case ErrorE::NONE: return "none";
    case ErrorE::MISSED_TRICK: return "missed_trick";
    case ErrorE::WRONG_SIDE: return "wrong_side";
    case ErrorE::ACE_AS_TEN: return "ace_as_ten";
    case ErrorE::CARRY: return "carry";
    case ErrorE::TRICK_VALUE: return "trick_value";
    case ErrorE::CARD_VALUE: return "card_value";
    case ErrorE::WRONG_CHOICE: return "wrong_choice";
    }
    return "?";
}

ErrorE classify( const TaskT &task, int question, int given )
{
    const QuestionT &q = task.m_questions[ question ];
    if ( given == q.m_answer )
        return ErrorE::NONE;
    if ( q.m_kind == AnswerE::CHOICE )
        return ErrorE::WRONG_CHOICE;
    if ( task.m_type == TaskTypeE::CARD_VALUE || ( task.m_type == TaskTypeE::PLACEMENT && q.m_prompt == "q.card_value" ) )
        return ErrorE::CARD_VALUE;

    // The steps this question covers: from the start (running totals) or the one step (single tricks).
    if ( q.m_kind == AnswerE::GRID )
        return ErrorE::WRONG_CHOICE;
    if ( task.m_play || task.m_steps.empty() || q.m_afterStep >= static_cast<int>( task.m_steps.size() ) )
        return ErrorE::TRICK_VALUE; // a played game: its tricks are known only afterwards
    const bool running = q.m_prompt == "q.running_sum" || q.m_prompt == "q.side_sum" || q.m_prompt == "q.watch" ||
                         q.m_prompt == "q.watch_now";
    if ( !running && q.m_prompt != "q.trick_sum" )
        return ErrorE::WRONG_CHOICE; // not a count of tricks: no cause to read from the difference
    const int  first   = running ? 0 : q.m_afterStep;
    int        aces    = 0;
    std::vector<int> counted;
    std::vector<int> others;
    for ( int i = first; i <= q.m_afterStep; ++i )
    {
        const StepT &s = task.m_steps[ i ];
        if ( running && task.m_type == TaskTypeE::PLACEMENT && !s.m_counted )
            continue; // the placement's single tricks are not part of its running total
        const int value = doko::points( s.m_cards );
        if ( !running || s.m_counted )
        {
            counted.push_back( value );
            for ( const doko::Card &c : s.m_cards )
                aces += c.m_rank == doko::RankE::ACE ? 1 : 0;
        }
        else
            others.push_back( value );
    }
    const int diff = given - q.m_answer;
    if ( running )
    {
        if ( diff > 0 && std::find( others.begin(), others.end(), diff ) != others.end() )
            return ErrorE::WRONG_SIDE;
        if ( diff < 0 && std::find( counted.begin(), counted.end(), -diff ) != counted.end() )
            return ErrorE::MISSED_TRICK;
    }
    if ( aces > 0 && diff == -aces )
        return ErrorE::ACE_AS_TEN;
    if ( std::abs( diff ) == 10 || std::abs( diff ) == 20 )
        return ErrorE::CARRY;
    return ErrorE::TRICK_VALUE;
}

} // namespace trainer
