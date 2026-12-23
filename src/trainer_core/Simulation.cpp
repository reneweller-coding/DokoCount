/** @file Simulation.cpp
 *  @brief A simulated learner going through the course.
 *  @author DokoCount
 */
#include "trainer_core/Simulation.h"

#include "trainer_core/Play.h"

namespace trainer
{

const std::vector<std::string> &courseOrder()
{
    static std::vector<std::string> order;
    if ( order.empty() )
        for ( const LessonT &l : lessons() )
            if ( l.m_id != "A0" )
                order.push_back( l.m_id );
    return order;
}

SimReportT simulateCourse( const LearnerProfileT &profile, std::uint64_t seed, const doko::RulesT &rules, int maxDays,
                           int tasksPerDay, const std::vector<std::string> &only )
{
    const std::vector<std::string> &order = only.empty() ? courseOrder() : only;
    SimReportT                      report;
    for ( const std::string &id : order )
        report.m_masteredDay[ id ] = -1;
    ProgressT progress;
    progress.m_rules = rules;
    for ( const LessonT &l : lessons() )
        if ( !l.m_switch.empty() )
            progress.m_choices[ l.m_switch ] = "1"; // the learner sees every lesson
    Course     course( progress );
    SimLearner learner( profile, seed );
    doko::Rng  rng( seed ^ 0x5DEECE66Dull );

    for ( int day = 0; day < maxDays; ++day )
    {
        std::string lesson;
        for ( const std::string &id : order )
            if ( ( course.unlocked( id ) || !only.empty() ) && !course.mastered( id ) )
            {
                lesson = id;
                break;
            }
        if ( lesson.empty() )
            break;
        report.m_days = day + 1;
        learner.newDay();
        for ( int t = 0; t < tasksPerDay && !course.mastered( lesson ); ++t )
        {
            TaskT task = course.next( lesson, rng.next() );
            if ( task.m_play )
                playWithBot( task );
            double              seconds = 0.0;
            std::vector<ErrorE> made;
            const std::vector<int> answers  = learner.answer( task, seconds, made );
            const FeedbackT        feedback = course.submit( task, answers, seconds, day );
            if ( !task.m_test )
            {
                ++report.m_tasks[ lesson ];
                report.m_right[ lesson ] += feedback.m_correct ? 1 : 0;
            }
            report.m_tests[ lesson ] += feedback.m_testStarted ? 1 : 0;
            for ( size_t i = 0; i < made.size(); ++i )
            {
                const ErrorE kind = made[ i ];
                if ( kind == ErrorE::NONE || kind == ErrorE::WRONG_CHOICE || kind == ErrorE::CARD_VALUE )
                    continue;
                ++report.m_madeErrors;
                std::array<int, 2> &k = report.m_byKind[ errorKey( kind ) ];
                ++k[ 0 ];
                if ( feedback.m_errors[ i ] == kind )
                {
                    ++report.m_sortedRight;
                    ++k[ 1 ];
                }
            }
            if ( feedback.m_passed )
                report.m_masteredDay[ lesson ] = day;
        }
    }
    return report;
}

} // namespace trainer
