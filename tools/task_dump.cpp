/** @file task_dump.cpp
 *  @brief Makes tasks of every lesson (or of one) and prints them: a check that the makers run, and a look at what
 *         a lesson asks.
 *
 *      task_dump [lesson] [seeds, default 3] [nines 0|1]
 *
 *  @author DokoCount
 */
#include "trainer_core/Lessons.h"
#include "trainer_core/Play.h"

#include <cstdio>
#include <cstdlib>
#include <string>

using namespace trainer;

/** @brief Prints tasks.
 *  @param[in] argc the number of arguments
 *  @param[in] argv lesson, seeds, nines
 *  @return 0
 */
int main( int argc, char **argv )
{
    const std::string only  = argc > 1 ? argv[ 1 ] : "";
    const int         seeds = argc > 2 ? std::atoi( argv[ 2 ] ) : 3;
    doko::RulesT      rules;
    rules.m_nines = argc > 3 && std::atoi( argv[ 3 ] ) != 0;
    for ( const LessonT &lesson : lessons() )
    {
        if ( !only.empty() && lesson.m_id != only )
            continue;
        for ( int rung = 0; rung < static_cast<int>( lesson.m_rungs.size() ); ++rung )
            for ( int seed = 1; seed <= seeds; ++seed )
            {
                std::printf( "%s rung %d seed %d: ", lesson.m_id.c_str(), rung, seed );
                std::fflush( stdout );
                TaskT task = makeTask( lesson, rung, false, rules, static_cast<std::uint64_t>( seed ) );
                if ( task.m_play )
                    playWithBot( task );
                std::printf( "%zu steps;", task.m_steps.size() );
                for ( const QuestionT &q : task.m_questions )
                    std::printf( " [%s after %d = %d]", q.m_prompt.c_str(), q.m_afterStep, q.m_answer );
                std::printf( "\n" );
            }
    }
    return 0;
}
