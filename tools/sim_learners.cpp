/** @file sim_learners.cpp
 *  @brief Sends simulated learners through the course and prints whether the trainer keeps them in the target band,
 *         whether anyone gets stuck, and how well the mistakes are sorted (PLAN 7, trainer_core).
 *
 *      sim_learners [learners, default 200] [days, default 60] [tasks per day, default 30] [nines 0|1]
 *
 *  @author DokoCount
 */
#include "trainer_core/Simulation.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace trainer;

/** @brief Runs the learners.
 *  @param[in] argc the number of arguments
 *  @param[in] argv learners, days, tasks per day, nines
 *  @return 0 when nobody got stuck
 */
int main( int argc, char **argv )
{
    const int    count   = argc > 1 ? std::atoi( argv[ 1 ] ) : 200;
    const int    days    = argc > 2 ? std::atoi( argv[ 2 ] ) : 60;
    const int    perDay  = argc > 3 ? std::atoi( argv[ 3 ] ) : 30;
    doko::RulesT rules;
    rules.m_nines = argc > 4 && std::atoi( argv[ 4 ] ) != 0;

    doko::Rng                                  rng( 2026 );
    std::map<std::string, std::vector<int>>    mastered;
    std::map<std::string, int>                 tasks, right, tests, never;
    std::map<std::string, std::array<int, 2>>  kinds;
    int                                        made = 0, sorted = 0;
    for ( int n = 0; n < count; ++n )
    {
        const LearnerProfileT profile = randomProfile( rng );
        const SimReportT      r       = simulateCourse( profile, rng.next(), rules, days, perDay );
        for ( const std::string &id : courseOrder() )
        {
            const int day = r.m_masteredDay.at( id );
            if ( day >= 0 )
                mastered[ id ].push_back( day );
            else
                ++never[ id ];
            tasks[ id ] += r.m_tasks.count( id ) ? r.m_tasks.at( id ) : 0;
            right[ id ] += r.m_right.count( id ) ? r.m_right.at( id ) : 0;
            tests[ id ] += r.m_tests.count( id ) ? r.m_tests.at( id ) : 0;
        }
        made += r.m_madeErrors;
        sorted += r.m_sortedRight;
        for ( const auto &[ k, v ] : r.m_byKind )
        {
            kinds[ k ][ 0 ] += v[ 0 ];
            kinds[ k ][ 1 ] += v[ 1 ];
        }
    }

    std::printf( "%d learners, %d days, %d tasks a day, %s nines\n\n", count, days, perDay, rules.m_nines ? "with" : "without" );
    std::printf( "lesson  right %%  tests/learner  mastered  median day  never\n" );
    int stuck = 0;
    for ( const std::string &id : courseOrder() )
    {
        std::vector<int> &d = mastered[ id ];
        std::sort( d.begin(), d.end() );
        const double share = tasks[ id ] ? 100.0 * right[ id ] / tasks[ id ] : 0.0;
        std::printf( "%-6s  %6.1f  %13.2f  %8zu  %10d  %5d\n", id.c_str(), share,
                     static_cast<double>( tests[ id ] ) / count, d.size(), d.empty() ? -1 : d[ d.size() / 2 ],
                     never[ id ] );
        stuck += never[ id ];
    }
    std::printf( "\nmistakes sorted as made: %.1f %% of %d\n", made ? 100.0 * sorted / made : 0.0, made );
    for ( const auto &[ k, v ] : kinds )
        std::printf( "  %-13s %6d made, %5.1f %% sorted right\n", k.c_str(), v[ 0 ], v[ 0 ] ? 100.0 * v[ 1 ] / v[ 0 ] : 0.0 );
    return 0;
}
