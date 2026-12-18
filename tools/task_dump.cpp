/** @file task_dump.cpp
 *  @brief Makes tasks of every lesson (or of one) and prints them: a check that the makers run, and a look at what
 *         a lesson asks.
 *
 *      task_dump [lesson] [seeds, default 3] [nines 0|1] [details 0|1] [rung]
 *
 *  @author DokoCount
 */
#include "trainer_core/Lessons.h"
#include "trainer_core/Play.h"

#include <algorithm>
#include <chrono>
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
    rules.m_nines       = argc > 3 && std::atoi( argv[ 3 ] ) != 0;
    const bool details  = argc > 4 && std::atoi( argv[ 4 ] ) != 0;
    const int  onlyRung = argc > 5 ? std::atoi( argv[ 5 ] ) : -1;
    for ( const LessonT &lesson : lessons() )
    {
        if ( !only.empty() && lesson.m_id != only )
            continue;
        const int rungs = static_cast<int>( lesson.m_rungs.size() );
        for ( int rung = std::max( 0, onlyRung ); rung < ( onlyRung >= 0 ? onlyRung + 1 : rungs ); ++rung )
            for ( int seed = 1; seed <= seeds; ++seed )
            {
                std::printf( "%s rung %d seed %d: ", lesson.m_id.c_str(), rung, seed );
                std::fflush( stdout );
                const auto   start = std::chrono::steady_clock::now();
                TaskT        task  = makeTask( lesson, rung, false, rules, static_cast<std::uint64_t>( seed ) );
                const auto   took  = std::chrono::steady_clock::now() - start;
                const double ms    = std::chrono::duration<double, std::milli>( took ).count();
                if ( task.m_play )
                    playWithBot( task );
                std::printf( "%zu steps, %.0f ms;", task.m_steps.size(), ms );
                for ( const QuestionT &q : task.m_questions )
                    std::printf( " [%s after %d = %d]", q.m_prompt.c_str(), q.m_afterStep, q.m_answer );
                std::printf( "\n" );
                if ( !details )
                    continue;
                // The details: what is shown and what is offered, and the explanation's key and values.
                for ( const StepT &s : task.m_steps )
                {
                    std::printf( "    step %d: %s", static_cast<int>( s.m_kind ), s.m_text.c_str() );
                    for ( const std::string &a : s.m_args )
                        std::printf( " | %s", a.c_str() );
                    std::printf( " | cards:" );
                    for ( const doko::Card &c : s.m_cards )
                        std::printf( " %s", doko::code( c ).c_str() );
                    if ( s.m_view.m_shown )
                    {
                        std::printf( "\n      trick (led by %d):", s.m_view.m_leader );
                        for ( const doko::Card &c : s.m_view.m_trick )
                            std::printf( " %s", doko::code( c ).c_str() );
                        for ( int p = 1; p < doko::PlayerCount; ++p )
                        {
                            std::printf( " | seat %d (%s, voids %d):", p, task.m_parties[ p ] == 0 ? "Re" : "Kontra",
                                         s.m_view.m_voids[ p ] );
                            for ( const doko::Card &c : s.m_view.m_hands[ p ] )
                                std::printf( " %s", doko::code( c ).c_str() );
                        }
                        std::printf( "\n      pool:" );
                        for ( const doko::Card &c : s.m_view.m_pool )
                            std::printf( " %s", doko::code( c ).c_str() );
                        std::printf( " | Augen Re %d Kontra %d | calls %d %d", s.m_view.m_points[ 0 ],
                                     s.m_view.m_points[ 1 ], s.m_view.m_calls[ 0 ], s.m_view.m_calls[ 1 ] );
                    }
                    std::printf( "\n" );
                }
                std::printf( "    hand:" );
                for ( const doko::Card &c : task.m_hand )
                    std::printf( " %s", doko::code( c ).c_str() );
                std::printf( " (you are %s)\n", task.m_parties[ 0 ] == 0 ? "Re" : "Kontra" );
                for ( const QuestionT &q : task.m_questions )
                {
                    std::printf( "    %s", q.m_prompt.c_str() );
                    for ( const std::string &a : q.m_promptArgs )
                        std::printf( " | %s", a.c_str() );
                    std::printf( "\n    choices:" );
                    for ( const std::string &c : q.m_choices )
                        std::printf( " %s", c.c_str() );
                    std::printf( "\n    why %s:", q.m_explain.c_str() );
                    for ( const std::string &a : q.m_explainArgs )
                        std::printf( " | %s", a.c_str() );
                    std::printf( "\n" );
                }
            }
    }
    return 0;
}
