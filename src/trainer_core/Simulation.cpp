/** @file Simulation.cpp
 *  @brief A simulated learner going through the course.
 *  @author DokoCount
 */
#include "trainer_core/Simulation.h"

namespace trainer
{

SimReportT simulateCourse( const LearnerProfileT &profile, std::uint64_t seed, const doko::RulesT &rules, int maxDays,
                           int tasksPerDay )
{
    SimReportT report;
    for ( const std::string &id : CourseOrder )
        report.m_masteredDay[ id ] = -1;
    ProgressT progress;
    progress.m_rules = rules;
    Course     course( progress );
    SimLearner learner( profile, seed );
    doko::Rng  rng( seed ^ 0x5DEECE66Dull );

    for ( int day = 0; day < maxDays; ++day )
    {
        std::string lesson;
        for ( const std::string &id : CourseOrder )
            if ( course.unlocked( id ) && !course.mastered( id ) )
            {
                lesson = id;
                break;
            }
        if ( lesson.empty() )
            break;
        report.m_days = day + 1;
        for ( int t = 0; t < tasksPerDay && !course.mastered( lesson ); ++t )
        {
            const TaskT         task = course.next( lesson, rng.next() );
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
